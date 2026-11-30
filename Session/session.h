#pragma once
#include<memory>
#include<boost/asio.hpp>
#include<string>


using boost::asio::ip::tcp;

class Session :
	public std::enable_shared_from_this<Session>
{
private:
	tcp::socket clientSocket;
	boost::asio::streambuf buffer_;

	void do_read();
	void do_write(std::string message);

public:
	explicit Session(tcp::socket cs);
	void start();

};

















