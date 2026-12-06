#pragma once
#include"common.h"
#include<iostream>
#include<chrono>

class RetryPolicy {
private:
	unsigned int maxRetries_ = 2;
	std::chrono::milliseconds baseDelay_{ 500 };
	std::chrono::milliseconds maxDelay_{ 5000 };


public:

	unsigned int maxRetries() const;
	bool shouldRetry(const LLMResult& result) const;

	std::chrono::milliseconds getDelay(
		unsigned int retryIndex) const;


};












