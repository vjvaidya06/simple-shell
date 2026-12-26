#include <cstdlib>
#include <filesystem>
#include <print>
#include <string_view>
#include <unistd.h>
#include <csignal>
#include <cstdio>
#include <sys/wait.h>
#include <variant>
#include <utility>
#include <fcntl.h>
#include "tokenizer.hpp"
#include "myshPOSIX.hpp"
#include "builtins.hpp"
#include "PosixFD.hpp"
#include "myshCommon.hpp"

namespace mysh{
    Shell::Shell(){
        makePipe();
    }
    //Only call inside a child process
    void Shell::handleRedirect(RedirectionState stdinRedirect, RedirectionState stdoutRedirect){
        //TODO: Change to std::visit
        if (std::holds_alternative<PipeRedirect>(stdinRedirect)){
            if (dup2(lastPipe->fd(), STDIN_FILENO) == -1){
                std::perror("dup2");
            }
        }
        else if (std::holds_alternative<FileRedirect>(stdinRedirect)){
            auto filepath = std::get<FileRedirect>(stdinRedirect).file;
            auto newIn = unistdHelper::PosixFD::open(filepath, O_RDONLY);
            if (newIn.has_value()){
                if (dup2(newIn->fd(), STDIN_FILENO) == -1){
                    std::perror("dup2");
                }
            }else{
                std::println("Open error: {}", newIn.error().message());
            }
        }
        close(pipeOwner[0].release());
        if (std::holds_alternative<PipeRedirect>(stdoutRedirect)){
            if (dup2(pipefd[1], STDOUT_FILENO) == -1){
                std::perror("dup2");
            }
        }
        else if (std::holds_alternative<FileRedirect>(stdoutRedirect)){
            auto filepath = std::get<FileRedirect>(stdoutRedirect).file;
            auto newOut = unistdHelper::PosixFD::open(filepath, O_WRONLY | O_CREAT, 0640);
            if (newOut.has_value()){
                if (dup2(newOut->fd(), STDOUT_FILENO) == -1){
                    std::perror("dup2");
                }
            }else{
                std::println("Open error: {}", newOut.error().message());
            }
        }
        close(pipeOwner[1].release());
    }
    bool Shell::runCommand(){
        std::expected<std::vector<const char*>, CommandResult> result = tokenizer.getCommand();
        if (!result.has_value()){
            switch (result.error()){
                case CommandResult::Malformed:
                    std::println("Malformed command");
                    break;
                case CommandResult::Incomplete:
                    return false;
                case CommandResult::Empty:
                    return false;
            }
            tokenizer.eraseCommand();
            return false;
        }
        /*std::print("Stdin Status: ");
        std::visit(visitHelper {
            [](std::same_as<NoRedirect> auto) {std::println("No redirect");},
            [](std::same_as<FileRedirect> auto val) {std::println("Redirect to {}", val.file.string());},
            [](std::same_as<PipeRedirect> auto) {std::println("Redirect to Pipe");},

        }, tokenizer.stdin());
        
        std::print("Stdout Status: ");
        std::visit(visitHelper {
            [](std::same_as<NoRedirect> auto) {std::println("No redirect");},
            [](std::same_as<FileRedirect> auto val) {std::println("Redirect to {}", val.file.string());},
            [](std::same_as<PipeRedirect> auto) {std::println("Redirect to Pipe");},

        }, tokenizer.stdout());*/
        
        
        if (result->size() > 0){
            auto command = *result;
            if (isBuiltin(command[0])){
                handleBuiltin(command);
                tokenizer.eraseCommand();
                return true;
            }
            switch (fork()) {
                case -1:
                    std::perror("Fork:");
                    break;
                case 0: {
                    //child
                    //Unused file descriptors need to be closed. I can't rely on my destructors.
                    //restore sigint
                    signal(SIGINT, SIG_DFL);
                    handleRedirect(tokenizer.stdin(), tokenizer.stdout());
                    // This should never be called on a built-in
                    // The built in case never forks a child
                    auto commandPath = which(command[0]);
                    if (commandPath.has_value()){
                        //const cast is safe here
                        execv(commandPath->string().c_str(), const_cast<char* const*>(command.data()));
                        std::perror("execv");
                        _exit(1);
                    }
                    else{
                        std::println("{}", commandPath.error());
                        _exit(0);
                    }
                    break;
                }
                default:
                    //parent
                    int status{};
                    wait(&status);
                    if (status != 0){
                        std::println("Process exited with nonzero status {}", status);
                    }
            }
        }
        tokenizer.eraseCommand();
        if (std::holds_alternative<PipeRedirect>(tokenizer.stdout())){
            lastPipe = std::move(pipeOwner[0]);
            makePipe();
        }else{
            lastPipe = std::nullopt;
        }
        return true;
    }
    //maybe we want to do this in the constructor
    void Shell::makePipe(){
        if (pipe(pipefd.data())){
            std::perror("pipe");
            mysh::exit(1);
        }
        //Read end is 0, write end is 1
        pipeOwner[0].reset(pipefd[0]);
        pipeOwner[1].reset(pipefd[1]);
    }
    
    void Shell::reset(){
        tokenizer.reset();
        lastPipe = std::nullopt;
    }

    std::filesystem::path getHome(){
        char *home = std::getenv("HOME");
        if (home == nullptr){
            std::println(stderr, "$HOME environment variable unset");
            mysh::exit(1);
        }
        return std::filesystem::path(home);
    }
    bool isInteractive(){
        return isatty(STDIN_FILENO) != 0;
    }

    void setStdinFile(std::filesystem::path file){
        if (!std::filesystem::exists(file)){
            std::println(stderr, "File {} doesn't exist", file.string());
            mysh::exit(1);
        }
        std::expected<unistdHelper::PosixFD, std::error_code> stdinFile = unistdHelper::PosixFD::open(file, O_RDONLY);
        if (!stdinFile.has_value()){
            std::println(stderr, "Erroring opening file: {}", stdinFile.error().message());
            mysh::exit(1);
        }
        if (dup2(stdinFile->fd(), STDIN_FILENO) == -1){
            std::perror("Dup2: ");
            mysh::exit(1);
        }
    }


}
