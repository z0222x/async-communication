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

	//将llm任务提交給业务线程池
	//业务线程调用llmclient->generate()
	businessPool_.submit(
		[self=shared_from_this(),request_id,prompt]() {
			std::string errorLLM;
			auto ans = (self->llmClient_)->generate(prompt, errorLLM);
			json response;
			if ((!errorLLM.empty()) || (!ans)) {
				response = {
				   {"request_id",request_id},
				   {"ok",false},
				   {"error",errorLLM}
				};
			}
			else {
				response = {
				   {"request_id",request_id},
				   {"ok",true},
				   {"reply",ans}
				};
			}
			boost::asio::post(
				self->strand_,
				[self , response]() {
					self->enqueue_write(std::move(response.dump()));
				});

		});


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
					if (ec) {
						if (ec == boost::asio::error::eof) {//断开连接
							std::cout <<self->clientName<<"客户正常断开连接\n";
						}
						else {
							std::cerr << "Read error: "
								<< ec.message() << '\n';
						}

						return;
					}
					std::istream input(&(self->readBuffer_));
					std::string rMessage;
					std::getline(input, rMessage);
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
					if ((self->writeQueue_).empty()) {
						self->do_read();
					}
					else {
						self->do_write();
					}
	
			})
	);
}


Session::Session(boost::asio::io_context& io, tcp::socket cs, ThreadPool& p, std::shared_ptr<LLMClient> llm)
	:clientSocket(std::move(cs)), 
	readBuffer_(64*1024),
	noName(true),
	strand_(boost::asio::make_strand(io)), 
	businessPool_(p),
	llmClient_(llm)
{}

void Session::start() {

	boost::asio::dispatch(
		strand_,
		[self=shared_from_this()]() {
			self->do_read();
		});

}













