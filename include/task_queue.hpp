#pragma once
#include <condition_variable>
#include <mutex>
#include <queue>

namespace kv {
    class TaskQueue {
        public:
        void push(int value) {
            std::lock_guard<std::mutex> lock(mutex_);
            items_.push(value);
            cv_.notify_one();
        }
        int pop() {
            std::unique_lock<std::mutex> lock(mutex_);
            while(items_.empty()) {
                cv_.wait(lock);
            }
            int value = items_.front();
            items_.pop();
            return value;
        }
        private:
        std::queue<int> items_;
        std::mutex mutex_;
        std::condition_variable cv_;
    };
}