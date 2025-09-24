#include <thread>
#include <vector>
#include <chrono>
#include <random>
#include <iostream>
#include <cstdint>
#include <fstream>
#include <string>
#include <sstream>
#include "mpt.hpp"

size_t get_peak_rss_kb()
{
    std::ifstream stat_file("/proc/self/status");
    std::string line;
    size_t peak_rss = 0;
    while (std::getline(stat_file, line))
    {
        if (line.substr(0, 11) == "VmHWM:")
        { 
            std::istringstream iss(line.substr(11));
            iss >> peak_rss;
            break;
        }
    }
    return peak_rss; 
}

int main()
{
    MerklePatriciaTrie mpt;
    std::mt19937 rng(12345);
    std::uniform_int_distribution<uint8_t> dist(0, 255);

    const int num_puts = 10000;
    size_t initial_rss = get_peak_rss_kb();

    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < num_puts; ++i)
    {
        std::vector<uint8_t> key(32);
        std::vector<uint8_t> val(64);
        for (int j = 0; j < 32; ++j)
            key[j] = dist(rng);
        for (int j = 0; j < 64; ++j)
            val[j] = dist(rng);
        mpt.put(key, val);
    }
    auto end = std::chrono::high_resolution_clock::now();
    double put_sec = std::chrono::duration<double>(end - start).count();
    double put_throughput = num_puts / put_sec;

    size_t final_rss = get_peak_rss_kb();
    size_t rss_kb_used = final_rss - initial_rss;
    double bytes_per_node = (rss_kb_used * 1024.0) / num_puts;

    std::cout << "=== MICROBENCHMARK RESULTS ===\n";
    std::cout << "Put throughput: " << static_cast<int>(put_throughput) << " ops/sec\n";

    start = std::chrono::high_resolution_clock::now();
    const int num_gets = 1000;
    for (int i = 0; i < num_gets; ++i)
    {
        std::vector<uint8_t> key(32);
        for (int j = 0; j < 32; ++j)
            key[j] = dist(rng);
        mpt.get(key);
    }
    end = std::chrono::high_resolution_clock::now();
    auto get_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    double avg_get_ns = static_cast<double>(get_ns) / num_gets;

    std::cout << "Avg get latency: " << static_cast<int>(avg_get_ns) << " ns\n";
    std::cout << "Peak RSS increase: " << rss_kb_used << " kB\n";
    std::cout << "Avg memory overhead: " << static_cast<int>(bytes_per_node) << " bytes/node\n";

    return 0;
}