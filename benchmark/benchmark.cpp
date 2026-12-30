#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "../include/Cache.h"

// Each workload runs RUNS times and the median is reported. Keys are built
// before the timer starts, so only cache work is measured, and GETs use a
// random order so the CPU cannot simply predict the next node.
static const int OPS = 1000000;
static const int RUNS = 5;
static const std::size_t CAPACITY = 100000;

static std::vector<std::string> makeKeys(const std::string& prefix, std::size_t count) {
    std::vector<std::string> keys;
    keys.reserve(count);
    for (std::size_t i = 0; i < count; ++i) keys.push_back(prefix + std::to_string(i));
    return keys;
}

static void fill(Cache& cache, const std::vector<std::string>& keys, const std::string& value) {
    for (const auto& key : keys) cache.set(key, value);
}

// setup() is not timed; body() must perform OPS operations.
template <typename Setup, typename Body>
static void run(const std::string& name, Setup setup, Body body) {
    std::vector<double> seconds;
    for (int r = 0; r < RUNS; ++r) {
        Cache cache(CAPACITY);
        setup(cache);
        const auto start = std::chrono::steady_clock::now();
        body(cache);
        const auto end = std::chrono::steady_clock::now();
        seconds.push_back(std::chrono::duration<double>(end - start).count());
    }
    std::sort(seconds.begin(), seconds.end());
    const double median = seconds[RUNS / 2];
    std::cout << "  " << std::left << std::setw(30) << name << std::right << std::fixed
              << std::setw(12) << static_cast<long long>(OPS / median) << " ops/sec"
              << std::setprecision(1) << std::setw(10) << median * 1e9 / OPS << " ns/op\n";
}

static void requireHits(long long actual, long long expected) {
    if (actual != expected) {
        std::cerr << "Benchmark invalid: expected " << expected << " hits, got " << actual << "\n";
        std::exit(1);
    }
}

int main() {
    const std::string value = "value-0123456789";
    const auto resident = makeKeys("key", CAPACITY);
    const auto fresh = makeKeys("new", OPS);
    const auto absent = makeKeys("absent", CAPACITY);

    std::mt19937 rng(42);
    std::vector<std::size_t> order(OPS);
    for (auto& index : order) index = rng() % CAPACITY;

    const auto empty = [](Cache&) {};
    const auto filled = [&](Cache& c) { fill(c, resident, value); };
    const auto getAll = [&](Cache& c, const std::vector<std::string>& keys, long long expected) {
        std::string out;
        long long hits = 0;
        for (std::size_t i : order) hits += c.get(keys[i], out);
        requireHits(hits, expected);
    };

    std::cout << "CacheCraft benchmark: " << OPS << " ops per run, capacity " << CAPACITY
              << ", median of " << RUNS << " runs\n";

    run("GET, 100% hits", filled, [&](Cache& c) { getAll(c, resident, OPS); });
    run("GET, 100% misses", filled, [&](Cache& c) { getAll(c, absent, 0); });
    run("SET, update existing key", filled, [&](Cache& c) {
        for (std::size_t i : order) c.set(resident[i], value);
    });
    run("SET, new key (90% evict)", empty, [&](Cache& c) {
        for (const auto& key : fresh) c.set(key, value);
    });
    run("SET with TTL, update existing", filled, [&](Cache& c) {
        for (std::size_t i : order) c.set(resident[i], value, 3600);
    });
    return 0;
}
