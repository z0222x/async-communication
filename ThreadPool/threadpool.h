#pragma once
#include<vector>
#include<queue>
#include<functional>
#include<condition_variable>
#include<mutex>
#include<atomic>
#include<iostream>
#include<thread>
#include<memory>
#include<utility>
#include<type_traits>
#include<future>

class ThreadPool {
private:
    std::vector<std::thread> workers;
    std::mutex mtx;
    std::queue<std::function<void()>> tasks;
    std::size_t maxQueueSize_=128;//任务队列最大数量
    std::condition_variable cv;
    bool stopping = false;
    std::atomic<size_t> completeTasks{ 0 };

public:
    explicit ThreadPool(size_t threadCount);
    ~ThreadPool();

    template<typename T,typename... Args>
    auto submit(T&& t, Args&&... args) {
         
        {
            std::lock_guard<std::mutex> lock(mtx);
            if (tasks.size() >= maxQueueSize_) {

                throw std::runtime_error("任务队列已经满了");

            }
        }

        using returnType = decltype(
            std::declval<T>()(std::declval<Args>()...));
        
        auto task = std::make_shared<std::packaged_task<returnType()>>(
            std::bind(
                std::forward<T>(t),
                std::forward<Args>(args)...));
        std::future<returnType> f = task->get_future();
        {
            std::lock_guard<std::mutex> lock(mtx);
            if (stopping) throw std::runtime_error("线程池关闭");
            std::function<void()> temtask = [task]() {
                (*task)();
            };
            tasks.push(temtask);
                
        }
        cv.notify_one();
        return f;

    }


};



























