
#跨平台 C++20 高并发架构实践

Boost.Asio 异步 TCP 通信 + 业务线程池 + 大模型 API 网关

本项目使用 C++20、Boost.Asio、CMake、vcpkg 构建一个支持多客户端连接的 TCP 客户端/服务端通信系统，并通过独立的业务线程池调用大模型 HTTPS API。源代码面向 Windows（Visual Studio/MSVC） 和 Linux（Ubuntu/GCC），分别在各自平台编译运行。

具体展示效果请看视频

## 1. 项目特性
 
- 跨平台：使用 CMake 统一构建；针对 Windows 和 Linux 分别生成原生可执行程序。
- 异步 TCP：基于 Boost.Asio 的 `async_accept()`、`async_resolve()`、`async_connect()`、`async_read_until()` 和 `async_write()`实现。
- 多客户端并发：每条连接对应独立的 `Session`；服务端由 4 个 I/O 工作线程 共同运行一个 `io_context`。
- I/O 与业务分离：使用独立的包含5个线程业务线程池处理同步 HTTPS 大模型请求；结果通过 `boost::asio::post()` 返回到 Session 的 Strand。
- 会话级串行化：为每个 Session 配置 `strand_`，将关联 Handler 串行执行，降低会话共享状态的并发访问风险。
- 会话生命周期管理：使用 `std::shared_ptr`、`std::enable_shared_from_this` 管理异步回调相关对象的生命周期。
- JSON 消息协议：基于 nlohmann/json，以 `\n` 作为消息分隔符(处理沾包半包问题)，支持 `request_id`、`message`、`ok`、`reply` 和 `error` 字段。
- HTTPS 大模型访问：使用 cpp-httplib、OpenSSL 发送 Bearer Token 认证的 HTTPS 请求；API Key 通过环境变量读取。
- 模块化组织：TCP Client、Server、Session、ThreadPool、LLMClient 分别管理和链接。

## 2. 整体架构

                     多个 TCP 客户端
                            │
                  JSON + '\n' / TCP :9000
                            │
                    Boost.Asio Server
                   async_accept / Session
                            │
               ──────────────
                     I/O 线程池（4个线程）      
                    共享 io_context.run()    
                  Session + strand + 收发队列  
               ─────────────┬
                            │  submit 业务任务
                 ThreadPool（5 个工作线程）
                            │
              LLMClient / cpp-httplib SSLClient
                            │ HTTPS + OpenSSL
                    大模型 Responses API
                            │
                     模型响应 / 错误
               post(strand_, 结果处理回调)
                            │
               Session 写队列 / async_write
                            │
                         TCP 客户端

为什么分离线程池？
因为上游大模型 HTTP 请求当前使用同步`httplib::SSLClient::Post()`，等待网络和模型生成期间会占用一个业务线程，不应该让这段等待占用 Asio 的 I/O 工作线程。


## 3. 技术栈

 C++20  项目主要开发语言 
 Boost.Asio / Boost.System  异步 TCP、事件循环、Strand、定时与执行器基础设施 
 nlohmann/json  JSON 请求/响应序列化和解析 
 cpp-httplib（`openssl` feature）  调用上游 HTTPS API 
 OpenSSL  TLS/HTTPS 加密支持 
 `std::thread`、`std::mutex`、`std::condition_variable`、`std::future`  业务线程池与任务调度 
 CMake 3.20   Windows/Linux 统一构建 
 vcpkg  第三方 C++ 依赖管理 
 Visual Studio 2022 / MSVC  Windows 构建与调试 
 GCC/G++、Ninja、GDB  Linux 构建与调试 

vcpkg 依赖（来自 `vcpkg.json`）： `nlohmann-json`、`boost-asio`、`boost-system`、`cpp-httplib[openssl]`。


## 4. Windows：配置、编译与运行

### 4.1 环境准备

- Windows 10/11 x64。
- Visual Studio 2022，安装使用 C++ 的桌面开发工作负载和 CMake 工具。
- 已安装 Git 和 vcpkg。
- 在 CMD中执行命令。

### 4.2 项目命令

 获取项目
 git clone https://github.com/z0222x/async-communication.git
 cd async-communication


配置 
cmake -S . -B build-win -G "Visual Studio 17 2022" -A x64 -DCMAKE_TOOLCHAIN_FILE="D:\vcpkg\scripts\buildsystems\vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows


编译
cmake --build build-win --config Debug 


运行服务端
set "DASHSCOPE_API_KEY=密钥"
set "DASHSCOPE_MODEL=qwen-plus"
.\build-win\Debug\mainServer.exe


运行客户端
.\build-win\Debug\mainClient.exe


## 5. Linux（Ubuntu）：配置、编译与运行

### 5.1 获取项目
git clone https://github.com/z0222x/async-communication.git
cd async-communication


### 5.2 项目命令


配置
cmake -S . -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_TOOLCHAIN_FILE=/home/z/vcpkg/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-linux


编译
cmake --build build-linux 


运行服务端
export DASHSCOPE_API_KEY="密钥"
export DASHSCOPE_MODEL="qwen-plus"
./build-linux/mainServer

运行客户端
./build-linux/mainClient


GDB 调试

gdb --args ./build-linux/mainServer


进入 GDB 后可执行 
break Session::handle_request 设置断点
run 启动
continue 继续执行、
info threads 查看线程以及 bt 查看当前调用栈

