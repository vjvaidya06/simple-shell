#include <print>
#include <unistd.h>
#include <csignal>
#include <cstdio>
#include <sys/wait.h>
#include <variant>
#include <utility>
#include "tokenizer.hpp"
#include "myshPOSIX.hpp"
#include "builtins.hpp"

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
        std::string line = "cat < ./fruits.txt | tr -d '''\n' | sort | uniq -c | sort -n > fr.txt;";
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

    }
    //Only call inside a child process
    // void handleRedirect(RedirectionState redirect, int targetFD){
    void PosixShell::handleRedirect(RedirectionState from, RedirectionState to){
        //overkill
        /*std::visit([](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, t>)

        }, redirect);*/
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
        }
    }
    void PosixShell::runCommand(){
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
                    std::println("No command");
                    return;
            }
            tokenizer.eraseCommand();
            return;
        }
        std::print("Stdin Status: ");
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

        }, tokenizer.stdout());
        
        
        // if (result.has_value()){
        if (result->size() > 0){
            auto command = *result;
            pid_t pid = fork();
            if (pid < 0){
                std::println(stderr, "Fork failed");
            }
            else if (pid == 0){
                //child
                //Now we need to handle redirection logic
                auto commandPath = which(std::filesystem::path(command[0]));
                if (commandPath.has_value()){
                    /*std::println("Executing {}", commandPath->string());
                    std::println("Arguments: ");
                    for (std::size_t i = 0; i < command.size() && command[i] != nullptr; i++){
                        std::print("{} ", command[i]);
                    }
                    std::println();*/
                    //const cast is safe here
                    std::print("Running: ");
                    for (const auto& w : command){
                        if (w != nullptr){
                            std::print("{} ", w);
                        }
                    }
                    std::println();
                    execv(commandPath->string().c_str(), const_cast<char* const*>(command.data()));
                }
                else{
                    std::println("Error: {}", commandPath.error());
                }

            }
            else{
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
            std::swap(pipefd[0], pipefd[1]);
        }
        // }
    }
    //maybe we want to do this in the constructor
    void PosixShell::makePipe(){
        if (pipe(pipefd.data())){
            std::println(stderr, "Pipe failed");
            std::exit(1);
        }
        pipeOwner[0].reset(pipefd[0]);
        pipeOwner[0].reset(pipefd[1]);
    }
    void final_posixMain(){
        PosixShell shell{};
    }
}
