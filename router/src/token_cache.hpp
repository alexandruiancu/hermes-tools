#pragma once
#include <string>
#include <unordered_map>
#include <mutex>
#include <optional>

// Simple thread‑safe in‑memory cache for token counts keyed by request hash
class TokenCache {
public:
    static TokenCache& instance() {
        static TokenCache instance;
        return instance;
    }

    // Return cached token count if present
    std::optional<int> get(const std::string& key) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = cache_.find(key);
        if (it != cache_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    // Store token count for a key
    void set(const std::string& key, int value) {
        std::lock_guard<std::mutex> lock(mutex_);
        cache_[key] = value;
    }

private:
    TokenCache() = default;
    std::unordered_map<std::string, int> cache_;
    std::mutex mutex_;
};
