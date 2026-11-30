#pragma once
#include<boost/asio.hpp>


#ifdef _WIN32

#ifdef  SERVERPROTOCOL_BUILD
#define SERVERPROTOCOL_API  __declspec(dllexport)
#else
#define SERVERPROTOCOL_API  __declspec(dllimport)
#endif

#else
#define  SERVERPROTOCOL_API
#endif



using boost::asio::ip::tcp;

class SERVERPROTOCOL_API Server {

private:
	void do_accept();
	tcp::acceptor acceptor_;

public:
	explicit Server(boost::asio::io_context& io,unsigned short port);


};






