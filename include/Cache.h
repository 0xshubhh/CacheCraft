#ifndef CACHE_H
#define CACHE_H

#include <cstddef>
#include <functional>
#include <queue>
#include <string>
#include <vector>
#include "HashTable.h"

// A node is both a hash-table value AND a doubly linked list node —
// this dual role is exactly what makes get()/put() O(1): the hash
// table gives instant access to the node, and the node's prev/next
// pointers let us reorder it in the LRU list without any scanning.
struct CacheNode {
    std::string key;
    std::string value;
    long long expiryTime; // steady-clock milliseconds; -1 means "never expires"
    CacheNode* prev;
    CacheNode* next;

    CacheNode(const std::string& k, const std::string& v, long long exp)
        : key(k), value(v), expiryTime(exp), prev(nullptr), next(nullptr) {}
};

// Entry pushed onto the min-heap so we can always find "what expires
// next" without scanning every key.
struct ExpiryEntry {
    long long expiryTime;
    std::string key;
    bool operator>(const ExpiryEntry& other) const {
        return expiryTime > other.expiryTime;
    }
};

// Not thread-safe: even get() modifies the LRU list.
class Cache {
public:
    static constexpr long long NO_TTL = -1;

    explicit Cache(std::size_t capacity);
    ~Cache();

    // The cache owns raw node pointers. The default copy would copy those
    // pointers and both destructors would free them (double free).
    Cache(const Cache&) = delete;
    Cache& operator=(const Cache&) = delete;

    // NO_TTL means the key never expires. Any other ttlSeconds <= 0 means
    // "already expired", so the key is removed rather than stored.
    void set(const std::string& key, const std::string& value, long long ttlSeconds = NO_TTL);

    // Returns true and fills valueOut if the key exists and hasn't expired.
    bool get(const std::string& key, std::string& valueOut);

    void del(const std::string& key);

    // Number of live keys. Sweeps first, so expired keys are not counted.
    std::size_t size();
    void clear();

    // Heap entries, including stale ones. Exposed so tests can check it stays bounded.
    std::size_t expiryHeapSize() const { return expiryHeap.size(); }

private:
    using ExpiryHeap =
        std::priority_queue<ExpiryEntry, std::vector<ExpiryEntry>, std::greater<ExpiryEntry>>;

    std::size_t capacity;
    HashTable table;

    // Sentinel-based doubly linked list: head->next is most recently
    // used, tail->prev is least recently used. Sentinels remove all
    // the null-pointer edge cases from insert/remove logic.
    CacheNode* head;
    CacheNode* tail;

    ExpiryHeap expiryHeap;

    void addToHead(CacheNode* node);
    void unlinkNode(CacheNode* node);
    void moveToHead(CacheNode* node);
    void destroyNode(CacheNode* node); // unlink + remove from table + delete
    void evictLRU();
    bool isExpired(const CacheNode* node) const;

    // Removes every key whose TTL has passed.
    void activeExpirySweep();

    // Pushes an expiry, first rebuilding the heap if it is mostly stale entries.
    void pushExpiry(const std::string& key, long long expiry);
    void rebuildExpiryHeap();

    static long long expiryFromTtl(long long ttlSeconds);
    static long long nowMillis();
};

#endif // CACHE_H
