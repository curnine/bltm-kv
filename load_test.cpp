#include "kvstore.h"
#include <chrono>
#include <cstdio>

int main() {
    setvbuf(stdout, NULL, _IONBF, 0);

    auto t0 = std::chrono::steady_clock::now();
    KVstore kv;
    kv.file_reader("bench_100k.txt");
    auto t1 = std::chrono::steady_clock::now();
    printf("load: %.2f s\n", std::chrono::duration<double>(t1 - t0).count());

    std::string v;
    printf("get user:050000 -> %s\n", kv.Get("user:050000", v) ? v.c_str() : "(nil)");
    printf("get user:099999 -> %s\n", kv.Get("user:099999", v) ? v.c_str() : "(nil)");
    printf("get user:999999 -> %s\n", kv.Get("user:999999", v) ? v.c_str() : "(nil)");
    return 0;
}
