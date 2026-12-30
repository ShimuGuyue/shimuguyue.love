/**
 * @file main.cpp
 */
#include "application.hpp"
#include "config/config.h"

auto main() -> int
{
    config::init();

    Application application{};
    application.run();
}
