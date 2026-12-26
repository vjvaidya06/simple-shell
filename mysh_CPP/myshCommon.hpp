#ifndef MYSH_COMMON_HPP
#define MYSH_COMMON_HPP

#include <vector>
namespace mysh{
    void printPrefix(bool interactive);
    void handleBuiltin(std::vector<char*> command);
}

#endif
