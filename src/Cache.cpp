#include "../include/Cache.h"
#include <chrono>

long long Cache::nowMillis() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

Cache::Cache(size_t cap) : capacity(cap), table(16) {
    // Sentinel nodes simplify every insert/remove — we never touch a
    // real "nullptr->prev" case.
    head = new CacheNode("", "", -1);
    tail = new CacheNode("", "", -1);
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

void Cache::removeNode(CacheNode* node) {
    node->prev->next = node->next;
    node->next->prev = node->prev;
}

void Cache::moveToHead(CacheNode* node) {
    removeNode(node);
    addToHead(node);
}

void Cache::evictLRU() {
    CacheNode* lru = tail->prev;
    if (lru == head) return; // cache is empty
    removeNode(lru);
    table.remove(lru->key);
    delete lru;
}

bool Cache::isExpired(const CacheNode* node) const {
    if (node->expiryTime == -1) return false;
    return nowMillis() >= node->expiryTime;
}

void Cache::activeExpirySweep() {
    // Only pop entries that are (a) at the top of the heap and (b)
    // actually still expired according to the live node — a node's
    // TTL may have been overwritten since it was pushed, so we
    // double-check against the real node rather than trusting the
    // heap entry blindly (this is the standard "lazy deletion" pattern
    // for heaps that can't support arbitrary key removal).
    while (!expiryHeap.empty()) {
        const ExpiryEntry& top = expiryHeap.top();
        CacheNode* node = table.find(top.key);

        if (node == nullptr) {
            // Node was deleted/evicted already — stale heap entry.
            expiryHeap.pop();
            continue;
        }
        if (node->expiryTime != top.expiryTime) {
            // Node's TTL was updated since this heap entry was pushed.
            expiryHeap.pop();
            continue;
        }
        if (!isExpired(node)) {
            break; // top of heap isn't expired yet, and heap is sorted
        }

        // Genuinely expired — remove it.
        removeNode(node);
        table.remove(node->key);
        delete node;
        expiryHeap.pop();
    }
}

void Cache::set(const std::string& key, const std::string& value, long long ttlSeconds) {
    activeExpirySweep();

    long long expiry = (ttlSeconds < 0) ? -1 : nowMillis() + ttlSeconds * 1000;

    CacheNode* existing = table.find(key);
    if (existing != nullptr) {
        existing->value = value;
        existing->expiryTime = expiry;
        moveToHead(existing);
        if (expiry != -1) {
            expiryHeap.push({expiry, key});
        }
        return;
    }

    CacheNode* node = new CacheNode(key, value, expiry);
    addToHead(node);
    table.insert(key, node);
    if (expiry != -1) {
        expiryHeap.push({expiry, key});
    }

    if (table.size() > capacity) {
        evictLRU();
    }
}

bool Cache::get(const std::string& key, std::string& valueOut) {
    activeExpirySweep();

    CacheNode* node = table.find(key);
    if (node == nullptr) {
        return false;
    }
    if (isExpired(node)) {
        // Lazy expiry: caught here even if the active sweep hasn't run.
        removeNode(node);
        table.remove(key);
        delete node;
        return false;
    }

    moveToHead(node);
    valueOut = node->value;
    return true;
}

void Cache::del(const std::string& key) {
    CacheNode* node = table.find(key);
    if (node == nullptr) return;
    removeNode(node);
    table.remove(key);
    delete node;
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
    while (!expiryHeap.empty()) expiryHeap.pop();
}
