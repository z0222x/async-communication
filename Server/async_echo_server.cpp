#include"async_echo_server.h"
#include"session.h"
#include<memory>
#include<utility>
#include<stdexcept>
#include<iostream>


Server::Server(boost::asio::io_context& io, unsigned short port)
	:acceptor_(io,tcp::endpoint(tcp::v4(),port)){
	do_accept();
}

void Server::do_accept() {
	auto clientSocketPtr = std::make_shared<tcp::socket>(acceptor_.get_executor());
	acceptor_.async_accept(
		*clientSocketPtr,
		[this,clientSocketPtr](
			const boost::system::error_code& ec
			) {
				if (ec == boost::asio::error::operation_aborted) {
					std::cerr << "accept已经关闭： "
						<< ec.message() << '\n';
					return;
				}
				if (ec) {
					std::cerr << "accept error: "
						<< ec.message() << '\n';
					return;
			    }
				auto clientSession = std::make_shared<Session>(std::move(*clientSocketPtr));
				clientSession->start();

				if (acceptor_.is_open()) {
					do_accept();
				}
		});
    
}












