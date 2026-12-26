#include <print>
#include <iostream>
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
        char delimeter = ':';
#else
        char delimeter = ';';
#endif
    }
}
