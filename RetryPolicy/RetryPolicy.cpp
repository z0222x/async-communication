#include"RetryPolicy.h"
#include<random>
#include<iostream>



unsigned int RetryPolicy:: maxRetries() const {
	return maxRetries_;
}


bool RetryPolicy::shouldRetry(const LLMResult& result) const {
	
	if (result.success)  return false;
	
	switch (result.error) {
	    case::LLMError::ConnectionFailed:
		case::LLMError::RateLimited:
		case::LLMError::UpstreamUnavailable:
			return true;

		case::LLMError::AuthenticationFiled:
		case::LLMError::InvalidRequest:
		case::LLMError::InvaildReponse:
			return false;

		case::LLMError::None:
		case::LLMError::Unknown:
			break;
	}
	
	if (result.httpStatus == 429
		|| result.httpStatus == 500
		|| result.httpStatus == 502
		|| result.httpStatus == 503
		|| result.httpStatus == 504) return true;

	return false;

}

std::chrono::milliseconds RetryPolicy::getDelay(
	unsigned int retryIndex) const {

	std::chrono::milliseconds cap = baseDelay_;
	for (int i = 0; i < retryIndex; i++) {
		
		if (cap >= maxDelay_) {
			cap = maxDelay_;
			break;
		}
		cap *= 2;
	}
	
	thread_local std::mt19937 gen{
		std::random_device{}()
	};
	std::uniform_int_distribution<int> dist(0, cap.count());
	int delay = dist(gen);

	std::chrono::milliseconds ans(delay);
	return ans;
}






