#pragma once
#include<iostream>

enum class LLMError {
	None,
	ConnectionFailed,
	ReadTimeout,
	AuthenticationFiled,
	RateLimited,
	UpstreamUnavailable,
	InvalidRequest,
	InvaildReponse,
	Unknown
};

struct LLMResult {
	bool success = false;
	std::string reply;
	LLMError error = LLMError::None;
	int httpStatus = 0;
	std::string errorMessage;
};


enum class ConnectionState {
	connected,
	closing,
	closed
};









