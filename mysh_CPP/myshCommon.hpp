#ifndef MYSH_COMMON_HPP
#define MYSH_COMMON_HPP

#include <filesystem>
#include <vector>

namespace mysh{
    void printPrefix(bool interactive);
    void handleBuiltin(std::vector<const char*> command);
    std::vector<std::filesystem::path> getPath();
    [[nodiscard]]
    bool isBuiltin(std::string_view command);
}

#endif
