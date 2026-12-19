#pragma once
#include <condition_variable>
#include <mutex>
#include <queue>
#include <optional>

namespace kv {
    template <typename T>
    class TaskQueue {
        public:
        void push(T value) {
            std::lock_guard<std::mutex> lock(mutex_);
            items_.push(value);
            cv_.notify_one();
        }
        std::optional<T> pop() {
            std::unique_lock<std::mutex> lock(mutex_);
            while(items_.empty() && !closed_) {
                cv_.wait(lock);
            }
            if (items_.empty()) {
                return std::nullopt;
            }
            T value = items_.front();
            items_.pop();
            return value;
        }
        void close() {
            std::lock_guard<std::mutex> lock(mutex_);
            closed_ = true;
            cv_.notify_all();
        }
        private:
        std::queue<T> items_;
        std::mutex mutex_;
        std::condition_variable cv_;
        bool closed_ = false;
    };
}