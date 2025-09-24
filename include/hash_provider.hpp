#pragma once
#include <cstdint>
#include <vector>

class HashProvider {
public:
    virtual ~HashProvider() = default;
    virtual std::vector<uint8_t> hash(const uint8_t* data, size_t len) const = 0;
};

class SimpleHashProvider : public HashProvider {
public:
    std::vector<uint8_t> hash(const uint8_t* data, size_t len) const override {
        std::vector<uint8_t> h(32, 0);
        uint64_t x = 14695981039346656037ULL;
        for (size_t i = 0; i < len; ++i) {
            x ^= data[i];
            x *= 1099511628211ULL;
        }
        for (int i = 0; i < 4; ++i) {
            uint64_t v = x;
            x = x * 1099511628211ULL ^ (x >> 33);
            std::memcpy(h.data() + i * 8, &v, 8);
        }
        return h;
    }
};