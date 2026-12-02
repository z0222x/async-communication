#include<iostream>
#include"async_echo_server.h"
#include<boost/asio.hpp>
#include<stdexcept>
#include<thread>
#include<vector>
#include"LLMClient.h"
#include"threadpool.h"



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

        const char* modelEnv = std::getenv("DASHSCOPE_MODEL");
        std::string modelName = (modelEnv != nullptr && *modelEnv != '\0') ? modelEnv : "qwen3.7-plus";
        ThreadPool businessPool_(5);
        std::shared_ptr<LLMClient> llmClient_ = std::make_shared<LLMClient>(modelName);
        Server server(io, 9000, businessPool_, llmClient_);

        std::cout << "Async Server listening on 9000...\n";
        std::vector<std::thread> workers;

        for (int i = 0; i < 4; i++) {
            workers.emplace_back([&io]() {
                io.run();
                });
        }


        for (auto& t : workers) {
            t.join();
        }

    }
    catch (const std::exception& e) {

        std::cerr << "Server error: "
            << e.what() << '\n';

    }

    return 0;
}














