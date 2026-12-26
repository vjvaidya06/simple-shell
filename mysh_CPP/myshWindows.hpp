#ifndef MYSH_WINDOWS_HPP
#define MYSH_WINDOWS_HPP
#include <filesystem>

namespace mysh{
    void setStdinFile(std::filesystem::path file);
    bool isInteractive();
}
#endif
