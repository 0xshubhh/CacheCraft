#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <cstddef>
#include <cstdint>
#include <list>
#include <string>
#include <utility>
#include <vector>

// Forward declaration — the actual node lives in Cache.h since it's
// shared between the hash table (for O(1) lookup) and the doubly
// linked list (for O(1) recency tracking).
struct CacheNode;

// A custom hash table built from scratch (no std::unordered_map) so the
// project demonstrates real understanding of hashing + collision handling,
// not just STL usage. Uses separate chaining for collisions and grows
// (rehashes) automatically to keep operations close to O(1).
class HashTable {
public:
    // A request for 0 buckets is raised to 1, so "hash % buckets" is always valid.
    explicit HashTable(std::size_t initialBuckets = 16);

    // Insert or overwrite the pointer stored for `key`.
    void insert(const std::string& key, CacheNode* node);

    // Returns the node for `key`, or nullptr if not present.
    CacheNode* find(const std::string& key) const;

    // Removes the entry for `key` (does not delete the node itself —
    // the Cache class owns node lifetime).
    void remove(const std::string& key);

    void clear();
    std::size_t size() const { return numEntries; }
    std::size_t bucketCount() const { return buckets.size(); }

private:
    using Bucket = std::list<std::pair<std::string, CacheNode*>>;

    // djb2 hash. uint64_t rather than unsigned long, which is only
    // 32 bits on Windows but 64 bits on Linux.
    static std::uint64_t hashKey(const std::string& key);

    std::size_t bucketIndex(const std::string& key) const;

    // Doubles the bucket count and moves every entry to its new bucket.
    void rehash();

    std::vector<Bucket> buckets;
    std::size_t numEntries;
};

#endif // HASHTABLE_H
