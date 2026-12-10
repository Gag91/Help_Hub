#pragma once

#include <iostream>
#include <string>

inline void print_error(const std::string &message) {
    std::cerr << "\033[1;31mError:\033[0m " << message << std::endl;
}

inline void print_success(const std::string &message) {
    std::cerr << "\033[1;32mSuccess:\033[0m " << message << std::endl;
}