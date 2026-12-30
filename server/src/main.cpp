/**
 * @file main.cpp
 */
#include "application.hpp"
#include "config/config.h"

auto main() -> int
{
    Application application{
        "0.0.0.0",
        8080
    };
    config::init();

    application.run();
}
