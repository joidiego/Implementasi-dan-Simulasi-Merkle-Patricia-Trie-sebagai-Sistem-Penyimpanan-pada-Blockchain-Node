#pragma once
#include <cstddef>
#include <vector>

class ArenaAllocator
{
    std::vector<char> buffer_;
    size_t pos_ = 0;
    static constexpr size_t CHUNK = 1 << 20; //1mb

public:
    void *allocate(size_t n)
    {
        n = (n + 7) & ~7; //align to 8
        if (pos_ + n > buffer_.size())
            buffer_.resize(buffer_.size() + CHUNK);
        void *p = buffer_.data() + pos_;
        pos_ += n;
        return p;
    }

    template <typename T, typename... Args>
    T *make(Args &&...args)
    {
        return new (allocate(sizeof(T))) T(std::forward<Args>(args)...);
    }

    void reset() { pos_ = 0; }
};