#include <chrono>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <list>
#include <random>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include "../include/Cache.h"

// Lightweight tests — no external framework needed, keeps the project
// dependency-free and easy for anyone to build.
//
// CHECK is used instead of assert() because -DNDEBUG removes every assert,
// which would make a broken build print "All tests passed".
#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::cerr << "[FAIL] " << __func__ << " line " << __LINE__       \
                      << ": " #cond "\n";                                    \
            std::exit(1);                                                    \
        }                                                                    \
    } while (0)

// Copying a cache would double free its nodes, so it must not compile.
static_assert(!std::is_copy_constructible<Cache>::value, "Cache must not be copyable");
static_assert(!std::is_copy_assignable<Cache>::value, "Cache must not be copyable");

void test_basic_set_get() {
    Cache cache(3);
    cache.set("a", "1");
    std::string val;
    CHECK(cache.get("a", val) == true);
    CHECK(val == "1");
    std::cout << "[PASS] test_basic_set_get\n";
}

void test_update_existing_key() {
    Cache cache(3);
    cache.set("a", "1");
    cache.set("a", "2"); // should overwrite, not duplicate
    std::string val;
    cache.get("a", val);
    CHECK(val == "2");
    CHECK(cache.size() == 1);
    std::cout << "[PASS] test_update_existing_key\n";
}

void test_eviction_at_capacity() {
    Cache cache(2);
    cache.set("a", "1");
    cache.set("b", "2");
    cache.set("c", "3"); // should evict "a" (least recently used)

    std::string val;
    CHECK(cache.get("a", val) == false); // evicted
    CHECK(cache.get("b", val) == true);
    CHECK(cache.get("c", val) == true);
    CHECK(cache.size() == 2);
    std::cout << "[PASS] test_eviction_at_capacity\n";
}

void test_lru_order_respects_recent_access() {
    Cache cache(2);
    cache.set("a", "1");
    cache.set("b", "2");

    std::string val;
    cache.get("a", val);       // "a" is now most recently used
    cache.set("c", "3");       // should evict "b", not "a"

    CHECK(cache.get("a", val) == true);
    CHECK(cache.get("b", val) == false);
    CHECK(cache.get("c", val) == true);
    std::cout << "[PASS] test_lru_order_respects_recent_access\n";
}

void test_expired_key_access() {
    Cache cache(3);
    cache.set("a", "1", 1); // expires in 1 second
    std::this_thread::sleep_for(std::chrono::milliseconds(1100));

    std::string val;
    CHECK(cache.get("a", val) == false); // should behave as a miss
    std::cout << "[PASS] test_expired_key_access\n";
}

void test_key_with_no_ttl_never_expires() {
    Cache cache(3);
    cache.set("a", "1"); // no TTL
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    std::string val;
    CHECK(cache.get("a", val) == true);
    std::cout << "[PASS] test_key_with_no_ttl_never_expires\n";
}

void test_empty_cache_lookup() {
    Cache cache(3);
    std::string val;
    CHECK(cache.get("missing", val) == false);
    std::cout << "[PASS] test_empty_cache_lookup\n";
}

void test_delete_key() {
    Cache cache(3);
    cache.set("a", "1");
    cache.del("a");
    std::string val;
    CHECK(cache.get("a", val) == false);
    CHECK(cache.size() == 0);
    std::cout << "[PASS] test_delete_key\n";
}

void test_clear_cache() {
    Cache cache(3);
    cache.set("a", "1");
    cache.set("b", "2");
    cache.clear();
    CHECK(cache.size() == 0);
    std::cout << "[PASS] test_clear_cache\n";
}

void test_hash_collisions_and_rehash() {
    // djb2 multiplies by 33, and 33 % 16 == 1, so with 16 buckets keys made of
    // the same letters always land in the same bucket.
    HashTable table(16);
    CacheNode a("ab", "1", -1), b("ba", "2", -1);
    table.insert("ab", &a);
    table.insert("ba", &b);
    CHECK(table.find("ab") == &a && table.find("ba") == &b);
    table.remove("ab");
    CHECK(table.find("ab") == nullptr && table.find("ba") == &b);

    // 12 of 16 buckets is exactly 0.75: no growth yet. The 13th entry grows it.
    HashTable grow(16);
    for (int i = 0; i < 12; ++i) grow.insert("k" + std::to_string(i), &a);
    grow.insert("k0", &b); // overwriting must not grow the table
    CHECK(grow.bucketCount() == 16 && grow.size() == 12);
    for (int i = 12; i < 5000; ++i) grow.insert("k" + std::to_string(i), &a);
    CHECK(grow.bucketCount() > 16 && grow.size() == 5000);
    CHECK(grow.find("k0") == &b);
    for (int i = 1; i < 5000; ++i) CHECK(grow.find("k" + std::to_string(i)) == &a);

    HashTable zero(0); // used to divide by zero
    zero.insert("x", &a);
    CHECK(zero.find("x") == &a);
    std::cout << "[PASS] test_hash_collisions_and_rehash\n";
}

