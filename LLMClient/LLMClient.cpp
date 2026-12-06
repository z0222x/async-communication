#include"LLMClient.h"

#include<httplib.h>
#include<nlohmann/json.hpp>

#include<cstdlib>
#include<chrono>
#include<iostream>
#include<stdexcept>


#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include<windows.h>
#endif

LLMClient::LLMClient(std::string m)
	:model_(std::move(m)){}


using json = nlohmann::json;
LLMResult LLMClient::generate(
	const std::string& prompt) const {

    #ifdef _WIN32
	  SetConsoleOutputCP(CP_UTF8);
	  SetConsoleCP(CP_UTF8);
    #endif

	LLMResult lresult;

    //获取API
	const char* apiKey = std::getenv("DASHSCOPE_API_KEY");
	if (apiKey == nullptr || *apiKey == '\0') {
		lresult.success = false;
		lresult.error = LLMError::AuthenticationFiled;
		lresult.httpStatus = 401;
		lresult.errorMessage = "DASHSCOPE_API_KEY不存在";
		return lresult;
	}

	//创建https client
	httplib::SSLClient client("dashscope.aliyuncs.com");
	//设置Bearer Token
	client.set_bearer_token_auth(apiKey);

	//设置超时时间
	client.set_connection_timeout(std::chrono::seconds(10));
	client.set_read_timeout(std::chrono::seconds(90));
	client.set_write_timeout(std::chrono::seconds(20));

	//构建请求json
	json request = {
		{"model",model_},
		{"instructions","你是一个百事通，你可以聊天、处理疑惑等等任何问题，尽量简短回答"},
		{"input",prompt}
	};

	auto result = client.Post(
	    "/compatible-mode/v1/responses",
		request.dump(),
		"application/json"
	);


	if (!result) {
		lresult.success = false;
		lresult.error = LLMError::UpstreamUnavailable;
		lresult.httpStatus = 500;
		lresult.errorMessage = std::to_string(static_cast<int>(result.error()));
		return lresult;
	}


	if (result->status < 200 || result->status >= 300) {
		lresult.success = false;
		lresult.error = LLMError::Unknown;
		lresult.httpStatus = result->status;
		lresult.errorMessage = "上游API HTTP状态码: " + std::to_string(result->status);
		return lresult;
	}

	json response;
	try {
		response = json::parse(result->body);
	}
	catch (const json::parse_error& e) {

		lresult.success = false;
		lresult.error = LLMError::Unknown;
		lresult.httpStatus = result->status;
		lresult.errorMessage = e.what();
		return lresult;
	}

	if (!response.contains("output")) {

		lresult.success = false;
		lresult.error = LLMError::Unknown;
		lresult.httpStatus = result->status;
		lresult.errorMessage = "无output数组";
		return lresult;
	}
	std::string ans;

	for (auto& item : response.at("output")) {
		if (item.value("type", "") != "message") continue;
		if (!item.contains("content")) continue;
		for (auto& part : item.at("content")) {
			if (part.value("type", "") != "output_text") continue;
			if (!part.contains("text")) continue;
			if (!part.at("text").is_string()) continue;
			ans += part.at("text").get<std::string>();
		}

	}

	if (ans.empty()) {
		lresult.success = false;
		lresult.error = LLMError::Unknown;
		lresult.httpStatus = result->status;
		lresult.errorMessage = "模型响应中没有找到普通文本内容";
		return lresult;
	}


	lresult.success = true;
	lresult.reply = ans;
	lresult.error = LLMError::None;
	lresult.httpStatus = result->status;

	return lresult;

}















