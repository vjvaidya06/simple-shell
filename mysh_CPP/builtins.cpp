#include "builtins.hpp"
#include <cstdlib>
#include <expected>
#include <filesystem>
#include <system_error>
// #include <print>
#include <optional>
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
    //TODO: Make these std::expected
    //std::filesystem::path pwd(){
    std::expected<std::filesystem::path, std::error_code> pwd(){
        using Result = std::expected<std::filesystem::path, std::error_code>;
        std::error_code ec{};
        std::filesystem::path cwd = std::filesystem::current_path(ec);
        if (ec){
            // std::println("Threw error: {}", ec.message());
            return Result(std::unexpect, ec);
        }
        return Result(cwd);
    }

    std::optional<std::error_code> cd(const std::optional<std::filesystem::path> destination){
        std::error_code ec{};
        std::filesystem::path home = getHome();
        if (!destination.has_value()){
            //No value, go to home
            // std::filesystem::current_path(std::getenv("HOME"), ec);
            std::filesystem::current_path(home, ec);
        }
        else if (destination.value().is_relative()){
            std::filesystem::current_path(home / *destination, ec);
        }
        //Absolute path
        else{
            std::filesystem::current_path(*destination, ec);
        }
        if (ec){
            return std::optional<std::error_code>(ec);
        }
        return std::nullopt;
        
    }

    std::expected<std::filesystem::path, std::string> which(const std::filesystem::path executable){
        // using WhichError = std::expected<std::filesystem::path, std::error_code>;
        using WhichError = std::expected<std::filesystem::path, std::string>;
        std::error_code ec{};
        if (executable.has_parent_path()){
            if (std::filesystem::exists(executable, ec)){
                if (ec){
                    return WhichError(std::unexpect, ec.message());
                }
                return WhichError(executable);
            }
            return WhichError(std::unexpect, "Executable not found");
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
        return WhichError(std::unexpect, "Executable not found");
    }

}
