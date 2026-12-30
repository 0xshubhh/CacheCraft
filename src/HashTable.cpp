#include "../include/HashTable.h"

HashTable::HashTable(std::size_t initialBuckets)
    : buckets(initialBuckets == 0 ? 1 : initialBuckets), numEntries(0) {}

std::uint64_t HashTable::hashKey(const std::string& key) {
    std::uint64_t hash = 5381;
    for (unsigned char c : key) {
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    }
    return hash;
}

std::size_t HashTable::bucketIndex(const std::string& key) const {
    return static_cast<std::size_t>(hashKey(key) % buckets.size());
}

void HashTable::rehash() {
    std::vector<Bucket> newBuckets(buckets.size() * 2);

    for (auto& bucket : buckets) {
        while (!bucket.empty()) {
            const std::size_t idx =
                static_cast<std::size_t>(hashKey(bucket.front().first) % newBuckets.size());
            // splice relinks the existing list node: no string copy, no allocation.
            newBuckets[idx].splice(newBuckets[idx].end(), bucket, bucket.begin());
        }
    }

    buckets = std::move(newBuckets);
}

void HashTable::insert(const std::string& key, CacheNode* node) {
    for (auto& entry : buckets[bucketIndex(key)]) {
        if (entry.first == key) {
            entry.second = node; // overwrite existing: size is unchanged, so never rehash
            return;
        }
    }

    // Grow if this new entry would push the load factor above 0.75.
    if (numEntries + 1 > buckets.size() * 3 / 4) {
        rehash();
    }
    // Recompute the index: rehash() may have changed the bucket count.
    buckets[bucketIndex(key)].emplace_back(key, node);
    numEntries++;
}

CacheNode* HashTable::find(const std::string& key) const {
    for (const auto& entry : buckets[bucketIndex(key)]) {
        if (entry.first == key) {
            return entry.second;
        }
    }
    return nullptr;
}

void HashTable::remove(const std::string& key) {
    auto& bucket = buckets[bucketIndex(key)];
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
