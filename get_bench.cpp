#include "kvstore.h"
#include <cstdio>
#include <chrono>
#include <iostream>
#include <string>

int main() {
    KVstore kv;
    kv.file_reader("bench_100k.txt");

    auto t0 = std::chrono::steady_clock::now();
    int hit = 0;
    for (int i = 0; i < 100000; i++) {
        char buf[32];
        std::snprintf(buf, sizeof buf, "user:%06d", i);
        std::string out;
        if (kv.Get(buf, out)) hit++;
    }
    auto t1 = std::chrono::steady_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    std::cout << "100000 gets: " << ms << " ms, hit=" << hit << "\n";
    return 0;
}
