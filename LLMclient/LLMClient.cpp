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
std::optional<std::string> LLMClient::generate(
	const std::string& prompt,
	std::string& error) const {

    #ifdef _WIN32
	  SetConsoleOutputCP(CP_UTF8);
	  SetConsoleCP(CP_UTF8);
    #endif

    //获取API
	const char* apiKey = std::getenv("DASHSCOPE_API_KEY");
	if (apiKey == nullptr || *apiKey == '\0') {
		error = "DASHSCOPE_API_KEY不存在";
		return std::nullopt;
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
		error = std::to_string(static_cast<int>(result.error()));
		return std::nullopt;
	}

	if (result->status < 200 || result->status >= 300) {
		error = "上游API HTTP状态码: " + std::to_string(result->status);
		return std::nullopt;
	}

	json response;
	try {
		response = json::parse(result->body);
	}
	catch (const json::parse_error& e) {
		error = e.what();
		return std::nullopt;
	}

	if (!response.contains("output")) {
		error = "无output数组";
		return std::nullopt;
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
		error = "模型响应中没有找到普通文本内容";
		return std::nullopt;
	}

	return ans;


}
















