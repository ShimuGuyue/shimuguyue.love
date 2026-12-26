/**
 * @file http/routes.hpp
 */
#pragma once

#include <httplib.h>

namespace http {

/**
 * @brief 注册所有 API 路由到 HTTP 服务器。
 * @param svr HTTP 服务器实例。
 */
void setup_routes(httplib::Server& svr);

}
