#include"async_client.h"
#include<utility>
#include<stdexcept>
#include<iostream>
#include<nlohmann/json.hpp>

using json = nlohmann::json;

Client::Client(
	boost::asio::io_context& io,
	std::string n,
	std::string h,
	std::string p)
	:resolver_(io), clientSocket(io),clientName(n),host_(std::move(h)), port_(std::move(p)), response_(64 * 1024) {

}


void Client::start() {
	resolver_.async_resolve(
		host_,
		port_,
		[self = shared_from_this()](
			const boost::system::error_code& ec,
			tcp::resolver::results_type endpoints
			) {
				if (ec) {
					std::cerr << "Resolve error: "
						<< ec.message() << '\n';
					return;
				}
				self->do_connect(std::move(endpoints));

		});
}


void Client::do_connect(tcp::resolver::results_type endpoints) {
	
	boost::asio::async_connect(
		clientSocket,
		endpoints,
		[self=shared_from_this()](
			const boost::system::error_code& ec,
			const tcp::endpoint& endpoint) {
				if (ec) {
					std::cerr << "Connect error: "
						<< ec.message() << '\n';
					return;
				}
				self->state_ = ConnectionState::connected;
				self->messageStr=self->clientName;
				self->do_write();
		});

}

void Client::do_write() {
	json strJs = {
		{"request_id",std::to_string(request_id)},
		{"message",messageStr}
	};
	std::string strRequest = strJs.dump() + '\n';
	auto requestPtr = std::make_shared<std::string>(std::move(strRequest));
	boost::asio::async_write(
		clientSocket,
		boost::asio::buffer(*requestPtr),
		[self= shared_from_this(), requestPtr](
			const boost::system::error_code& ec,
			std::size_t bytes_transferred) {
				if (ec) {
					std::cerr << "write error: "
						<< ec.message() << '\n';
					return;
				}
				std::cout << "已经向服务器发送内容：" << self->messageStr << '\n';
				if (self->messageStr == "退出") {
					self->state_ = ConnectionState::closing;
					self->do_graceful_close();
					return;
				}
				
				self->request_id++;
				self->do_read();
		});

}

void Client::do_read() {
	
	boost::asio::async_read_until(
		clientSocket, 
		response_,
		'\n',
		[self = shared_from_this()](
			const boost::system::error_code& ec,
			std::size_t bytes_transferred) {
				if (ec) {
					if (ec == boost::asio::error::eof &&
						self->state_ == ConnectionState::closing) {
						std::cout << "服务端已经正常关闭发送方向！" << '\n';
						self->close_now();
						return;
					}

					std::cerr << "read error: "
						<< ec.message() << '\n';
					self->close_now();
					return;
				}
				if (self->state_ == ConnectionState::closing) {
					std::cout << "等待服务端关闭连接..." << '\n';
					self->do_read();
					return;
				}
				std::string rpStr;
				std::istream responseInput(&self->response_);
				std::string responseLine;
				std::getline(responseInput, responseLine);

				json rpJson = json::parse(responseLine);
				if (!rpJson.at("ok").get<bool>()) {
					rpStr = rpJson.at("error").get<std::string>();
				}
				else {
					rpStr = rpJson.at("reply").get<std::string>();
				}
				
				std::cout << "服务端发送消息：" << rpStr << '\n';


				if (self->state_ == ConnectionState::connected) {
					std::cout << "请输入(若要退出 请输入 退出 即可)：";
					std::cin >> self->messageStr;
					std::cout << '\n';

					self->do_write();
				}
		});
}



void Client::do_graceful_close() {
	boost::system::error_code ec;
	clientSocket.shutdown(
		tcp::socket::shutdown_send,
		ec);
	if (ec) {
		std::cerr << "shutdown error:" << ec.message() << '\n';
		close_now();
		return;
	}

	do_read();//读取服务端数据
}

void Client::close_now() {

	if (state_ == ConnectionState::closed) return;
	state_ = ConnectionState::closed;
	boost::system::error_code ec;
	if (clientSocket.is_open()) clientSocket.close(ec);

}




void Client::report_error(){}











