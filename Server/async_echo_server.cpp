#include"async_echo_server.h"
#include"session.h"
#include<memory>
#include<utility>
#include<stdexcept>
#include<iostream>


Server::Server(boost::asio::io_context& i, unsigned short port,ThreadPool& p, std::shared_ptr<LLMClient> l)
	:acceptor_(i,tcp::endpoint(tcp::v4(),port)),io(i), businessPool_(p),llm(l) {
	do_accept();
}

void Server::do_accept() {
	auto clientSocketPtr = std::make_shared<tcp::socket>(acceptor_.get_executor());
	acceptor_.async_accept(
		*clientSocketPtr,
		[this, clientSocketPtr](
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
				auto clientSession = std::make_shared<Session>(
					this->io,std::move(*clientSocketPtr),this->businessPool_,this->llm);
				clientSession->start();

				if (this->acceptor_.is_open()) {
					this->do_accept();
				}
		});
    
}












