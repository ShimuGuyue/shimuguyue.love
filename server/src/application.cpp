/**
 * @file application.cpp
 */
#include "application.hpp"

#include <chrono>
#include <csignal>
#include <cstdint>
#include <utility>

#include <spdlog/spdlog.h>

#include "http/routes.hpp"

Application::Application(
    std::string host,
    std::uint16_t port
)
    : m_host(std::move(host))
    , m_port(port)
    , m_server()
{ }

void Application::run()
{
    spdlog::set_level(spdlog::level::info);

    // SIGPIPE 默认行为会终止进程，忽略后由写操作自行处理连接断开
    std::signal(SIGPIPE, SIG_IGN);

    m_server.set_keep_alive_timeout(std::chrono::seconds{ 30 });
    m_server.set_read_timeout      (std::chrono::seconds{ 30 });
    m_server.set_write_timeout     (std::chrono::seconds{ 30 });

    http::setup_routes(m_server);

    spdlog::info("正在启动后端服务，监听 {}:{}。", m_host, m_port);
    m_server.listen(m_host, static_cast<int>(m_port));
}
