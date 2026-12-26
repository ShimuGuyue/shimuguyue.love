/**
 * @file application.hpp
 */
#pragma once

#include <cstdint>
#include <string>

#include <httplib.h>

/**
 * @class Application
 * @brief 管理后端进程的启动与运行。
 * @details 负责设置日志级别、配置 HTTP 服务并启动监听。
 */
class Application
{
private:
    std::string m_host;        ///< HTTP 服务监听地址。
    std::uint16_t m_port;      ///< HTTP 服务监听端口。
    httplib::Server m_server;  ///< HTTP 服务。

public:
    /**
     * @brief 构造应用。
     * @param host HTTP 服务监听地址。
     * @param port HTTP 服务监听端口。
     */
    Application(
        std::string host,
        std::uint16_t port
    );

    /**
     * @brief 启动后端进程，阻塞至服务停止。
     * @details 忽略 SIGPIPE，避免对端断开连接时进程被终止。
     * @return 服务监听结束返回 0；服务启动或运行失败返回 1。
     */
    void run();

};
