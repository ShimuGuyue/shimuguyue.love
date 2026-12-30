cmake_minimum_required(VERSION 3.20)

project(server)

# 配置阶段将项目根目录的 conf/ 复制到构建目录，使可执行文件同级也带有 conf/
file(COPY "${CMAKE_SOURCE_DIR}/../conf" DESTINATION "${CMAKE_BINARY_DIR}" USE_SOURCE_PERMISSIONS)

# C++23 版本标准，强制使用版本标准，禁用编译器独有拓展
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# vcpkg 依赖
find_package(httplib           CONFIG REQUIRED)
find_package(unofficial-sodium CONFIG REQUIRED)
find_package(libpqxx           CONFIG REQUIRED)
find_package(redis++           CONFIG REQUIRED)
find_package(nlohmann_json     CONFIG REQUIRED)
find_package(yaml-cpp          CONFIG REQUIRED)
find_package(spdlog            CONFIG REQUIRED)

# 源文件
add_executable(${PROJECT_NAME}
    src/application.cpp
    src/config/config.cpp
    src/config/env.cpp
    src/http/routes.cpp
    src/main.cpp
)

# 头文件
target_include_directories(${PROJECT_NAME} PRIVATE
    src
)

# 链接文件
target_link_libraries(${PROJECT_NAME} PRIVATE
    httplib::httplib
    libpqxx::pqxx
    unofficial-sodium::sodium
    nlohmann_json::nlohmann_json
    redis++::redis++_static
    yaml-cpp::yaml-cpp
    spdlog::spdlog
)
