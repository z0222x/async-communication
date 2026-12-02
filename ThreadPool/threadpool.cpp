#include"threadpool.h"
#include<iostream>
#include<stdexcept>

ThreadPool::ThreadPool(size_t threadCount) {
	if (threadCount == 0) throw std::invalid_argument("参数值无效");

	auto twhile = [this]() {
		while (true) {
			std::unique_lock<std::mutex> lock(mtx);
			cv.wait(lock, [this]() {
				return stopping || !tasks.empty();
				});
			if (stopping && tasks.empty()) return;
			auto task = std::move(tasks.front());
			tasks.pop();
			lock.unlock();

			try {
				task();
			}
			catch (const std::exception& e) {
				std::cerr << e.what() << '\n';
			}
			catch (...) {
				std::cerr << "未知的任务错误\n";
			}
			completeTasks++;
		}
	};
	
	for (int i = 0; i < threadCount; i++) {
		workers.emplace_back(twhile);

	}

}



ThreadPool::~ThreadPool() {
	{
		std::lock_guard<std::mutex> lock(mtx);
		stopping = true;
	}
	cv.notify_all();
	for (int i = 0; i < workers.size(); i++) workers[i].join();
}


















