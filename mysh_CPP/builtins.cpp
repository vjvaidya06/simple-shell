#include "builtins.hpp"
#include <cstdlib>
#include <expected>
#include <filesystem>
#include <system_error>
#include <format>
#include <optional>
#include <print>
#include "myshCommon.hpp"

#if __has_include(<unistd.h>)
#include "myshPOSIX.hpp"
#else
#include "myshWindows.hpp"
#endif

namespace mysh{
    void exit(int status_code){
        throw ExitException{status_code};
    }
    std::expected<std::filesystem::path, std::error_code> pwd(){
        using Result = std::expected<std::filesystem::path, std::error_code>;
        std::error_code ec{};
        std::filesystem::path cwd = std::filesystem::current_path(ec);
        if (ec){
            return Result(std::unexpect, ec);
        }
        return Result(cwd);
    }

    std::optional<std::error_code> cd(std::optional<std::filesystem::path> destination){
        std::error_code ec{};
        std::filesystem::path home = getHome();
        if (!destination.has_value()){
            //No argument, go to home
            std::filesystem::current_path(std::filesystem::canonical(home, ec), ec);
        }
        else{
            std::filesystem::path newdest = *destination;
            if (newdest.string()[0] == '~'){
                newdest = home / (newdest.lexically_relative("~/"));
            }
            std::filesystem::current_path(std::filesystem::canonical(newdest, ec), ec);
        }
        if (ec){
            return std::optional<std::error_code>(ec);
        }
        return std::nullopt;
        
    }

    std::expected<std::filesystem::path, std::string> which(std::string_view command){
        using WhichError = std::expected<std::filesystem::path, std::string>;
        if (isBuiltin(command)){
            return WhichError(std::unexpect, std::format("{}: shell built-in command", command));
        }
        std::error_code ec{};
        std::filesystem::path executable(command);
        if (executable.has_parent_path()){
            if (std::filesystem::exists(executable, ec)){
                if (ec){
                    return WhichError(std::unexpect, ec.message());
                }
                return WhichError(executable);
            }
            return WhichError(std::unexpect, std::format("{} not found", command));
        }
        std::vector<std::filesystem::path> paths = getPath();
        for (const auto& path : paths){
            if (std::filesystem::exists(path / executable, ec)){
                if (ec){
                    return WhichError(std::unexpect, ec.message());
                }
                return WhichError(path / executable);
            }
        }
        return WhichError(std::unexpect, std::format("{} not found", command));
    }

}
