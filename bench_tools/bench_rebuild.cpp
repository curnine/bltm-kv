#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>
#include <sstream>
#include <chrono>
#include <vector>
#include "kvstore.h"

int main(int argc, char* argv[]) {
    int base_n = 100000;
    int ins_n = 100000;
    std::string base_file = "/tmp/bench_base.txt";

    if (argc > 1) base_n = std::atoi(argv[1]);
    if (argc > 2) ins_n = std::atoi(argv[2]);
    if (argc > 3) base_file = argv[3];

    std::ofstream out(base_file);
    if (!out) {
        std::cerr << "Error creating " << base_file << std::endl;
        return 1;
    }
    out << base_n << std::endl;
    for (int i = 0; i < base_n; ++i) {
        std::ostringstream oss;
        oss << std::setw(9) << std::setfill('0') << i;
        std::string key = oss.str();
        std::string val = "v" + std::to_string(i);
        out << key << "=" << val << std::endl;
    }
    out.close();

    KVstore kvs;
    kvs.file_reader(base_file);

    auto start = std::chrono::steady_clock::now();
    int rebuild_count = 0;
    int total_inserts = 0;

    for (int i = 0; i < ins_n; ++i) {
        std::ostringstream oss;
        oss << std::setw(9) << std::setfill('0') << (base_n + i);
        std::string key = oss.str();
        std::string val = "v" + std::to_string(base_n + i);
        kvs.Put(key, val);
        total_inserts++;

        if (total_inserts % 1000 == 0) {
            if (kvs.need_rebuild()) {
                rebuild_count++;
                kvs.clear_change();
            }
        }
    }

    auto end = std::chrono::steady_clock::now();
    std::chrono::milliseconds duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    std::cout << "base=" << base_n << " ins=" << ins_n << " total_ms=" << duration.count() << " rebuild_count=" << rebuild_count << std::endl;

    return 0;
}