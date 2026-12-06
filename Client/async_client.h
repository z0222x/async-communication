#pragma once
#include<boost/asio.hpp>
#include<string>
#include<memory>
#include <cstdint>
#include"common.h"


#ifdef _WIN32

#ifdef  CLIENTPROTOCOL_BUILD
#define CLIENTPROTOCOL_API  __declspec(dllexport)
#else
#define CLIENTPROTOCOL_API  __declspec(dllimport)
#endif

#else
#define CLIENTPROTOCOL_API
#endif




using boost::asio::ip::tcp;

class CLIENTPROTOCOL_API Client :
	public std::enable_shared_from_this<Client>
{
private:
	tcp::resolver resolver_;
	tcp::socket clientSocket;
	std::string clientName;
	std::string host_;
	std::string port_;
	std::string messageStr;
	boost::asio::streambuf response_;
	std::uint64_t request_id{ 1 };
	ConnectionState state_{
		ConnectionState::connected
	};
	void do_connect(tcp::resolver::results_type endpoints);
	void do_write();
	void do_read();
	void report_error();
	void do_graceful_close();
	void close_now();

public:
	explicit Client(
		boost::asio::io_context& io,
		std::string n,
		std::string h,
		std::string p);
	void start();

};










