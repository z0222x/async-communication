#include<iostream>
#include"session.h"
#include<memory>
#include<utility>
#include<boost/asio.hpp>
#include<nlohmann/json.hpp>
#include<stdexcept>

constexpr std::size_t MAX_MESSAGE_SIZE = 64 * 1024;
using json = nlohmann::json;
void Session::handle_request(std::string line) {
	//1、解析json
	json request = json::parse(line);
	//2、验证message
	if (!request.contains("message") ||
		!request.at("message").is_string()) {
		throw std::runtime_error("无效message");
	}
	//3、提取prompt与request_id
	std::string request_id;
	std::string prompt;
	request.at("request_id").get_to(request_id);
	request.at("message").get_to(prompt);
	if(prompt.size()> MAX_MESSAGE_SIZE)
		throw std::runtime_error("无效message");


	if(noName){
		if (prompt.empty()) throw std::runtime_error("用户名不能为空！");
		clientName = prompt;
		noName = false;
		json reJson = {
			{"request_id",request_id},
		   {"ok",true},
		   {"reply","用户名创建成功！"}
		};
		enqueue_write(reJson.dump());
		return;
	}

	//创建本次请求上下文
	auto context = std::make_shared<RequestContext>();

	context->requestId = request_id;
	context->prompt = prompt;
	context->retryCount = 0;

	context->deadline = std::chrono::steady_clock::now()
		+ std::chrono::seconds(80);

	//启动第一次请求
	submitAttempt(context);


}

void Session::enqueue_write(std::string message)
{
	if (message.empty() || message.back() != '\n') message += '\n';
	boost::asio::dispatch(
		strand_,
		[self=shared_from_this(),message]() {
			bool writingJudge = !(self->writeQueue_).empty();
			self->writeQueue_.push_back(std::move(message));
			if (!writingJudge) {
				self->do_write();
			}
		});
}

void Session::do_read() {
	boost::asio::async_read_until(
		clientSocket,
		readBuffer_,
		'\n',
		boost::asio::bind_executor(
			strand_,
			[self = shared_from_this()](
				const boost::system::error_code& ec,
				std::size_t bytes_transferred
				) {

					if (ec ) {
						if (ec == boost::asio::error::eof) {//断开连接
							self->request_close();
						}
						else {
							std::cerr << "Read error: "
								<< ec.message() << '\n';
							/*std::cerr << "Read error: "
								<< ec.message()
								<< "\nError code: "
								<< ec.value()
								<< "\nError category: "
								<< ec.category().name()
								<< std::endl;*/
						}
						return;
					}
					std::istream input(&(self->readBuffer_));
					std::string rMessage;
					std::getline(input, rMessage);
					json jsrMessage = json::parse(rMessage);
					std::string quitMessage = jsrMessage.at("message").get<std::string>();
					if (quitMessage == "退出") {
						self->request_close();
						return;
					}
					if (!(self->noName))std::cout << self->clientName << "发送消息：" << rMessage << '\n';
					else std::cout << "服务端读取到注册消息：" << rMessage << '\n';
					self->handle_request(rMessage);
					
			})
		);
}

void Session::do_write() {
	if (writeQueue_.empty())  return;
	auto messagePtr = std::make_shared<std::string>(std::move(writeQueue_.front()));
	boost::asio::async_write(
		clientSocket,
		boost::asio::buffer(*messagePtr),
		boost::asio::bind_executor(
			strand_,
			[self = shared_from_this(), messagePtr](
				const boost::system::error_code& ec,
				std::size_t bytes_transferred
				) {
					if (ec) {
						std::cerr << "write error: "
							<< ec.message() << '\n';
						return;
					}
					self->writeQueue_.pop_front();
					/*if ((self->writeQueue_).empty()) {
						self->do_read();
					}
					else {
						self->do_write();
					}*/
					if (!(self->writeQueue_).empty()) self->do_write();
					else if (self->state_ == ConnectionState::closing) self->do_graceful_close();
					else self->do_read();
	
			})
	);
}


