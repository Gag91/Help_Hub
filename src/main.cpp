#include "hub.hpp"
#include "utils.hpp"

#include <iostream>
#include <string_view>

int help() {
    std::cout << R"(Help_Hub - clone, build, and register Xavi99's projects
Usage:
  hhub list
  hhub build <package|all>
  hhub clone <package|all>   (clone into the current directory)
  hhub compile <package|all>
  hhub path <package|all>

Packages:
  HelpMake 
  Help_Library  
  HelpTemp  
  Help_Bench
  Help_Path    
  Help_Serialize  
  Help_Snip

Install location:
  Windows:    C:\Help_Hub
  Linux/macOS: $HOME/Help_Hub

The clone command only clones into ./<package>. Building installs under
C:\Help_Hub (or $HOME/Help_Hub), compiles executable packages, and adds their
folders to PATH. HelpMake is bootstrapped automatically when needed.)"
              << '\n';
    return 0;
}

int license() {
    constexpr std::string_view text = R"(MIT License

Copyright (c) 2026 Xavi99

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.)";
    std::cout << text << '\n';
    return 0;
}

int version() {
    std::cout << "Help_Hub\n"
              << "Version: 1.0.0" << '\n'
              << "Author: Xavi99\n"
              << "This program is licensed under the MIT License.\n";
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2)
        return help();

    const std::string_view action = argv[1];
    if (action == "-h" || action == "--help" || action == "help")
        return help();
    if (action == "-v" || action == "--version") {
        return version();
    }
    if (action == "-l" || action == "--license") {
        return license();
    }

    Hub hhub;
    if (action == "list" || action == "--list")
        return hhub.print_all_pkgs();

    if (argc != 3) {
        print_error("Expected a package name or 'all' after the command.");
        return 1;
    }

    const std::string package = argv[2];
    if (action == "build")
        return hhub.build(package);
    if (action == "clone")
        return hhub.clone(package);
    if (action == "compile")
        return hhub.compile(package);
    if (action == "path")
        return hhub.register_path(package);

    print_error("Unknown command '" + std::string(action) + "'.");
    return 1;
}
