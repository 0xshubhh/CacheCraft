# CacheCraft — In-Memory Cache Engine

A from-scratch, in-memory caching engine written in C++ that supports O(1)
get/put operations, automatic LRU (Least Recently Used) eviction on capacity
overflow, and TTL (time-based) key expiry — mirroring the core mechanics
behind systems like Redis and Memcached.

## Why this project

Applications that need fast, repeated access to data (session storage, API
response caching, computed-value memoization) can't hit a database or
recompute a value every time. A cache engine sits in front of that data,
serving hot data instantly while automatically managing memory by evicting
stale or unused entries — which is exactly what this project builds, from
the hash table up.

## Architecture

**1. Storage layer — custom hash table (`HashTable.h/.cpp`)**
A hash table built from scratch (not `std::unordered_map`) using separate
chaining for collision handling and automatic rehashing once load factor
exceeds 0.75. Maps `key -> CacheNode*` for O(1) average lookup.

**2. Recency tracking — doubly linked list**
Every `CacheNode` is simultaneously an entry in a doubly linked list,
ordered by recency (most-recently-used at the head, least-recently-used at
the tail). Because the hash table gives a direct pointer to a node, moving
it to the head or removing it from the tail is O(1) — no scanning required.

**3. Expiry layer — min-heap**
Keys set with a TTL are pushed onto a min-heap keyed by expiry timestamp.
This means the engine can always find "what expires next" in O(log n)
without scanning every key. Expiry is handled two ways:
- **Lazy:** checked when a key is accessed via `GET`.
- **Active:** a sweep pops already-expired entries off the top of the heap
  on every `SET`/`GET` call, so stale keys don't sit around unused forever.

## Complexity

| Operation      | Time Complexity  |
|----------------|-------------------|
| `SET`          | O(1) average      |
| `GET`          | O(1) average      |
| LRU eviction   | O(1)               |
| Expiry check   | O(1) amortized (lazy) / O(log n) per active pop |
| Space          | O(capacity)        |

## Edge cases handled (see `tests/test_cache.cpp`)

- Updating an existing key refreshes its value and recency without duplicating it
- Inserting past capacity evicts the correct (least recently used) entry
- Recently accessed keys are protected from eviction
- Reading an expired key behaves as a cache miss, not stale data
- Keys set without a TTL never expire
- Empty-cache lookups and explicit deletes are handled cleanly

## Benchmark results

Measured on 1,000,000 operations (`benchmark/benchmark.cpp`):

```
SET: 0.186s total  →  ~5,362,740 ops/sec
GET: 0.062s total  →  ~16,093,348 ops/sec
```

## Build & run

```bash
make            # builds the CLI -> ./cachecraft
make test       # builds and runs the unit tests
make benchmark  # builds and runs the throughput benchmark
```

## CLI usage

```
CacheCraft — In-Memory Cache Engine (capacity = 5)
Commands: SET key value [EX seconds] | GET key | DEL key | SIZE | CLEAR | EXIT

> SET name shubham
OK
> GET name
shubham
> SET temp val EX 1
OK
> GET temp
val
> SIZE
2
> EXIT
Goodbye.
```

## Project structure

```
CacheCraft/
├── include/
│   ├── HashTable.h
│   ├── Cache.h
├── src/
│   ├── HashTable.cpp
│   ├── Cache.cpp
│   ├── main.cpp
├── tests/
│   └── test_cache.cpp
├── benchmark/
│   └── benchmark.cpp
├── Makefile
└── README.md
```
