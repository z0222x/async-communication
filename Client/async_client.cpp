#include"async_client.h"
#include<utility>
#include<stdexcept>
#include<iostream>




Client::Client(
	boost::asio::io_context& io,
	std::string h,
	std::string p,
	std::string m)
	:resolver_(io), clientSocket(io), host_(std::move(h)), port_(std::move(p)), messageStr(std::move(m)), response_(64 * 1024) {

	if (messageStr.empty() || messageStr.back() != '\n') messageStr.push_back('\n');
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
				self->do_write();
		});

}

void Client::do_write() {

	boost::asio::async_write(
		clientSocket,
		boost::asio::buffer(messageStr),
		[self= shared_from_this()](
			const boost::system::error_code& ec,
			std::size_t bytes_transferred) {
				if (ec) {
					std::cerr << "write error: "
						<< ec.message() << '\n';
					return;
				}
				std::cout << "已经向服务器发送内容：" << self->messageStr << '\n';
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
					std::cerr << "read error: "
						<< ec.message() << '\n';
					return;
				}
				std::istream input(&(self->response_));
				std::string reMessage;
				std::getline(input, reMessage);
				std::cout << "服务端发送消息：" << reMessage << '\n';
		});
}

void Client::report_error(){}











