#pragma once
#include<memory>
#include<boost/asio.hpp>
#include<string>
#include<deque>
#include"LLMClient.h"
#include"threadpool.h"


using Strand = boost::asio::strand<boost::asio::io_context::executor_type>;
using boost::asio::ip::tcp;

class Session :
	public std::enable_shared_from_this<Session>
{
private:
	tcp::socket clientSocket;
	boost::asio::streambuf readBuffer_;//保存尚未处理完的数据
	std::string clientName;
	bool noName = true;
	Strand strand_;
	std::deque<std::string> writeQueue_;//缓存已经大模型返回的消息
	ThreadPool& businessPool_;
	std::shared_ptr<LLMClient> llmClient_;
	bool close = false;//避免重复关闭
	void enqueue_write(std::string message);
	void do_read();
	void do_write();
	void handle_request(std::string line);

public:
	explicit Session(boost::asio::io_context& io,tcp::socket cs,ThreadPool& p,std::shared_ptr<LLMClient> llm);
	void start();

};

















