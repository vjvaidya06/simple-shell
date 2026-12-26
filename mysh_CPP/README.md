# Mysh C++ Version

As a learning experience, I wanted to try reimplementing mysh in modern C++. Eventually it'll also support Windows.

## Dependencies
GNU Make and a standard library with support for `<print>`, `<expected>`, and `<ranges>`. Tested on GCC 14.2.

## Quickstart
```bash
make
./mysh
```

### Built-ins
| Command | Behavior |
| --- | --- |
| `pwd` | Prints the current working directory. |
| `cd` | Changes to the directory set by `HOME`. Supplying a destination currently has no effect. |
| `which <command>` | Prints the first matching path or reports that the command is a built-in or was not found. |
| `exit` | Ends the shell session with status 0. |

## Extensions over the original C shell
Now supports quotes and semicolons the same way bash does. Also expands ~. All built-ins are now cross platform.

## Modern C++ Features
While the original C shell would compile with a C++ compiler with minimal changes, I wanted to do a full rewrite in idiomatic modern C++. Here are a few things I used.

- `tokenizer.cpp` uses C++20/23 ranges and views to split input and find quotes and command separators. It represents input and output redirection with C++17 `std::variant`.
- `builtins.cpp` and `wildcardExpansion.cpp` use C++17 `std::filesystem` for directory changes, path lookup, and filename matching. C+++23 `std::expected` carries results or errors, and `std::optional` represents values that may be absent.
- `myshPOSIX.cpp` uses POSIX calls to launch and connect processes. The move-only `PosixFD` wrapper closes owned file descriptors when they go out of scope.
- The only exception thrown is in `mysh::exit` in `builtins.cpp`. This is caught by main and ensures stack unwinding, calling all destructors. I implemented it this way because `std::exit` doesn't unwind the stack.

## Current Limitations
- built-ins don't support file/pipe redirection yet
- literal double quotes are unsupported, since backslash escaping hasn't been implemented yet. Along with that, singular newlines and semicolons aren't supported (" ;" is valid, but ";" is treated like a regular semicolon).
- Use spaces around `<` and `>`. Output redirection starts writing at the beginning of an existing file and can leave old content after the new output.
- Wildcard expansion supports `*` in the filename of the final word before a command separator. It matches regular files and leaves an unmatched pattern as written.
