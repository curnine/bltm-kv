#include "kvstore.h"
#include <chrono>
#include <cstdio>

int main() {
    setvbuf(stdout, NULL, _IONBF, 0);
    const int N = 100000;
    char key[32], val[64];

    auto t0 = std::chrono::steady_clock::now();

    {
        KVstore kv;
        for (int i = 0; i < N; i++) {
            snprintf(key, sizeof key, "user:%06d", i);
            snprintf(val, sizeof val, "value_%d", i);
            kv.Put(key, val);
        }
        auto t1 = std::chrono::steady_clock::now();
        printf("insert %d: %.2f s\n", N, std::chrono::duration<double>(t1 - t0).count());

        kv.file_writer("bench_100k.txt");
        auto t2 = std::chrono::steady_clock::now();
        printf("save: %.2f s\n", std::chrono::duration<double>(t2 - t1).count());
    }

    auto t3 = std::chrono::steady_clock::now();
    {
        KVstore kv2;
        kv2.file_reader("bench_100k.txt");
        auto t4 = std::chrono::steady_clock::now();
        printf("load: %.2f s\n", std::chrono::duration<double>(t4 - t3).count());

        std::string v;
        printf("get user:050000 -> %s\n", kv2.Get("user:050000", v) ? v.c_str() : "(nil)");
        printf("get user:099999 -> %s\n", kv2.Get("user:099999", v) ? v.c_str() : "(nil)");
        printf("get user:999999 -> %s\n", kv2.Get("user:999999", v) ? v.c_str() : "(nil)");
    }

    return 0;
}
