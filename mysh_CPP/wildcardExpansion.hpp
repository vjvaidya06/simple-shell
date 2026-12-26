#ifndef MYSH_WILDCARDS_HPP
#define MYSH_WILDCARDS_HPP

#include <vector>
#include <string>

namespace mysh{
    std::vector<std::string> expandWildcard(std::string_view pattern);
    bool expandWildcard(std::vector<std::string> *tokens);
}

#endif
