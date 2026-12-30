/**
 * @file application.hpp
 */
#pragma once

#include <httplib.h>

/**
 * @class Application
 * @brief 管理后端进程的启动与运行。
 * @details 负责设置日志级别、配置 HTTP 服务、注册路由并启动监听。
 */
class Application
{
private:
    httplib::Server m_server;  ///< HTTP 服务。

public:
    /**
     * @brief 启动后端进程，阻塞至服务停止。
     * @details 忽略 SIGPIPE，避免对端断开连接时进程被终止；监听地址与端口从配置中读取。
     */
    void run();

};
