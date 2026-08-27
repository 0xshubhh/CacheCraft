#include "../include/HashTable.h"

HashTable::HashTable(size_t initialBuckets) : numEntries(0) {
    buckets.resize(initialBuckets);
}

size_t HashTable::hashFunction(const std::string& key) const {
    // djb2 hash — simple, fast, and spreads keys well for short strings.
    unsigned long hash = 5381;
    for (unsigned char c : key) {
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    }
    return static_cast<size_t>(hash) % buckets.size();
}

void HashTable::rehash() {
    size_t newBucketCount = buckets.size() * 2;
    std::vector<std::list<std::pair<std::string, CacheNode*>>> newBuckets(newBucketCount);

    for (auto& bucket : buckets) {
        for (auto& entry : bucket) {
            unsigned long hash = 5381;
            for (unsigned char c : entry.first) {
                hash = ((hash << 5) + hash) + c;
            }
            size_t idx = static_cast<size_t>(hash) % newBucketCount;
            newBuckets[idx].push_back(entry);
        }
    }

    buckets = std::move(newBuckets);
}

void HashTable::insert(const std::string& key, CacheNode* node) {
    // Load factor check before insert — keeps chains short.
    if (numEntries + 1 > buckets.size() * 3 / 4) {
        rehash();
    }

    size_t idx = hashFunction(key);
    for (auto& entry : buckets[idx]) {
        if (entry.first == key) {
            entry.second = node; // overwrite existing
            return;
        }
    }
    buckets[idx].emplace_back(key, node);
    numEntries++;
}

CacheNode* HashTable::find(const std::string& key) const {
    size_t idx = hashFunction(key);
    for (const auto& entry : buckets[idx]) {
        if (entry.first == key) {
            return entry.second;
        }
    }
    return nullptr;
}

void HashTable::remove(const std::string& key) {
    size_t idx = hashFunction(key);
    auto& bucket = buckets[idx];
    for (auto it = bucket.begin(); it != bucket.end(); ++it) {
        if (it->first == key) {
            bucket.erase(it);
            numEntries--;
            return;
        }
    }
}

void HashTable::clear() {
    for (auto& bucket : buckets) {
        bucket.clear();
    }
    numEntries = 0;
}
