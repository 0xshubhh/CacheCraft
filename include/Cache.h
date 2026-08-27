#ifndef CACHE_H
#define CACHE_H

#include <string>
#include <queue>
#include <vector>
#include "HashTable.h"

// A node is both a hash-table value AND a doubly linked list node —
// this dual role is exactly what makes get()/put() O(1): the hash
// table gives instant access to the node, and the node's prev/next
// pointers let us reorder it in the LRU list without any scanning.
struct CacheNode {
    std::string key;
    std::string value;
    long long expiryTime; // epoch milliseconds; -1 means "never expires"
    CacheNode* prev;
    CacheNode* next;

    CacheNode(const std::string& k, const std::string& v, long long exp)
        : key(k), value(v), expiryTime(exp), prev(nullptr), next(nullptr) {}
};

// Entry pushed onto the min-heap so we can always find "what expires
// next" in O(log n) without scanning every key.
struct ExpiryEntry {
    long long expiryTime;
    std::string key;
    bool operator>(const ExpiryEntry& other) const {
        return expiryTime > other.expiryTime;
    }
};

class Cache {
public:
    explicit Cache(size_t capacity);
    ~Cache();

    // ttlSeconds = -1 means the key never expires.
    void set(const std::string& key, const std::string& value, long long ttlSeconds = -1);

    // Returns true and fills valueOut if the key exists and hasn't expired.
    bool get(const std::string& key, std::string& valueOut);

    void del(const std::string& key);
    size_t size() const { return table.size(); }
    void clear();

private:
    size_t capacity;
    HashTable table;

    // Sentinel-based doubly linked list: head->next is most recently
    // used, tail->prev is least recently used. Sentinels remove all
    // the null-pointer edge cases from insert/remove logic.
    CacheNode* head;
    CacheNode* tail;

    std::priority_queue<ExpiryEntry, std::vector<ExpiryEntry>, std::greater<ExpiryEntry>> expiryHeap;

    void addToHead(CacheNode* node);
    void removeNode(CacheNode* node);
    void moveToHead(CacheNode* node);
    void evictLRU();
    bool isExpired(const CacheNode* node) const;

    // Pops any already-expired entries sitting at the top of the heap.
    // Lazy w.r.t. timing (only runs on access), but keeps the cache
    // from silently holding stale entries indefinitely.
    void activeExpirySweep();

    static long long nowMillis();
};

#endif // CACHE_H
