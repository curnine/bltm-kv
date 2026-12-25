// 双向查找副本测试（真实场景：先 file_reader 分层，再查/插）
#include "kvstore.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>

static std::string K(int i)
{
    std::ostringstream o;
    o << std::setw(9) << std::setfill('0') << i;
    return o.str();
}

int main(int argc, char **argv)
{
    int base_n = argc > 1 ? std::atoi(argv[1]) : 100000;
    int ins_n = argc > 2 ? std::atoi(argv[2]) : 100000;
    int get_n = argc > 3 ? std::atoi(argv[3]) : 100000;
    const char *base_file = "/tmp/kvtest2/base.txt";

    // 生成 base 文件（首行 count）
    {
        std::ofstream out(base_file);
        out << base_n << "\n";
        for (int i = 0; i < base_n; ++i)
            out << K(i) << "=v" << i << "\n";
    }

    KVstore kvs;
    kvs.file_reader(base_file);

    // 正确性：查 头 / 中 / 尾 / 不存在
    int bad = 0;
    int probes[] = {0, 1, base_n / 2, base_n - 2, base_n - 1};
    for (int i : probes)
    {
        std::string out;
        if (!kvs.Get(K(i), out) || out != "v" + std::to_string(i))
        {
            std::printf("MISS key=%s got=%s\n", K(i).c_str(), out.c_str());
            ++bad;
        }
    }
    {
        std::string out;
        if (kvs.Get(K(base_n + 5), out) || kvs.Get("999999999", out))
        {
            std::printf("FALSE_HIT\n");
            ++bad;
        }
    }

    // 压测 1：随机 Get（覆盖全体）
    long long acc = 0;
    auto g0 = std::chrono::steady_clock::now();
    for (int i = 0; i < get_n; ++i)
    {
        std::string out;
        if (kvs.Get(K((i * 7919) % base_n), out))
            acc += out.size();
    }
    auto g1 = std::chrono::steady_clock::now();

    // 压测 2：递增 Put（从尾部插，双向查找该快）
    auto p0 = std::chrono::steady_clock::now();
    for (int i = 0; i < ins_n; ++i)
        kvs.Put(K(base_n + i), "v" + std::to_string(base_n + i));
    auto p1 = std::chrono::steady_clock::now();

    auto ms = [](auto a, auto b) {
        return std::chrono::duration_cast<std::chrono::milliseconds>(b - a).count();
    };
    std::printf("base=%d ins=%d get_n=%d get_ms=%lld ins_ms=%lld probe_bad=%d acc=%lld\n",
                base_n, ins_n, get_n, (long long)ms(g0, g1), (long long)ms(p0, p1), bad, acc);
    return bad ? 1 : 0;
}
