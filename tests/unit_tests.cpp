#include <cassert>
#include <iostream>
#include "mpt.hpp"

void test_basic()
{
    MerklePatriciaTrie mpt;
    mpt.put({0x01}, {0xAA});
    assert(mpt.get({0x01}) == std::vector<uint8_t>{0xAA});
    assert(mpt.get({0x02}).empty());
    mpt.put({0x01}, {0xBB});
    assert(mpt.get({0x01}) == std::vector<uint8_t>{0xBB});
    std::cout << "✓ Basic ops\n";
}

void test_snapshot()
{
    MerklePatriciaTrie mpt;
    mpt.put({0x10}, {0x01});
    auto snap = mpt.snapshot();
    mpt.put({0x20}, {0x02});
    assert(snap->get({0x10}) == std::vector<uint8_t>{0x01});
    assert(snap->get({0x20}).empty());
    std::cout << "✓ Snapshot isolation\n";
}

int main()
{
    test_basic();
    test_snapshot();
    std::cout << "All tests passed!\n";
    return 0;
}