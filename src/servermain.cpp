#include<iostream>
#include"async_echo_server.h"
#include<boost/asio.hpp>
#include<stdexcept>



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

        Server server(io, 9000);

        std::cout << "Async Server listening on 9000...\n";

        io.run();

    }
    catch (const std::exception& e) {

        std::cerr << "Server error: "
            << e.what() << '\n';

    }

    return 0;
}














