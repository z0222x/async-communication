#include<iostream>
#include"async_client.h"
#include<stdexcept>
#include<memory>


#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif


int main() {


    #ifdef _WIN32
	  SetConsoleOutputCP(CP_UTF8);
	  SetConsoleCP(CP_UTF8);
    #endif



	try {
		boost::asio::io_context io;

		std::cout << "请输入客户名字：";
		std::string name;
		std::cin >> name;
		std::cout << '\n';
		auto client = std::make_shared<Client>(
			io,
			name,
			"127.0.0.1",
			"9000"
			);

		client->start();

		std::cout << "Async Client started...\n";

		io.run();


	}
	catch (const std::exception& e) {
		std::cerr << "Client error: "
			<< e.what() << '\n';

		return 1;

	}


	return 0;
}















