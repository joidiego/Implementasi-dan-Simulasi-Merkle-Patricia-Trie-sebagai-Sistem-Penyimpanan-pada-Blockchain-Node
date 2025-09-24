#pragma once
#include <atomic>
#include <vector>
#include <thread>
#include <mutex>
#include <functional> 

class EpochManager
{
    static std::atomic<uint64_t> global_epoch_;
    static thread_local uint64_t local_epoch_;
    static std::vector<std::pair<uint64_t, std::function<void()>>> deferred_;
    static std::mutex deferred_mutex_;

public:
    static void enter()
    {
        local_epoch_ = global_epoch_.load(std::memory_order_relaxed);
    }

    static void leave()
    {
        uint64_t e = global_epoch_.load(std::memory_order_relaxed);
        if (e != local_epoch_)
        {
            std::lock_guard<std::mutex> lock(deferred_mutex_);
            for (auto it = deferred_.begin(); it != deferred_.end();)
            {
                if (it->first < e)
                {
                    it->second();
                    it = deferred_.erase(it);
                }
                else
                {
                    ++it;
                }
            }
            local_epoch_ = e;
        }
    }

    static void defer(std::function<void()> f)
    {
        std::lock_guard<std::mutex> lock(deferred_mutex_);
        deferred_.emplace_back(local_epoch_ + 1, std::move(f));
    }

    static void advance_epoch()
    {
        global_epoch_.fetch_add(1, std::memory_order_relaxed);
    }
};

// Definitions
thread_local uint64_t EpochManager::local_epoch_ = 0;
std::atomic<uint64_t> EpochManager::global_epoch_{0};
std::vector<std::pair<uint64_t, std::function<void()>>> EpochManager::deferred_;
std::mutex EpochManager::deferred_mutex_;