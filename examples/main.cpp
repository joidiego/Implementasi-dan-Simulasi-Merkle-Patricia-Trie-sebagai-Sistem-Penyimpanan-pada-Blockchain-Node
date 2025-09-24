#include <iostream>
#include <vector>
#include "mpt.hpp"

int main()
{
    MerklePatriciaTrie mpt;
    mpt.put({0x12, 0x34}, {0xDE, 0xAD, 0xBE, 0xEF});
    auto val = mpt.get({0x12, 0x34});
    std::cout << "Retrieved: ";
    for (uint8_t b : val)
        printf("%02X ", b);
    std::cout << "\nRoot hash prefix: ";
    auto h = mpt.root_hash();
    for (int i = 0; i < 8; ++i)
        printf("%02X", h[i]);
    std::cout << "\nSnapshot created.\n";
    auto snap = mpt.snapshot();
    return 0;
}