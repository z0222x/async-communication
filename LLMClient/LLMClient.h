#pragma once
#include<iostream>
#include<optional>




class LLMClient {

public:
	explicit LLMClient(std::string m);
	std::optional<std::string> generate(
		const std::string& prompt,
		std::string& error
	) const;

private:
	std::string model_;

};













