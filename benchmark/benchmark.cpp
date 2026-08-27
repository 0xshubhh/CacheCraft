#include <iostream>
#include <chrono>
#include <string>
#include "../include/Cache.h"

// Measures raw ops/sec for SET and GET separately, to back up the
// O(1) claim with real numbers rather than just theory.
int main() {
    const int N = 1000000;
    Cache cache(100000); // large capacity so we're measuring hashing/list
                          // overhead, not constant eviction churn

    // --- Benchmark SET ---
    auto startSet = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < N; ++i) {
        cache.set("key" + std::to_string(i), "value" + std::to_string(i));
    }
    auto endSet = std::chrono::high_resolution_clock::now();
    double setSeconds = std::chrono::duration<double>(endSet - startSet).count();
    double setOpsPerSec = N / setSeconds;

    // --- Benchmark GET ---
    std::string val;
    auto startGet = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < N; ++i) {
        cache.get("key" + std::to_string(i), val);
    }
    auto endGet = std::chrono::high_resolution_clock::now();
    double getSeconds = std::chrono::duration<double>(endGet - startGet).count();
    double getOpsPerSec = N / getSeconds;

    std::cout << "Benchmark results (" << N << " operations):\n";
    std::cout << "  SET: " << setSeconds << "s total, "
              << static_cast<long long>(setOpsPerSec) << " ops/sec\n";
    std::cout << "  GET: " << getSeconds << "s total, "
              << static_cast<long long>(getOpsPerSec) << " ops/sec\n";

    return 0;
}
