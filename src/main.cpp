#include <iostream>
#include <sstream>
#include <string>
#include "../include/Cache.h"

// Simple command loop:
//   SET key value [EX seconds]
//   GET key
//   DEL key
//   SIZE
//   CLEAR
//   EXIT
int main() {
    size_t capacity = 5;
    std::cout << "CacheCraft — In-Memory Cache Engine (capacity = " << capacity << ")\n";
    std::cout << "Commands: SET key value [EX seconds] | GET key | DEL key | SIZE | CLEAR | EXIT\n\n";

    Cache cache(capacity);
    std::string line;

    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) break;

        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "SET") {
            std::string key, value, exFlag;
            long long ttl = -1;
            iss >> key >> value;
            if (iss >> exFlag) {
                if (exFlag == "EX") {
                    iss >> ttl;
                } else {
                    std::cout << "Unknown flag: " << exFlag << "\n";
                    continue;
                }
            }
            cache.set(key, value, ttl);
            std::cout << "OK\n";

        } else if (cmd == "GET") {
            std::string key, value;
            iss >> key;
            if (cache.get(key, value)) {
                std::cout << value << "\n";
            } else {
                std::cout << "(nil)\n";
            }

        } else if (cmd == "DEL") {
            std::string key;
            iss >> key;
            cache.del(key);
            std::cout << "OK\n";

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
