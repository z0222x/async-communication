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

		auto client = std::make_shared<Client>(
			io,
			"127.0.0.1",
			"9000",
			"Hello Async Boost.Asio"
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















