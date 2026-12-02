#pragma once
#include<boost/asio.hpp>
#include"threadpool.h"
#include"LLMClient.h"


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

class SERVERPROTOCOL_API Server
{

private:
	void do_accept();
	tcp::acceptor acceptor_;
	boost::asio::io_context& io;
	ThreadPool& businessPool_;
	std::shared_ptr<LLMClient> llm;


public:
	explicit Server(
		boost::asio::io_context& io,
		unsigned short port,
		ThreadPool& p,
		std::shared_ptr<LLMClient> l);//多个session可以使用同一个大模型


};






