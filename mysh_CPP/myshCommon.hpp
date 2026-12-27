#ifndef MYSH_COMMON_HPP
#define MYSH_COMMON_HPP

#include "tokenizer.hpp"
#include <filesystem>
#include <vector>
#include <atomic>

namespace mysh{
    void printPrefix(bool interactive, const TokenizerStates& state);
    void handleBuiltin(const std::vector<const char*>& command);
    std::vector<std::filesystem::path> getPath();
    [[nodiscard]]
    bool isBuiltin(std::string_view command);
    void handleCtrlC();
    inline constinit std::atomic<bool> g_sigint_received{false};
}

#endif
