#pragma once
#include <ostream>
#include <istream>
#include <vector>
#include <cstdint>
#include <arpa/inet.h> 

class PersistenceStream
{
public:
    static void write_u64(std::ostream &os, uint64_t v)
    {
        uint64_t be = htobe64(v);
        os.write(reinterpret_cast<const char *>(&be), 8);
    }

    static uint64_t read_u64(std::istream &is)
    {
        uint64_t be;
        is.read(reinterpret_cast<char *>(&be), 8);
        return be64toh(be);
    }

    static void write_bytes(std::ostream &os, const std::vector<uint8_t> &data)
    {
        write_u64(os, data.size());
        os.write(reinterpret_cast<const char *>(data.data()), data.size());
    }

    static std::vector<uint8_t> read_bytes(std::istream &is)
    {
        uint64_t sz = read_u64(is);
        std::vector<uint8_t> data(sz);
        is.read(reinterpret_cast<char *>(data.data()), sz);
        return data;
    }
};