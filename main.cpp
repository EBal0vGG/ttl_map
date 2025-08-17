#include <cassert>
#include <iostream>
#include <chrono>
#include <thread>

#include "ttl_map.hpp"

int main() {
    using Clock = std::chrono::steady_clock;

    // --- Тест 1: set/get ---
    {
        std::vector<std::tuple<std::string,std::string,uint32_t>> init;
        KVStorage<Clock> kv(init);

        kv.set("a", "one", 5);
        auto v = kv.get("a");
        assert(v.has_value() && v.value() == "one");

        std::cout << "Test 1 passed\n";
    }

    // --- Тест 2: remove ---
    {
        std::vector<std::tuple<std::string,std::string,uint32_t>> init;
        KVStorage<Clock> kv(init);

        kv.set("b", "two", 5);
        bool removed = kv.remove("b");
        assert(removed);
        assert(!kv.get("b").has_value());

        std::cout << "Test 2 passed\n";
    }

    // --- Тест 3: getManySorted ---
    {
        std::vector<std::tuple<std::string,std::string,uint32_t>> init;
        KVStorage<Clock> kv(init);

        kv.set("d", "val1", 5);
        kv.set("b", "val2", 5);
        kv.set("d", "val3", 5); // обновление ключа d
        kv.set("e", "val4", 5);

        auto res = kv.getManySorted("c", 2);
        assert(res.size() == 2);
        assert(res[0].first == "d" && res[0].second == "val3");
        assert(res[1].first == "e" && res[1].second == "val4");

        std::cout << "Test 3 passed\n";
    }

    // --- Тест 4: TTL истечение ---
    {
        std::vector<std::tuple<std::string,std::string,uint32_t>> init;
        KVStorage<Clock> kv(init);

        kv.set("x", "temp", 1);
        std::this_thread::sleep_for(std::chrono::seconds(2));

        auto v = kv.get("x");
        assert(!v.has_value()); // должно протухнуть

        std::cout << "Test 4 passed\n";
    }

    // --- Тест 5: removeOneExpiredEntry ---
    {
        std::vector<std::tuple<std::string,std::string,uint32_t>> init;
        KVStorage<Clock> kv(init);

        kv.set("y", "val", 1);
        std::this_thread::sleep_for(std::chrono::seconds(2));

        auto expired = kv.removeOneExpiredEntry();
        assert(expired.has_value());
        assert(expired->first == "y");

        std::cout << "Test 5 passed\n";
    }

    std::cout << "All tests passed!\n";
}