void Session::onAttemptFinished(
	std::shared_ptr<RequestContext> context,
	LLMResult result) {
	if (!context || context->finished || close) return;

	//检查客户端连接
	if (!clientSocket.is_open()) {
		context->finished = true;
		retryTimer.cancel();
		deadlineTimer.cancel();
		return;
	}
	//检查整个请求是否已经超时
	if (std::chrono::steady_clock::now() >= context->deadline) {
		context->finished = true;
		retryTimer.cancel();
		deadlineTimer.cancel();

		json response = {
			{"request_id",context->requestId},
			{"ok",false},
			{"error","请求超过总超时时间"}
		};
		enqueue_write(response.dump());
		return;
	}

	//请求成功
	if (result.success) {
		context->finished = true;
		retryTimer.cancel();
		deadlineTimer.cancel();
		
		json response = {
			{"request_id",context->requestId},
			{"ok",true},
			{"reply",result.reply}
		};
		enqueue_write(response.dump());
		return;
	}

	//请求失败  判断是否适合重试
	bool retryable = retrypolicy.shouldRetry(result);
	//判断重试是否达到上线
	if (retryable && context->retryCount < retrypolicy.maxRetries()) {
		scheduleRetry(context);
		return;
	}

	//不允许重试  或者 已经达到最大重试次数
	context->finished = true;
	retryTimer.cancel();
	deadlineTimer.cancel();

	std::string errorText = result.errorMessage;
	if (errorText.empty()) errorText = "上游模型请求失败";
    
	json response = {
		{"request_id",context->requestId},
		{"ok",false},
		{"error",errorText}
	};
	if (result.httpStatus > 0) {
		response["http_status"] = result.httpStatus;
	}

	enqueue_write(response.dump());


}


void Session::submitAttempt(
	std::shared_ptr<RequestContext> context)
{
	//检查请求状态
	if (!context || context->finished || close) {
		return;
	}
	auto now = std::chrono::steady_clock::now();

	//检查是否已经超过总超时时间
	if (now >= context->deadline) {
		context->finished = true;

		retryTimer.cancel();
		deadlineTimer.cancel();

		json reponse = {
			{"request_id",context->requestId},
			{"ok",false},
			{"error","请求超时"}
		};
		enqueue_write(reponse.dump());
		return;
	}

	//只在第一次请求时启动总超时定时器
	if (context->retryCount == 0) {
		deadlineTimer.expires_at(context->deadline);

		deadlineTimer.async_wait(
			boost::asio::bind_executor(
				strand_,
				[self=shared_from_this(),context](
					const boost::system::error_code& ec) {

						if (ec == boost::asio::error::operation_aborted)
							return;

						if (ec) {
							std::cerr << "总超时时间错误："
								<< ec.message() << '\n';
							return;
						}
						if (context->finished || self->close) return;

						//请求总超时
						context->finished = true;
						self->retryTimer.cancel();

						if (!self->clientSocket.is_open()) return;
                        
						json response = {
							{"request_id",context->requestId},
							{"ok",false},
							{"error","请求超过总超时时间!"}
						};
						self->enqueue_write(response.dump());
				}));

	}

	//检查LLMClient
	if (!llmClient_) {
		LLMResult result;
		result.error = LLMError::Unknown;
		result.errorMessage = "LLMClient未初始化";

		onAttemptFinished(context, std::move(result));
		return;
	}

	try {

		businessPool_.submit(
			[self=shared_from_this(),context]() {
				LLMResult result;

				try {
					result = self->llmClient_->generate(
						context->prompt);

				}
				catch (const std::exception& e) {
					result.success = false;
					result.error = LLMError::Unknown;
					result.errorMessage = e.what();
				}
				catch (...) {
					result.success = false;
					result.error = LLMError::Unknown;
					result.errorMessage = "未知异常";
				}

				boost::asio::post(
					self->strand_,
					[self,context,result]() {
						self->onAttemptFinished(
							context,
							std::move(result));
					});

			});

	}
	catch (const std::exception& e) {
		LLMResult result;
		result.success = false;
		result.error = LLMError::Unknown;
		result.errorMessage = std::string("业务线程池提交失败：") + e.what();
		onAttemptFinished(
			context,
			std::move(result));
	}

}

