#include "../include/Cache.h"
#include <chrono>
#include <limits>
#include <memory>
#include <utility>

long long Cache::nowMillis() {
    using namespace std::chrono;
    // steady_clock never jumps. system_clock moves when Windows syncs the time
    // or the user changes it, which would expire keys early or late.
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

long long Cache::expiryFromTtl(long long ttlSeconds) {
    const long long now = nowMillis();
    const long long max = std::numeric_limits<long long>::max();
    if (ttlSeconds > (max - now) / 1000) return max; // would overflow: clamp
    return now + ttlSeconds * 1000;
}

Cache::Cache(std::size_t cap) : capacity(cap), table(16) {
    // Sentinel nodes simplify every insert/remove — we never touch a
    // real "nullptr->prev" case.
    head = new CacheNode("", "", NO_TTL);
    tail = new CacheNode("", "", NO_TTL);
    head->next = tail;
    tail->prev = head;
}

Cache::~Cache() {
    CacheNode* curr = head;
    while (curr) {
        CacheNode* next = curr->next;
        delete curr;
        curr = next;
    }
}

void Cache::addToHead(CacheNode* node) {
    node->prev = head;
    node->next = head->next;
    head->next->prev = node;
    head->next = node;
}

void Cache::unlinkNode(CacheNode* node) {
    node->prev->next = node->next;
    node->next->prev = node->prev;
}

void Cache::moveToHead(CacheNode* node) {
    unlinkNode(node);
    addToHead(node);
}

void Cache::destroyNode(CacheNode* node) {
    unlinkNode(node);
    table.remove(node->key);
    delete node;
}

void Cache::evictLRU() {
    CacheNode* lru = tail->prev;
    if (lru == head) return; // cache is empty
    destroyNode(lru);
}

bool Cache::isExpired(const CacheNode* node) const {
    if (node->expiryTime == NO_TTL) return false;
    return nowMillis() >= node->expiryTime;
}

void Cache::activeExpirySweep() {
    if (expiryHeap.empty()) return;

    // Compare times first. Usually nothing is due, so we stop after one
    // comparison without hashing the top key.
    const long long now = nowMillis();
    while (!expiryHeap.empty() && expiryHeap.top().expiryTime <= now) {
        const ExpiryEntry& top = expiryHeap.top();
        CacheNode* node = table.find(top.key);

        // Lazy deletion: the key may have been deleted, evicted or given a new
        // TTL since this entry was pushed. Only trust it if the times match.
        if (node != nullptr && node->expiryTime == top.expiryTime) {
            destroyNode(node);
        }
        expiryHeap.pop(); // `top` is invalid from here on
    }
}

void Cache::rebuildExpiryHeap() {
    std::vector<ExpiryEntry> live;
    for (CacheNode* n = head->next; n != tail; n = n->next) {
        if (n->expiryTime != NO_TTL) live.push_back({n->expiryTime, n->key});
    }
    // Building a heap from a whole vector is O(n), not O(n log n).
    expiryHeap = ExpiryHeap(std::greater<ExpiryEntry>(), std::move(live));
}

void Cache::pushExpiry(const std::string& key, long long expiry) {
    // Each live key needs at most one heap entry, so above 2x at least half are
    // stale. The rebuild cost is spread over the pushes that created them.
    if (expiryHeap.size() > 2 * table.size() + 64) {
        rebuildExpiryHeap(); // already includes `key`, whose node is up to date
        return;
    }
    expiryHeap.push({expiry, key});
}

void Cache::set(const std::string& key, const std::string& value, long long ttlSeconds) {
    activeExpirySweep();

    if (ttlSeconds != NO_TTL && ttlSeconds <= 0) {
        del(key);
        return;
    }
    const long long expiry = (ttlSeconds == NO_TTL) ? NO_TTL : expiryFromTtl(ttlSeconds);

    CacheNode* existing = table.find(key);
    if (existing != nullptr) {
        existing->value = value;
        existing->expiryTime = expiry;
        moveToHead(existing);
    } else {
        // unique_ptr frees the node if table.insert() throws (out of memory).
        auto node = std::make_unique<CacheNode>(key, value, expiry);
        table.insert(key, node.get());
        addToHead(node.release()); // the list owns it now

        if (table.size() > capacity) {
            evictLRU();
        }
    }

    if (expiry != NO_TTL) {
        pushExpiry(key, expiry);
    }
}

bool Cache::get(const std::string& key, std::string& valueOut) {
    activeExpirySweep();

    CacheNode* node = table.find(key);
    if (node == nullptr) {
        return false;
    }
    if (isExpired(node)) {
        // Lazy expiry: the key expired between the sweep and this check.
        destroyNode(node);
        return false;
    }

    moveToHead(node);
    valueOut = node->value;
    return true;
}

void Cache::del(const std::string& key) {
    CacheNode* node = table.find(key);
    if (node != nullptr) destroyNode(node);
}

std::size_t Cache::size() {
    activeExpirySweep();
    return table.size();
}

void Cache::clear() {
    CacheNode* curr = head->next;
    while (curr != tail) {
        CacheNode* next = curr->next;
        delete curr;
        curr = next;
    }
    head->next = tail;
    tail->prev = head;
    table.clear();
    expiryHeap = ExpiryHeap();
}
