# CMakeList.txt: AsyncCommunction 的 CMake 项目，在此处包括源代码并定义
# 项目特定的逻辑。
#
cmake_minimum_required (VERSION 3.20)

project ("AsyncCommunction")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
   add_compile_options(/utf-8)
endif()

find_package(Boost REQUIRED COMPONENTS system)#COMPONENTS system 要求找到Boost.System
find_package(Threads REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(httplib CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)

add_library(ThreadPool STATIC
    ThreadPool/threadpool.cpp)
target_include_directories(ThreadPool PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/ThreadPool)
set_target_properties(ThreadPool PROPERTIES
                      POSITION_INDEPENDENT_CODE ON)

add_library(RetryPolicy STATIC 
     RetryPolicy/RetryPolicy.cpp)
target_include_directories(RetryPolicy PUBLIC
     ${CMAKE_CURRENT_SOURCE_DIR}/RetryPolicy)
set_target_properties(RetryPolicy PROPERTIES
                      POSITION_INDEPENDENT_CODE ON)

add_library(LLMProtocol STATIC
    LLMClient/LLMClient.cpp)
target_include_directories(LLMProtocol PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/LLMClient)
set_target_properties(LLMProtocol PROPERTIES
                      POSITION_INDEPENDENT_CODE ON)

add_library(SessionProtocol STATIC
            Session/session.cpp)
target_include_directories(SessionProtocol PUBLIC
                           ${CMAKE_CURRENT_SOURCE_DIR}/Session)
set_target_properties(SessionProtocol PROPERTIES
                      POSITION_INDEPENDENT_CODE ON)

add_library(Common INTERFACE)
target_include_directories(Common INTERFACE
                           ${CMAKE_CURRENT_SOURCE_DIR}/Common)


add_library(ServerProtocol SHARED
            Server/async_echo_server.cpp)
target_compile_definitions(ServerProtocol PRIVATE
                           SERVERPROTOCOL_BUILD)
target_include_directories(ServerProtocol PUBLIC
                           ${CMAKE_CURRENT_SOURCE_DIR}/Server)

add_library(ClientProtocol SHARED
            Client/async_client.cpp)
target_compile_definitions(ClientProtocol PRIVATE
                           CLIENTPROTOCOL_BUILD)
target_include_directories(ClientProtocol PUBLIC
                           ${CMAKE_CURRENT_SOURCE_DIR}/Client)

# 将源代码添加到此项目的可执行文件。
add_executable (mainServer src/servermain.cpp)
add_executable (mainClient src/clientmain.cpp)


target_link_libraries(ThreadPool PUBLIC
    Threads::Threads)


target_compile_definitions(LLMProtocol
                           PRIVATE CPPHTTPLIB_OPENSSL_SUPPORT) #启用cpp-httplib的OpenSSL功能

target_link_libraries(LLMProtocol 
    PUBLIC
    Common
    PRIVATE
    nlohmann_json::nlohmann_json
    httplib::httplib
    OpenSSL::SSL
    OpenSSL::Crypto)

target_link_libraries(RetryPolicy PUBLIC
     Common)

target_link_libraries(SessionProtocol PUBLIC
                      Boost::system
                      ThreadPool
                      LLMProtocol
                      Common
                      RetryPolicy)

target_link_libraries(ServerProtocol 
                      PUBLIC
                      Boost::system
                      ThreadPool
                      LLMProtocol
                      PRIVATE
                      SessionProtocol)

target_link_libraries(ClientProtocol 
                      PUBLIC
                      Boost::system
                      Common)


target_link_libraries(mainServer PRIVATE
                      ServerProtocol)
target_link_libraries(mainClient PRIVATE
                      ClientProtocol)



