#include <windows.h>
#include <cstdio>
#include <io.h>

namespace mysh{
    bool isInteractive(){
        return _isatty(_fileno(stdin));
    }
}
