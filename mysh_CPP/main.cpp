#include <cstdlib>
#include <print>
#include <filesystem>
#include <iostream>
#include <string>
#include "myshCommon.hpp"
#include "builtins.hpp"
#if __has_include(<unistd.h>)
#include "myshPOSIX.hpp"
#else
#include "myshWindows.hpp"
#endif
int main (int argc, char **argv) {
    try{
        bool interactive = mysh::isInteractive();
        std::filesystem::path home = mysh::getHome();
        if (argc > 1){
            interactive = true;
            std::filesystem::path stdinFile(argv[1]);
            if (!std::filesystem::exists(stdinFile)){
                std::println("File {} doesn't exist", argv[1]);
                mysh::exit(1);
            }
        }
        mysh::handleCtrlC();
        mysh::Shell shell{};
        mysh::printPrefix(interactive, shell.tokenizer.getState());
        std::string input{};
        while (std::getline(std::cin, input)){
            input += '\n';
            if (mysh::g_sigint_received.exchange(false, std::memory_order_relaxed)){
                shell.reset();
            }
            shell.tokenizer.tokenize(input);

            while (shell.runCommand()){}

            mysh::printPrefix(interactive, shell.tokenizer.getState());
        }
    } catch (const mysh::ExitException& e){
        return e.code;
    }
    return 0;
}
