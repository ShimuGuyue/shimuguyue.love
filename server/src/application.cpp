/**
 * @file application.cpp
 */
#include "application.hpp"

#include <chrono>
#include <csignal>
#include <string>

#include <spdlog/spdlog.h>

#include "config/config.h"
#include "http/routes.hpp"

void Application::run()
{
    spdlog::set_level(spdlog::level::info);

    // SIGPIPE 默认行为会终止进程，忽略后由写操作自行处理连接断开
    std::signal(SIGPIPE, SIG_IGN);

    m_server.set_keep_alive_timeout(std::chrono::seconds{ 30 });
    m_server.set_read_timeout      (std::chrono::seconds{ 30 });
    m_server.set_write_timeout     (std::chrono::seconds{ 30 });

    http::setup_routes(m_server);

    // config::init() 已校验 SERVER_PORT 为有效整数，这里可直接转换
    const auto& host = config::get("SERVER_HOST");
    const int port = std::stoi(config::get("SERVER_PORT"));

    spdlog::info("正在启动后端服务，监听 {}:{}。", host, port);
    m_server.listen(host, port);
}
