#include <cstdlib>
#include <filesystem>
#include <ostream>
#include <print>
#include <string_view>
#include <unistd.h>
#include <csignal>
#include <cstdio>
#include <sys/wait.h>
#include <variant>
#include <utility>
#include <fcntl.h>
#include <iostream>
#include "tokenizer.hpp"
#include "myshPOSIX.hpp"
#include "builtins.hpp"
#include "PosixFD.hpp"
#include "myshCommon.hpp"

namespace mysh{
    void posixMain(){
        //Ignore sigint
        // std::signal(SIGINT, SIG_IGN);
        //Multiple "s or ;s in one token breaks it
        // std::string line = "ls -alh  > \"test space.txt\" # this is a comment\n ls; \"hmm\" ";
        PosixShell shell{};
        // std::string line = "ls    -alh  > \"test space.txt\" # this is a comment\nls ; \"hmm\" | ls; ls\n";
        // std::string line = "cat ../*.txt | wc -l\n";
        // std::string line = "cat ../*.txt | wc -l > file.txt\n";
        // std::string line = "cat README.md | wc -l\n";
        // std::string line = "cat README.md > file.txt\n";
        // std::string line = "ls;\n";
        // std::string line = "cat README.md\n";
        // std::string line = "cat ../*.txt;";
        // std::string line = "cat >;";
        std::string line = "cat < ./fruits.txt | tr -d \" \n\" | sort | uniq -c | sort -n > fr.txt;";
        // std::string line = "cat < ./fruits.txt | tr -d \" \n\";";
        // std::string line = "cat fruits.txt | wc -l\n";
        // std::string line = "cat < fruits.txt;";
        /*
        ls -alh test space.txt ls;
        hmm |
        ls ;
        ls
         */
        shell.tokenizer.tokenize(line);
        shell.runCommand();
        shell.runCommand();
        shell.runCommand();
        shell.runCommand();
        shell.runCommand();

    }
    PosixShell::PosixShell(){
        makePipe();
    }
    //Only call inside a child process
    // void handleRedirect(RedirectionState redirect, int targetFD){
    void PosixShell::handleRedirect(RedirectionState stdinRedirect, RedirectionState stdoutRedirect){
        //overkill
        /*std::visit([](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, t>)

        }, redirect);
        if (std::holds_alternative<PipeRedirect>(from)){
            std::println("from Pipe");
        }
        else if (std::holds_alternative<FileRedirect>(from)){
            std::println("File redirect from: {}", std::get<FileRedirect>(from).file.string());
        }
        
        if (std::holds_alternative<PipeRedirect>(to)){
            std::println("to Pipe");
        }
        else if (std::holds_alternative<FileRedirect>(to)){
            std::println("File redirect to: {}", std::get<FileRedirect>(to).file.string());
        }*/
        if (std::holds_alternative<PipeRedirect>(stdinRedirect)){
            // if (dup2(pipefd[0], STDIN_FILENO) == -1){
            if (dup2(lastPipe->fd(), STDIN_FILENO) == -1){
                // std::println(stderr, "dup2");
                std::perror("dup2");
            }
        }
        else if (std::holds_alternative<FileRedirect>(stdinRedirect)){
            auto filepath = std::get<FileRedirect>(stdinRedirect).file;
            auto newIn = unistdHelper::PosixFD::open(filepath, O_RDONLY);
            if (newIn.has_value()){
                if (dup2(newIn->fd(), STDIN_FILENO) == -1){
                    // std::println(stderr, "dup2");
                    std::perror("dup2");
                }
            }else{
                std::println("Open error: {}", newIn.error().message());
            }
        }
        close(pipeOwner[0].release());
        if (std::holds_alternative<PipeRedirect>(stdoutRedirect)){
            if (dup2(pipefd[1], STDOUT_FILENO) == -1){
                // std::println(stderr, "dup2");
                std::perror("dup2");
            }
        }
        else if (std::holds_alternative<FileRedirect>(stdoutRedirect)){
            auto filepath = std::get<FileRedirect>(stdoutRedirect).file;
            // int fo = open(out, O_WRONLY | O_CREAT, 0640);
            auto newOut = unistdHelper::PosixFD::open(filepath, O_WRONLY | O_CREAT, 0640);
            if (newOut.has_value()){
                if (dup2(newOut->fd(), STDOUT_FILENO) == -1){
                    // std::println(stderr, "dup2");
                    std::perror("dup2");
                }
            }else{
                std::println("Open error: {}", newOut.error().message());
            }
        }
        close(pipeOwner[1].release());
    }
    bool PosixShell::runCommand(){
        // std::optional<std::vector<const char*>> result = tokenizer.getCommand();
        std::expected<std::vector<const char*>, CommandResult> result = tokenizer.getCommand();
        // TODO: We use expected now, fix this
        // std::expected<std::vector<const char*>, CommandResult> result = tokenizer.getCommand();
        /*if (result.has_value()){
            for (std::size_t i = 0; i < result->size(); i++){
                //remember: while *(result+i) would work in C,
                //the subscript operator is almost surely overloaded here
                if ((*result)[i] != nullptr){
                    std::print("{} ", (*result)[i]);
                }else{
                    std::print("nullptr ");
                }
                // std::printf("%s", i);
            }
            tokenizer.eraseCommand();
            std::println();
        }*/
        /*else{
            auto error = result.error();
            if (error == CommandResult::Malformed){
                std::println("Error: malformed command");
                tokenizer.eraseCommand();
            }
        }*/
        if (!result.has_value()){
            switch (result.error()){
                case CommandResult::Malformed:
                    std::println("Malformed command");
                    break;
                case CommandResult::Incomplete:
                    std::println("Incomplete command");
                    break;
                case CommandResult::Empty:
                    // std::println("No command");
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
        
        
        // if (result.has_value()){
        if (result->size() > 0){
            auto command = *result;
            if (isBuiltin(command[0])){
                handleBuiltin(command);
                tokenizer.eraseCommand();
                return true;
            }
            //TODO: ifbuiltin, handlebuiltin and return true
            //check command[0]
            //TODO: still need a handler for a solitary end character
            /*std::print("Running: ");
            for (const auto& w : command){
                if (w != nullptr){
                    std::print("{} ", w);
                }
            }
            std::println();*/
            // pid_t pid = fork();
            switch (fork()) {
                case -1:
                    // std::println(stderr, "Fork failed");
                    std::perror("Fork:");
                    break;
                case 0: {
                    //child
                    //Unused file descriptors need to be closed. I can't rely on my destructor.
                    //restore sigint
                    signal(SIGINT, SIG_DFL);
                    handleRedirect(tokenizer.stdin(), tokenizer.stdout());
                    // auto commandPath = which(std::filesystem::path(command[0]));
                    // This should never be called on a built-in
                    auto commandPath = which(command[0]);
                    if (commandPath.has_value()){
                        //const cast is safe here
                        execv(commandPath->string().c_str(), const_cast<char* const*>(command.data()));
                        std::perror("execv");
                        _exit(1);
                    }
                    else{
                        std::println("{}", commandPath.error());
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
            // std::swap(pipefd[0], pipefd[1]);
            /*int oldPipe = dup(pipefd[1]);
            if (oldPipe == -1){
                std::perror("dup");
            }else{
                lastPipe = unistdHelper::PosixFD(oldPipe);
                makePipe();
            }*/
            lastPipe = std::move(pipeOwner[0]);
            makePipe();
        }else{
            lastPipe = std::nullopt;
        }
        // }
        return true;
    }
    //maybe we want to do this in the constructor
    void PosixShell::makePipe(){
        if (pipe(pipefd.data())){
            // std::println(stderr, "Pipe failed");
            std::perror("pipe");
            mysh::exit(1);
        }
        //Read end is 0, write end is 1
        pipeOwner[0].reset(pipefd[0]);
        pipeOwner[1].reset(pipefd[1]);
        // std::println("ctor");
    }
    
    void PosixShell::reset(){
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
        
    }


}
