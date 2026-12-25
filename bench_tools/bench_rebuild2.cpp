// 真重建版基准：触发 need_rebuild 后 reset_list + file_reader 重排
// 编译：g++ -std=c++17 -O2 -I.. -o bench_rebuild2 bench_rebuild2.cpp ../kvse.cpp
#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>
#include <sstream>
#include <chrono>
#include <cstdlib>
#include "kvstore.h"

int main(int argc, char* argv[]) {
    int base_n = 100000;
    int ins_n = 100000;
    std::string base_file = "/tmp/bench_base2.txt";
    std::string rebuild_file = "/tmp/bench_rebuild2.txt";
    if (argc > 1) base_n = std::atoi(argv[1]);
    if (argc > 2) ins_n = std::atoi(argv[2]);

    {
        std::ofstream out(base_file);
        out << base_n << "\n";
        for (int i = 0; i < base_n; ++i) {
            std::ostringstream oss;
            oss << std::setw(9) << std::setfill('0') << i;
            out << oss.str() << "=v" << i << "\n";
        }
    }

    KVstore kvs;
    kvs.file_reader(base_file);

    auto t0 = std::chrono::steady_clock::now();
    long long rebuild_ms = 0;
    int rebuild_count = 0;

    for (int i = 0; i < ins_n; ++i) {
        std::ostringstream oss;
        oss << std::setw(9) << std::setfill('0') << (base_n + i);
        kvs.Put(oss.str(), "v" + std::to_string(base_n + i));
        if ((i + 1) % 1000 == 0 && kvs.need_rebuild()) {
            auto r0 = std::chrono::steady_clock::now();
            kvs.reset_list(rebuild_file);
            kvs.file_reader(rebuild_file);
            kvs.clear_change();
            auto r1 = std::chrono::steady_clock::now();
            rebuild_ms += std::chrono::duration_cast<std::chrono::milliseconds>(r1 - r0).count();
            rebuild_count++;
        }
    }
    auto t1 = std::chrono::steady_clock::now();
    long long total = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();

    std::cout << "base=" << base_n << " ins=" << ins_n
              << " total_ms=" << total
              << " rebuild_count=" << rebuild_count
              << " rebuild_ms=" << rebuild_ms << "\n";
    return 0;
}
