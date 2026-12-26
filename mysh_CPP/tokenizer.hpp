#ifndef _MYSH_TOKENIZER
#define _MYSH_TOKENIZER

#include <variant>
#include <vector>
#include <string>
#include <expected>
#include <filesystem>
#include <string_view>

namespace mysh {
    enum class TokenizerStates{
        Comment,
        Quote,
        None
    };
    enum class CommandResult{
        Malformed,
        Incomplete,
        //Should partial command and no tokens to read should be different states?
        //In this build sure. I might remove this in the future, where I don't wanna erase an incomplete command
        Empty
    };
    template<class... Ts>
    struct visitHelper : Ts... { using Ts::operator()...; };
    struct NoRedirect{};
    struct PipeRedirect{};
    struct FileRedirect{
        std::filesystem::path file;
    };
    using RedirectionState = std::variant<NoRedirect, PipeRedirect, FileRedirect>;
    class Tokenizer{
        private:
            TokenizerStates state {TokenizerStates::None};
            std::vector<std::string> tokens{};
            std::size_t end_pos{0};
            std::vector<const char*> command{};
            RedirectionState stdinRedirect = NoRedirect{};
            RedirectionState stdoutRedirect = NoRedirect{};

            void tokenizeWord(std::string_view token);
            // bool handleRedirect(std::size_t currentSize);
            bool checkRedirect(std::size_t currentSize);
            // void swapPipes();
            void initializeRedirects();
            // bool handleRedirects();

        public:
            // RedirectionState stdinRedirect = NoRedirect{};
            // RedirectionState stdoutRedirect = NoRedirect{};
            const RedirectionState& stdin() const {return stdinRedirect; };
            const RedirectionState& stdout() const {return stdoutRedirect; };
            Tokenizer() = default;
            void tokenize(std::string_view line);

            const std::vector<std::string>& getTokens() const{
                return tokens;
            };

            const TokenizerStates& getState() const{
                return state;
            }
            // std::optional<std::vector<const char*>> getCommand();
            // std::expected<std::vector<const char*>, CommandResult> getCommand();
            std::expected<std::vector<const char*>, CommandResult> getCommand();
            void eraseCommand();
            void reset();
    };
}


#endif
