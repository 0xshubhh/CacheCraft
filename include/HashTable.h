#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <string>
#include <list>
#include <vector>
#include <utility>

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
    explicit HashTable(size_t initialBuckets = 16);

    // Insert or overwrite the pointer stored for `key`.
    void insert(const std::string& key, CacheNode* node);

    // Returns the node for `key`, or nullptr if not present.
    CacheNode* find(const std::string& key) const;

    // Removes the entry for `key` (does not delete the node itself —
    // the Cache class owns node lifetime).
    void remove(const std::string& key);

    void clear();
    size_t size() const { return numEntries; }

private:
    // Polynomial rolling hash (djb2-style), then modulo bucket count.
    size_t hashFunction(const std::string& key) const;

    // Doubles bucket count and re-inserts all entries once load factor
    // exceeds 0.75 — keeps average chain length short.
    void rehash();

    std::vector<std::list<std::pair<std::string, CacheNode*>>> buckets;
    size_t numEntries;
};

#endif // HASHTABLE_H