void Session::scheduleRetry(
	std::shared_ptr<RequestContext> context) {
	if (!context || context->finished || close) return;

	if (context->retryCount >= retrypolicy.maxRetries()) return;

	auto now = std::chrono::steady_clock::now();
    
	if (now >= context->deadline) return;
    
	auto delay = retrypolicy.getDelay(context->retryCount);
    
	if (now + delay >= context->deadline) return;

	retryTimer.expires_after(delay);

	retryTimer.async_wait(
		boost::asio::bind_executor(
			strand_,
			[self=shared_from_this(),context](
				const boost::system::error_code& ec) {
					if (ec == boost::asio::error::operation_aborted) {
						return;
					}
					if (ec) {
						std::cerr << "Retry timer error:" << ec.message() << '\n';
					}
					if (std::chrono::steady_clock::now()>=context->deadline) {
						return;
					}
					++context->retryCount;
					self->submitAttempt(context);

			}));

}




void Session::request_close() {
	if (state_ == ConnectionState::connected) return;
	state_ = ConnectionState::closing;
	std::cout << clientName << ",请求断开连接\n";
	retryTimer.cancel();
	deadlineTimer.cancel();

	json response = {
		{"request_id","0"},
		{"ok",true},
		{"reply","连接即将关闭"}
	};
	enqueue_write(response.dump());
}

void Session::do_graceful_close()
{
	if (state_ != ConnectionState::closing) return;
	
	boost::system::error_code ec;
	clientSocket.shutdown(
		tcp::socket::shutdown_send,
		ec);

	if (ec) {
		std::cerr << "服务端关闭连接出错：" << ec.message() << '\n';
		close_now();
		return;
	}
	wait_peer_close();

}

void Session::wait_peer_close() {//监听客户端是否关闭发送方向
	auto buffer = std::make_shared<std::array<char, 1>>();//判断是否客户端还发送数据

	clientSocket.async_read_some(
		boost::asio::buffer(*buffer),
		boost::asio::bind_executor(
			strand_,
			[self=shared_from_this(),buffer](
				const boost::system::error_code& ec,
				std::size_t bytes
			) {
					if (ec == boost::asio::error::eof) {
						std::cout<<self->clientName << "客户端已经关闭连接！\n";
						self->close_now();
						return;
					}
					if (ec) {
						std::cerr << "等待客户端关闭失败！" << ec.message()<<'\n';
						self->close_now();
						return;
					}

					if (bytes > 0) {
						std::cerr << "接收到额外数据！\n";
						self->wait_peer_close();
						return;
					}
			}
		)
		);

}

void Session::close_now() {
	if (state_ == ConnectionState::closed) return;
	state_ = ConnectionState::closed;

	boost::system::error_code ec;
	if (clientSocket.is_open()) clientSocket.close(ec);
	if (ec) {
		std::cerr << "服务端关闭失败:" << ec.message() << '\n';
	}
	std::cout << clientName << "服务端关闭对应客户session\n";
}




Session::Session(boost::asio::io_context& io, tcp::socket cs, ThreadPool& p, std::shared_ptr<LLMClient> llm)
	:clientSocket(std::move(cs)), 
	readBuffer_(64*1024),
	noName(true),
	strand_(boost::asio::make_strand(io)), 
	businessPool_(p),
	llmClient_(llm),
	retryTimer(io),
	deadlineTimer(io),
	state_(ConnectionState::connected)
{}

void Session::start() {

	boost::asio::dispatch(
		strand_,
		[self=shared_from_this()]() {
			self->do_read();
		});

}













