FROM ubuntu:22.04

RUN apt-get update && \
    apt-get install -y g++ && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY . .

RUN g++ -std=c++17 -O2 -pthread examples/main.cpp -Iinclude -latomic -o mpt_example && \
    g++ -std=c++17 -O2 -pthread tests/unit_tests.cpp -Iinclude -latomic -o mpt_test && \
    g++ -std=c++17 -O2 -pthread benchmarks/microbench.cpp -Iinclude -latomic -o mpt_bench

CMD ["./mpt_test", "&&", "./mpt_example"]