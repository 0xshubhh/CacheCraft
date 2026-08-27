#include <cassert>
#include <iostream>
#include <thread>
#include <chrono>
#include "../include/Cache.h"

// Lightweight assert-based tests — no external framework needed,
// keeps the project dependency-free and easy for anyone to build.

void test_basic_set_get() {
    Cache cache(3);
    cache.set("a", "1");
    std::string val;
    assert(cache.get("a", val) == true);
    assert(val == "1");
    std::cout << "[PASS] test_basic_set_get\n";
}

void test_update_existing_key() {
    Cache cache(3);
    cache.set("a", "1");
    cache.set("a", "2"); // should overwrite, not duplicate
    std::string val;
    cache.get("a", val);
    assert(val == "2");
    assert(cache.size() == 1);
    std::cout << "[PASS] test_update_existing_key\n";
}

void test_eviction_at_capacity() {
    Cache cache(2);
    cache.set("a", "1");
    cache.set("b", "2");
    cache.set("c", "3"); // should evict "a" (least recently used)

    std::string val;
    assert(cache.get("a", val) == false); // evicted
    assert(cache.get("b", val) == true);
    assert(cache.get("c", val) == true);
    assert(cache.size() == 2);
    std::cout << "[PASS] test_eviction_at_capacity\n";
}

void test_lru_order_respects_recent_access() {
    Cache cache(2);
    cache.set("a", "1");
    cache.set("b", "2");

    std::string val;
    cache.get("a", val);       // "a" is now most recently used
    cache.set("c", "3");       // should evict "b", not "a"

    assert(cache.get("a", val) == true);
    assert(cache.get("b", val) == false);
    assert(cache.get("c", val) == true);
    std::cout << "[PASS] test_lru_order_respects_recent_access\n";
}

void test_expired_key_access() {
    Cache cache(3);
    cache.set("a", "1", 1); // expires in 1 second
    std::this_thread::sleep_for(std::chrono::milliseconds(1100));

    std::string val;
    assert(cache.get("a", val) == false); // should behave as a miss
    std::cout << "[PASS] test_expired_key_access\n";
}

void test_key_with_no_ttl_never_expires() {
    Cache cache(3);
    cache.set("a", "1"); // no TTL
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    std::string val;
    assert(cache.get("a", val) == true);
    std::cout << "[PASS] test_key_with_no_ttl_never_expires\n";
}

void test_empty_cache_lookup() {
    Cache cache(3);
    std::string val;
    assert(cache.get("missing", val) == false);
    std::cout << "[PASS] test_empty_cache_lookup\n";
}

void test_delete_key() {
    Cache cache(3);
    cache.set("a", "1");
    cache.del("a");
    std::string val;
    assert(cache.get("a", val) == false);
    assert(cache.size() == 0);
    std::cout << "[PASS] test_delete_key\n";
}

void test_clear_cache() {
    Cache cache(3);
    cache.set("a", "1");
    cache.set("b", "2");
    cache.clear();
    assert(cache.size() == 0);
    std::cout << "[PASS] test_clear_cache\n";
}

int main() {
    test_basic_set_get();
    test_update_existing_key();
    test_eviction_at_capacity();
    test_lru_order_respects_recent_access();
    test_expired_key_access();
    test_key_with_no_ttl_never_expires();
    test_empty_cache_lookup();
    test_delete_key();
    test_clear_cache();

    std::cout << "\nAll tests passed.\n";
    return 0;
}
