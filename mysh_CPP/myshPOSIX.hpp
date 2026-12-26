#ifndef _MYSH_POSIXMAIN_HPP
#define _MYSH_POSIXMAIN_HPP

#include <unistd.h>
#include <array>
#include <optional>
#include "tokenizer.hpp"
#include "PosixFD.hpp"

namespace mysh{
    void posixMain();
    class PosixShell{
        private:
            //Find an RAII way of managing this
            //use pipefd.data() to get the raw C style array when calling pipe
            std::array<int, 2> pipefd{};
            //We need a default constructor.
            std::array<unistdHelper::PosixFD, 2> pipeOwner{};
            std::optional<unistdHelper::PosixFD> lastPipe = std::nullopt;

            // void handleRedirect(RedirectionState redirect, int targetFD);
            void handleRedirect(RedirectionState from, RedirectionState to);
            void makePipe();

        public:
            //Set this back to private later
            Tokenizer tokenizer{};
            // PosixShell() = default;
            PosixShell();
            //Don't forget the Rule of 5
            // ~PosixShell();
            //Read the input, call the tokenizer
            //Call command when encountering and end character
            void main();
            //Call getCommand and erase if Some()
            bool runCommand();
            void reset();
    };
    bool isInteractive();
    void setStdinFile(std::filesystem::path file);
    std::filesystem::path getHome();
}

#endif
