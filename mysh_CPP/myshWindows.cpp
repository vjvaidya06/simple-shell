#include <windows.h>
#include <cstdio>
#include <io.h>
#include "myshWindows.hpp"

namespace mysh{
    bool isInteractive(){
        return _isatty(_fileno(stdin));
    }
}
