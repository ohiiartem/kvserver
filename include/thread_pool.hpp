#pragma once
#include <cstddef>
#include <functional>
#include <thread>
#include <vector>
#include <utility>
#include "task_queue.hpp"

namespace kv {
    class ThreadPool {
        public:
        explicit ThreadPool(std::size_t size) {
            for (std::size_t i = 0; i < size;i++) {
                workers_.emplace_back([this] { worker_loop(); });
            }
        }

        void submit(std::function<void()> task) {
            queue_.push(std::move(task));
        }

        ~ThreadPool() {
            queue_.close();
            for (auto& worker : workers_) worker.join();
        }

        private:
        TaskQueue<std::function<void()>> queue_;
        std::vector<std::thread> workers_;

        void worker_loop() {
            while (true) {
                auto task = queue_.pop();
                if (!task) {
                    break;
                }
                (*task)();
            }
        }
    };
}