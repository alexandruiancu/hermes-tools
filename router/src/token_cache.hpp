#pragma once
#include <string>
#include <unordered_map>
#include <mutex>
#include <optional>
#include <atomic>

// Token counts reported by a backend for a single request
struct CachedTokenCounts {
    long long prompt_tokens = 0;    // total prompt tokens processed
    long long cached_tokens = 0;    // prompt tokens served from the backend's prompt cache
    long long predicted_tokens = 0; // tokens generated in the response
};

// Thread-safe in-memory cache of token counts keyed by request hash
class TokenCache {
public:
    static TokenCache& instance() {
        static TokenCache instance;
        return instance;
    }

    // Return cached token counts if present; records a hit or miss
    std::optional<CachedTokenCounts> get(const std::string& key) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = cache_.find(key);
        if (it != cache_.end()) {
            hits_.fetch_add(1, std::memory_order_relaxed);
            return it->second;
        }
        misses_.fetch_add(1, std::memory_order_relaxed);
        return std::nullopt;
    }

    void set(const std::string& key, const CachedTokenCounts& counts) {
        std::lock_guard<std::mutex> lock(mutex_);
        cache_[key] = counts;
    }

    long long hits() const { return hits_.load(std::memory_order_relaxed); }
    long long misses() const { return misses_.load(std::memory_order_relaxed); }

private:
    TokenCache() = default;
    std::unordered_map<std::string, CachedTokenCounts> cache_;
    std::mutex mutex_;
    std::atomic<long long> hits_{0};
    std::atomic<long long> misses_{0};
};