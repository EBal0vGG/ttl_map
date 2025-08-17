#pragma once
#include <string>
#include <string_view>
#include <map>
#include <unordered_map>
#include <queue>
#include <optional>
#include <vector>
#include <tuple>
#include <span>
#include <chrono>

template<typename Clock>
class KVStorage {
public:
    explicit KVStorage(std::span<std::tuple<std::string, std::string, uint32_t>> entries,
                       Clock clock = Clock())
        : clock_(clock)
    {
        for (auto& [k, v, ttl] : entries) {
            set(std::move(k), std::move(v), ttl);
        }
    }

    ~KVStorage() = default;

    void set(std::string key, std::string value, uint32_t ttl) {
        auto expire_time = ttl == 0
            ? TimePoint::max()
            : (clock_.now() + std::chrono::seconds(ttl));

        Entry entry{std::move(value), expire_time};
        auto it = data_.lower_bound(key);

        if (it != data_.end() && it->first == key) {
            it->second = entry;
            index_[key] = it;
        } else {
            auto inserted = data_.emplace_hint(it, key, entry);
            index_[inserted->first] = inserted;
        }

        expirations_.emplace(expire_time, key);
    }

    bool remove(std::string_view key) {
        auto it = index_.find(std::string(key));
        if (it == index_.end()) return false;

        data_.erase(it->second);
        index_.erase(it);
        return true;
    }

    std::optional<std::string> get(std::string_view key) const {
        auto it = index_.find(std::string(key));
        if (it == index_.end()) return std::nullopt;

        auto& entry = it->second->second;
        if (entry.expire <= clock_.now()) return std::nullopt;
        return entry.value;
    }

    std::vector<std::pair<std::string, std::string>>
    getManySorted(std::string_view key, uint32_t count) const {
        std::vector<std::pair<std::string, std::string>> result;
        auto it = data_.lower_bound(std::string(key));

        while (it != data_.end() && result.size() < count) {
            if (it->second.expire > clock_.now()) {
                result.emplace_back(it->first, it->second.value);
            }
            ++it;
        }
        return result;
    }

    std::optional<std::pair<std::string, std::string>> removeOneExpiredEntry() {
        while (!expirations_.empty()) {
            auto [t, k] = expirations_.top();
            auto it = index_.find(k);

            if (it == index_.end()) {
                expirations_.pop();
                continue;
            }

            auto& entry = it->second->second;
            if (entry.expire <= clock_.now()) {
                auto kv = std::make_pair(it->first, entry.value);
                data_.erase(it->second);
                index_.erase(it);
                expirations_.pop();
                return kv;
            } else {
                break;
            }
        }
        return std::nullopt;
    }

private:
    using TimePoint = typename Clock::time_point;

    struct Entry {
        std::string value;
        TimePoint expire;
    };

    Clock clock_;
    std::map<std::string, Entry> data_;
    std::unordered_map<std::string, typename std::map<std::string, Entry>::iterator> index_;

    using ExpRecord = std::pair<TimePoint, std::string>;
    struct Greater {
        bool operator()(const ExpRecord& a, const ExpRecord& b) const {
            return a.first > b.first;
        }
    };
    mutable std::priority_queue<ExpRecord, std::vector<ExpRecord>, Greater> expirations_;
};