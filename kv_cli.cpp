#include "kvstore.h"
#include <iostream>
#include <sstream>
#include <string>

int main() {
    KVstore kv;
    std::string line, cmd, k, v;

    std::cout << "kv> " << std::flush;
    while (std::getline(std::cin, line)) {
        if (line.empty()) { std::cout << "kv> " << std::flush; continue; }

        std::istringstream ss(line);
        ss >> cmd;

        if (cmd == "put") {
            ss >> k >> v;
            std::cout << (kv.Put(k, v) ? "OK" : "ERR key exists") << "\n";
        } else if (cmd == "get") {
            ss >> k;
            std::string out;
            if (kv.Get(k, out)) std::cout << out << "\n";
            else std::cout << "(nil)\n";
        } else if (cmd == "del") {
            ss >> k;
            std::cout << (kv.Del(k) ? "OK" : "ERR not found") << "\n";
        } else if (cmd == "print") {
            kv.print();
        } else if (cmd == "save") {
            kv.file_writer("kv_data.txt");
            std::cout << "saved\n";
        } else if (cmd == "load") {
            kv.file_reader("kv_data.txt");
            std::cout << "loaded\n";
        } else if (cmd == "exit" || cmd == "quit") {
            break;
        } else {
            std::cout << "unknown command\n";
        }
        std::cout << "kv> " << std::flush;
    }
    return 0;
}
