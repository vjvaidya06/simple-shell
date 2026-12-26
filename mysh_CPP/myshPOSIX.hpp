#ifndef _MYSH_POSIXMAIN_HPP
#define _MYSH_POSIXMAIN_HPP

#include <unistd.h>
#include <array>
#include <optional>
#include "tokenizer.hpp"
#include "PosixFD.hpp"

namespace mysh{
    class Shell{
        private:
            std::array<int, 2> pipefd{};
            std::array<unistdHelper::PosixFD, 2> pipeOwner{};
            std::optional<unistdHelper::PosixFD> lastPipe = std::nullopt;

            void handleRedirect(RedirectionState from, RedirectionState to);
            void makePipe();

        public:
            //TODO: Write helpers instead of exposing the whole tokenizer class
            Tokenizer tokenizer{};
            // Shell() = default;
            Shell();
            bool runCommand();
            void reset();
    };
    bool isInteractive();
    void setStdinFile(std::filesystem::path file);
    std::filesystem::path getHome();
}

#endif
