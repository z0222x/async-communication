#include<iostream>
#include"session.h"
#include<memory>
#include<utility>


void Session::do_read() {
	boost::asio::async_read_until(
		clientSocket,
		buffer_,
		'\n',
		[self=shared_from_this()](
			const boost::system::error_code& ec,
			std::size_t bytes_transferred
			) {
				if (ec) {
					std::cerr << "Read error: "
						<< ec.message() << '\n';
					return;
			    }
			std::istream input(&(self->buffer_));
			std::string rMessage;
			std::getline(input, rMessage);
			std::cout << "服务端读取到消息：" << rMessage << '\n';
			rMessage += '\n';
			self->do_write(std::move(rMessage));
		});
}
void Session::do_write(std::string message) {
	auto messagePtr = std::make_shared<std::string>(std::move(message));
	boost::asio::async_write(
		clientSocket,
		boost::asio::buffer(*messagePtr),
		[self = shared_from_this(),messagePtr](
			const boost::system::error_code& ec,
			std::size_t bytes_transferred
			) {
				if (ec) {
					std::cerr << "write error: "
						<< ec.message() << '\n';
					return;
				}
			    self->do_read();
		});
}


Session::Session(tcp::socket cs)
	:clientSocket(std::move(cs)),buffer_(64*1024){}

void Session::start() {
	do_read();
}













