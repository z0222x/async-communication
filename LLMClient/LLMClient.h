#pragma once
#include<iostream>
#include<optional>
#include"common.h"




class LLMClient {

public:
	explicit LLMClient(std::string m);
	LLMResult generate(
		const std::string& prompt) const;
	

private:
	std::string model_;

};













