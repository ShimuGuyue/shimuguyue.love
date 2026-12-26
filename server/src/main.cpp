/**
 * @file main.cpp
 */
#include "application.hpp"

auto main() -> int
{
    Application application{
        "0.0.0.0",
        8080
    };
    application.run();
}