void test_tiny_capacities() {
    std::string val;
    Cache one(1);
    one.set("a", "1");
    one.set("a", "2"); // move-to-head on a single-element list
    CHECK(one.get("a", val) && val == "2");
    one.set("b", "3");
    CHECK(!one.get("a", val) && one.get("b", val) && one.size() == 1);

    Cache none(0); // stores nothing
    none.set("a", "1", 100);
    CHECK(!none.get("a", val) && none.size() == 0);
    std::cout << "[PASS] test_tiny_capacities\n";
}

void test_ttl_edge_values() {
    Cache cache(5);
    std::string val;
    cache.set("neg", "1");
    cache.set("neg", "2", -5); // used to become a key that never expires
    cache.set("zero", "1", 0);
    CHECK(!cache.get("neg", val) && !cache.get("zero", val));
    cache.set("huge", "1", std::numeric_limits<long long>::max()); // used to overflow
    CHECK(cache.get("huge", val));
    std::cout << "[PASS] test_ttl_edge_values\n";
}

void test_ttl_changes_and_size() {
    Cache cache(5);
    std::string val;
    cache.set("extended", "1", 1);
    cache.set("extended", "2", 100); // the stale 1s heap entry must not remove it
    cache.set("persisted", "1", 1);
    cache.set("persisted", "2");     // no TTL any more
    cache.set("recreated", "1", 1);
    cache.del("recreated");
    cache.set("recreated", "2", 100);
    cache.set("gone", "1", 1);
    std::this_thread::sleep_for(std::chrono::milliseconds(1100));
    CHECK(cache.size() == 3); // "gone" is not counted, even without a GET
    CHECK(cache.get("extended", val) && val == "2");
    CHECK(cache.get("persisted", val) && val == "2");
    CHECK(cache.get("recreated", val) && val == "2");
    std::cout << "[PASS] test_ttl_changes_and_size\n";
}

void test_expiry_heap_stays_bounded() {
    Cache cache(10);
    cache.set("anchor", "v", 100); // expires first, so it holds the top of the heap
    for (int i = 0; i < 100000; ++i) cache.set("k", "v", 3600);
    CHECK(cache.size() == 2);
    CHECK(cache.expiryHeapSize() <= 2 * 10 + 65); // used to be 100,001
    std::cout << "[PASS] test_expiry_heap_stays_bounded\n";
}

// Runs random operations on the cache and on a slow but obviously correct
// LRU model, and checks that they always agree.
void test_random_operations_match_model() {
    std::mt19937 rng(42);
    for (std::size_t capacity : {1, 2, 7, 50}) {
        Cache cache(capacity);
        std::list<std::pair<std::string, std::string>> model; // front = most recent
        for (int step = 0; step < 50000; ++step) {
            const std::string key = "k" + std::to_string(rng() % (capacity * 2 + 1));
            auto it = model.begin();
            while (it != model.end() && it->first != key) ++it;

            const unsigned op = rng() % 100;
            if (op < 50) {
                const std::string value = std::to_string(step);
                // Half get a long TTL, to exercise the heap without expiring.
                cache.set(key, value, rng() % 2 ? 100000 : Cache::NO_TTL);
                if (it != model.end()) model.erase(it);
                model.emplace_front(key, value);
                if (model.size() > capacity) model.pop_back();
            } else if (op < 90) {
                std::string val;
                const bool hit = cache.get(key, val);
                CHECK(hit == (it != model.end()));
                if (hit) {
                    CHECK(val == it->second);
                    model.splice(model.begin(), model, it);
                }
            } else if (op < 99 || step % 50 != 0) {
                cache.del(key);
                if (it != model.end()) model.erase(it);
            } else {
                cache.clear();
                model.clear();
            }
            CHECK(cache.size() == model.size());
        }
    }
    std::cout << "[PASS] test_random_operations_match_model\n";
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
    test_hash_collisions_and_rehash();
    test_tiny_capacities();
    test_ttl_edge_values();
    test_ttl_changes_and_size();
    test_expiry_heap_stays_bounded();
    test_random_operations_match_model();

    std::cout << "\nAll tests passed.\n";
    return 0;
}
