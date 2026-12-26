#include <cstdlib>
#include <print>
#include <iostream>
#include <string_view>
#include <ranges>
#include "builtins.hpp"
#include "myshCommon.hpp"
#if __has_include(<unistd.h>)
#include "myshPOSIX.hpp"
#else
#include "myshWindows.hpp"
#endif

namespace mysh{
    void printPrefix(bool interactive){
        if (!interactive){
            return;
        }
        auto getwd = mysh::pwd();
        if (getwd.has_value()){
            std::string home = mysh::getHome().string();
            std::string wd = getwd->string();
            std::string_view sv(wd);
            if (sv.starts_with(home)){
                sv.remove_prefix(home.size());
                std::print("~");
            }
            std::print("{}", sv);
        }
        else{
            std::print("[PWD Fail]");
        }
        std::print("$ ");
        std::cout << std::flush;
    }
    std::vector<std::filesystem::path> getPath(){
#if __has_include(<unistd.h>)
        constexpr char delimeter = ':';
#else
        constexpr char delimeter = ';';
#endif

        const char* raw_path = std::getenv("PATH");

        if (raw_path == nullptr){
            std::println(stderr, "$PATH environment variable unset.");
            mysh::exit(1);
        }

        std::vector<std::filesystem::path> dirs{};

        std::string_view path_sv(raw_path);
        for (const auto part : std::views::split(path_sv, delimeter)){
            std::string_view entry(part.begin(), part.end());
            if (!entry.empty()){
                dirs.emplace_back(std::filesystem::path(entry));
            }
        }

        return dirs;
    }
    
    bool isBuiltin(std::string_view command){
        return (command == "exit" || command == "pwd" || command == "cd" || command == "which");
    }
}
