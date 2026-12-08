// ============================================================
// kv_demo.cpp —— 体验版 KV 服务端（不是你要写的那份）
//
// 目的：让你先看看「一个 KV 服务」长什么样、怎么用。
// 它每收到一行命令，就执行一条操作。
//
// 编译：  g++ -std=c++17 kv_demo.cpp -o kv_demo
// 运行：  ./kv_demo 9000
// 连接：  nc 127.0.0.1 9000
// ============================================================

#include <cstdio>       // FILE, fgets, printf
#include <cstdlib>      // atoi
#include <cstring>      // strcmp, memset
#include <string>       // std::string
#include <map>          // std::map（体验版先用它，之后换成你自己的跳表）
#include <unistd.h>     // read, write, close, unlink
#include <arpa/inet.h>  // inet_aton, htons, sockaddr_in
#include <sys/socket.h> // socket, bind, listen, accept
#include <sys/select.h> // select（这里没用到，留给以后）

int main(int argc, char **argv) {
    int port = (argc > 1) ? atoi(argv[1]) : 9000;

    // 数据全在内存里：key -> value
    std::map<std::string, std::string> store;

    // ---- 1. 建套接字 ----
    int sfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sfd < 0) { perror("socket"); return 1; }

    // 允许端口马上重用（否则程序刚停，重启会报 "Address already in use"）
    int on = 1;
    setsockopt(sfd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);

    // ---- 2. bind：占住端口 ----
    struct sockaddr_in addr = {0};
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;   // 0.0.0.0，任何网卡都能连
    addr.sin_port        = htons(port);  // 主机字节序 -> 网络字节序

    if (bind(sfd, (struct sockaddr *)&addr, sizeof addr) < 0) {
        perror("bind");
        return 1;
    }

    // ---- 3. listen：开始等连接 ----
    if (listen(sfd, 8) < 0) { perror("listen"); return 1; }

    printf("listening on port %d\n", port);
    fflush(stdout);

    // ---- 4. 主循环：accept 一个就服务一个 ----
    for (;;) {
        int cfd = accept(sfd, NULL, NULL);   // 阻塞，直到有人连上
        if (cfd < 0) { perror("accept"); continue; }

        // 把这个连接包成 FILE*，就可以用 fgets 按行读了
        FILE *fp = fdopen(cfd, "r");
        if (!fp) { close(cfd); continue; }

        char line[1024];
        while (fgets(line, sizeof line, fp) != NULL) {
            // 去掉行尾的 \r 和 \n
            size_t len = strlen(line);
            while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) {
                line[--len] = '\0';
            }
            if (len == 0) continue;          // 空行忽略

            // ---- 解析命令 ----
            char cmd[16] = {0}, key[256] = {0}, val[256] = {0};
            int got = sscanf(line, "%15s %255s %255s", cmd, key, val);

            std::string reply;

            if (got >= 2 && strcmp(cmd, "SET") == 0 && got == 3) {
                store[key] = val;            // std::string 直接赋值
                reply = "OK\n";

            } else if (got >= 2 && strcmp(cmd, "GET") == 0) {
                auto it = store.find(key);
                if (it == store.end()) reply = "(nil)\n";
                else                   reply = it->second + "\n";

            } else if (got >= 2 && strcmp(cmd, "DEL") == 0) {
                store.erase(key);
                reply = "OK\n";

            } else if (got >= 1 && strcmp(cmd, "KEYS") == 0) {
                // 把内存里所有 key 按顺序打出来（std::map 本身就是有序的）
                for (const auto &kv : store) {
                    reply += kv.first + " = " + kv.second + "\n";
                }
                if (reply.empty()) reply = "(empty)\n";

            } else {
                reply = "ERR unknown command\n";
            }

            write(cfd, reply.c_str(), reply.size());
        }

        fclose(fp);   // 会顺带 close(cfd)
    }

    return 0;
}
