#include <cstdlib>
#include <print>
#include <iostream>
#include <string_view>
#include <ranges>
#include <csignal>
#include <atomic>
#include "builtins.hpp"
#include "tokenizer.hpp"
#include "myshCommon.hpp"
#if __has_include(<unistd.h>)
#include "myshPOSIX.hpp"
#else
#include "myshWindows.hpp"
#endif

namespace mysh{
    void printPrefix(bool interactive, const TokenizerStates& state){
        if (!interactive){
            return;
        }
        if (state == TokenizerStates::Quote){
            std::cout << "then> " << std::flush;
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
        std::cout << "$ " << std::flush;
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

    //For now I won't support redirection on builtins
    void handleBuiltin(const std::vector<const char*>& command){
        if (command.size() == 0 || command[0] == nullptr){
            return;
        }
        if (command.size() == 0){
            return;
        }
        std::string_view firstToken(command[0]);
        if (firstToken == "which"){
            if (command.size() <= 2){
                std::println();
                return;
            }
            auto result = mysh::which(command[1]);
            if (!result.has_value()){
                std::println("{}", result.error());
                return;
            }
            std::println("{}", result->string());
        }
        else if (firstToken == "exit"){
            mysh::exit(0);
        }
        else if (firstToken == "pwd"){
            auto result = mysh::pwd();
            if (!result.has_value()){
                std::println("{}", result.error().message());
                return;
            }
            std::println("{}", mysh::pwd()->string());
        }
        else if (firstToken == "cd"){
            if (command.size() == 2){
                auto result = mysh::cd(std::nullopt);
                if (result.has_value()){
                    std::println("{}", result->message());
                }
                return;
            }
            auto result = mysh::cd(std::filesystem::path(command[1]));
            if (result.has_value()){
                std::println("{}", result->message());
            }
        }
    }

    //main will read this flag
    extern "C" void sigint_handler(int sig){
        std::signal(SIGINT, sigint_handler);
        g_sigint_received.store(true, std::memory_order_relaxed);
    }

    void handleCtrlC(){
        std::signal(SIGINT, sigint_handler);
    }
}
