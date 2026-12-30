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
  on every `SET`/`GET`/`SIZE` call, so stale keys don't sit around unused forever.

Changing or deleting a key leaves its old heap entry behind, because a heap
cannot remove from the middle. Stale entries are skipped when they reach the
top, and the heap is rebuilt from live keys once more than about half of it is
stale, so its size stays O(capacity).

## Complexity

| Operation      | Time Complexity  |
|----------------|-------------------|
| `SET`, no TTL  | O(1) average      |
| `SET` with TTL | O(log n) heap push |
| `GET`          | O(1) average      |
| LRU eviction   | O(1)               |
| Expiry check   | O(1) when nothing is due / O(log n) per expired key |
| Space          | O(capacity)        |

## Edge cases handled (see `tests/test_cache.cpp`)

- Updating an existing key refreshes its value and recency without duplicating it
- Inserting past capacity evicts the correct (least recently used) entry
- Recently accessed keys are protected from eviction
- Reading an expired key behaves as a cache miss, not stale data
- Keys set without a TTL never expire
- Empty-cache lookups and explicit deletes are handled cleanly
- Extending or removing a TTL is not undone by the old heap entry
- Zero, negative and very large TTLs are handled without undefined behaviour
- Random operations are compared against a simple reference LRU model

## Limitations

- Not thread-safe: even `GET` changes the LRU order, so sharing needs a lock
- Capacity counts keys, not bytes
- If many keys expire together, the next call removes all of them at once

## Benchmark results

Measured with `benchmark/benchmark.cpp` on an Intel Core i3-10110U laptop
(Ubuntu on WSL2, `g++ -O2`, single thread): 1,000,000 operations per workload
on a cache with a capacity of 100,000 keys.

| Workload                         | Throughput       | Average time |
|----------------------------------|------------------|--------------|
| `GET`, all hits                  | 2.36M ops/sec    | 424 ns       |
| `GET`, all misses                | 7.43M ops/sec    | 135 ns       |
| `SET`, update existing key       | 2.36M ops/sec    | 424 ns       |
| `SET`, new key (90% cause evict) | 5.91M ops/sec    | 169 ns       |
| `SET` with TTL, update existing  | 1.38M ops/sec    | 725 ns       |

Each figure is the median of 3 program runs, and each program run reports the
median of 5 passes. One of the 3 runs was much slower for `GET` (0.52M hits/sec),
so expect variation on a laptop. New-key `SET`s run in sequential key order while
the other workloads use random order, so those rows are not directly comparable.

## Build & run

```bash
make            # builds the CLI -> ./cachecraft
make test       # builds and runs the unit tests
make benchmark  # builds and runs the throughput benchmark
```

On Windows without `make` (MinGW-w64 `g++`, run from the project folder):

```
g++ -std=c++17 -O2 -Wall -Wextra -static -I include src/main.cpp src/HashTable.cpp src/Cache.cpp -o cachecraft.exe
g++ -std=c++17 -O2 -Wall -Wextra -static -I include tests/test_cache.cpp src/HashTable.cpp src/Cache.cpp -o test_cache.exe
g++ -std=c++17 -O2 -Wall -Wextra -static -I include benchmark/benchmark.cpp src/HashTable.cpp src/Cache.cpp -o benchmark.exe
```

## CLI usage

```
CacheCraft - In-Memory Cache Engine (capacity = 5)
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
