# Merkle Patricia Trie (MPT) – Blockchain State DB

## Build

```bash
g++ -std=c++17 -O2 -pthread examples/main.cpp -Iinclude -o mpt_example
g++ -std=c++17 -O2 -pthread tests/unit_tests.cpp -Iinclude -o mpt_test
g++ -std=c++17 -O2 -pthread benchmarks/microbench.cpp -Iinclude -o mpt_bench
```
