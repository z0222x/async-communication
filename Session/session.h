#pragma once
#include<memory>
#include<boost/asio.hpp>
#include<string>
#include<deque>
#include"LLMClient.h"
#include"threadpool.h"
#include"RetryPolicy.h"
#include"common.h"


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
	ConnectionState state_{
		ConnectionState::connected
	};
	struct RequestContext {
		std::string requestId;//标识当前请求
		std::string prompt;//请求内容
		unsigned int retryCount = 0;//已经重试次数
		std::chrono::steady_clock::time_point deadline;//整个请求解释时间
		bool finished = false;//防止超时以及正常完成重复响应
	};

	RetryPolicy retrypolicy;
	//下一次请求什么时候开始
	boost::asio::steady_timer retryTimer;
	//整个请求的总超时计时器
	boost::asio::steady_timer deadlineTimer;

		
	void enqueue_write(std::string message);
	void do_read();
	void do_write();
	void handle_request(std::string line);
	void submitAttempt(std::shared_ptr<RequestContext> context);
	void onAttemptFinished(
		std::shared_ptr<RequestContext> context,
		LLMResult result);
	void scheduleRetry(
		std::shared_ptr<RequestContext> context);
	void request_close();
	void do_graceful_close();
	void wait_peer_close();
	void close_now();

public:
	explicit Session(boost::asio::io_context& io,tcp::socket cs,ThreadPool& p,std::shared_ptr<LLMClient> llm);
	void start();

};

















