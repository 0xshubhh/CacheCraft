#include <iostream>
#include <sstream>
#include <string>
#include "../include/Cache.h"

// Handles: SET key value [EX seconds]
static void handleSet(Cache& cache, std::istringstream& args) {
    const char* usage = "Usage: SET key value [EX seconds]  (no spaces in value, seconds > 0)\n";
    std::string key, value, flag, extra;
    long long ttl = Cache::NO_TTL;

    if (!(args >> key >> value)) {
        std::cout << usage;
        return;
    }
    if (args >> flag) {
        if (flag != "EX" || !(args >> ttl) || ttl <= 0 || (args >> extra)) {
            std::cout << usage;
            return;
        }
    }
    cache.set(key, value, ttl);
    std::cout << "OK\n";
}

// Simple command loop:
//   SET key value [EX seconds]
//   GET key
//   DEL key
//   SIZE
//   CLEAR
//   EXIT
int main() {
    const std::size_t capacity = 5;
    // Plain ASCII only: the default Windows console garbles UTF-8 dashes.
    std::cout << "CacheCraft - In-Memory Cache Engine (capacity = " << capacity << ")\n";
    std::cout << "Commands: SET key value [EX seconds] | GET key | DEL key | SIZE | CLEAR | EXIT\n\n";

    Cache cache(capacity);
    std::string line;

    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) break;

        std::istringstream iss(line);
        std::string cmd, key, value;
        iss >> cmd;

        if (cmd == "SET") {
            handleSet(cache, iss);

        } else if (cmd == "GET") {
            if (!(iss >> key)) {
                std::cout << "Usage: GET key\n";
            } else if (cache.get(key, value)) {
                std::cout << value << "\n";
            } else {
                std::cout << "(nil)\n";
            }

        } else if (cmd == "DEL") {
            if (!(iss >> key)) {
                std::cout << "Usage: DEL key\n";
            } else {
                cache.del(key);
                std::cout << "OK\n";
            }

        } else if (cmd == "SIZE") {
            std::cout << cache.size() << "\n";

        } else if (cmd == "CLEAR") {
            cache.clear();
            std::cout << "OK\n";

        } else if (cmd == "EXIT") {
            break;

        } else if (!cmd.empty()) {
            std::cout << "Unknown command: " << cmd << "\n";
        }
    }

    std::cout << "Goodbye.\n";
    return 0;
}
