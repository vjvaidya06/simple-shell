#include <cstdio>
#include <expected>
#include <print>
#include <ranges>
#include <variant>
#include "tokenizer.hpp"
#include "wildcardExpansion.hpp"

namespace{
    inline bool isEndChar(char c){
        return c == ';' || c =='\n' || c == '|' || c == '\0';
    }
}

namespace mysh{

    bool Tokenizer::checkRedirect(std::size_t idx){
        if (idx >= tokens.size()){
            std::println("idx of {} too big. Tokens size: {}", idx, tokens.size());
            return true;
        }
        const auto& curtoken = tokens[idx];
        if (curtoken.size() == 1){
            if (idx + 1 >= tokens.size()){
                if (curtoken[0] == '|'){
                    stdoutRedirect = PipeRedirect{};
                }
                return true;
            }
            switch (curtoken[0]){
                case '>':
                    if (tokens[idx+1].size() != 1 || !isEndChar(tokens[idx+1][0])){
                        stdoutRedirect = FileRedirect{std::filesystem::path(tokens[idx+1])};
                        return true;
                    }
                    //malformed
                    else{
                        stdoutRedirect = NoRedirect{};
                        stdinRedirect = NoRedirect{};
                        return false;
                    }
                    break;
                case '<':
                    if (tokens[idx+1].size() != 1 || !isEndChar(tokens[idx+1][0])){
                        stdinRedirect = FileRedirect{std::filesystem::path(tokens[idx+1])};
                        return true;
                    }
                    //malformed
                    else{
                        stdoutRedirect = NoRedirect{};
                        stdinRedirect = NoRedirect{};
                        return false;
                    }
                    break;
                case '|':
                    stdoutRedirect = PipeRedirect{};
                    return true;
                    break;
                default:
                    return true;
            }
        }
        return true;
    }

    //An individual word can have more than one token
    //This handles that
    void Tokenizer::tokenizeWord(std::string_view token){
        auto imp_tokens = token 
        | std::views::enumerate
        | std::views::filter([](const auto& pair){
                return std::get<1>(pair) == '"' || isEndChar(std::get<1>(pair));
                });
        std::size_t last = 0;
        for (auto&& [index, character]: imp_tokens){
            if (character == '"'){
                tokens.back() += token.substr(last, index-last);
                state = (state == TokenizerStates::None) ? TokenizerStates::Quote : TokenizerStates::None;
            }
            else{
                tokens.back() += token.substr(last, index-last);
                if (state == TokenizerStates::Quote){
                    // tokens.back() += ';';
                    tokens.back() += character;
                }
                //Non commented end character is the only character in the word
                //In this case tokens.back() is an empty string 
                //Destroy that extra empty string
                else{
                    if (token.size() == 1){
                        //Note that token becomes a dangling pointer after this
                        //Make sure that isn't an issue
                        //I guess it should just point to the new token we add
                        tokens.pop_back();
                    }
                    //Check if the second last token is < or >
                    //Expand wildcard, select the first term in the expansion
                    if (tokens.size() > 0){
                        expandWildcard(&tokens);
                    }
                    tokens.emplace_back(std::string(1, character));
                    //Note that we can only redirect to one thing at a time
                }
                //Do we need this?
                if (index + 1 != token.size()){
                    tokens.emplace_back("");
                }
            }
            last = index+1;
        }
        if (last < token.size()){
            if (tokens.size() == 0){
                tokens.emplace_back(token.substr(last));
            }
            else{
                tokens.back() += token.substr(last);
            }
        }
    }

    //TODO: backslash escaping
    void Tokenizer::tokenize(std::string_view line){
        auto result = line | std::views::split(' ');
        for (auto&& word : result){
            std::string_view token(word.begin(), word.end());
            if (state == TokenizerStates::None){
                if (word.empty()){
                    continue;
                }
                if (token[0] == '#'){
                    state = TokenizerStates::Comment;
                }
                else{
                    tokens.emplace_back("");
                }
            }
            //Comment could end in the same token, so don't use else if
            if (state == TokenizerStates::Comment){
                std::size_t newline = token.find('\n');
                if (newline == std::string::npos){
                    continue;
                }
                else if (newline + 1 == token.size()){
                    state = TokenizerStates::None;
                    tokens.emplace_back("\n");
                    continue;
                }
                else{
                    if (newline+1 < token.length()){
                        token.remove_prefix(newline+1);
                        tokens.emplace_back("");
                    }
                    state = TokenizerStates::None;
                }
            }
            else if (state == TokenizerStates::Quote){
                tokens.back() += " ";
            }
            //This needs to include all possible end characters
            tokenizeWord(token);
        }
    }

    std::expected<std::vector<const char*>, CommandResult> Tokenizer::getCommand(){
        using CommandError = std::expected<std::vector<const char*>, CommandResult>;
        if (state == TokenizerStates::Quote){
            return CommandError(std::unexpect, CommandResult::Incomplete);
        }

        initializeRedirects();
        if (tokens.empty()){
            return CommandError(std::unexpect, CommandResult::Empty);
        }
        //TODO: Do we need this?
        // if (end_pos != 0){
        //     end_pos++;
        // }
        for (std::size_t i = end_pos; i < tokens.size(); i++){
            if (tokens[i].size() == 0){
                //TODO: monkey patch, find the actual issue
                //Is there still an issue? The problem was with not properly handling </> file.txt
                continue;
            }
            //Note that the command vector does not own the string
            //A trailing </> is treated as malformed
            if (tokens[i].size() == 1){ 
                if(!checkRedirect(i)){
                    end_pos = i+1;
                    return CommandError(std::unexpect, CommandResult::Malformed);
                }
                if (isEndChar(tokens[i][0])){
                    command.push_back(nullptr);
                    end_pos = i;
                    //Solitary end character
                    if (command.size() == 1){
                        eraseCommand();
                        return CommandError(std::unexpect, CommandResult::Empty);
                    }
                    return CommandError(command);
                }
            }
            //Remember not to push back end characters or </>
            if (tokens[i].size() != 1 || (tokens[i][0] != '<' && tokens[i][0] != '>')){
                command.emplace_back(tokens[i].c_str());
            }else{
                i++;
            }
        }
        return CommandError(std::unexpect, CommandResult::Incomplete);
    }

    void Tokenizer::eraseCommand(){
        if (tokens[end_pos].size() != 1 || !isEndChar(tokens[end_pos][0])){
            std::println("Called erase without a full command");
            std::println("Final token: {}. One after: {}", tokens[end_pos], tokens[end_pos + 1]);
            // return;
        }
        //If I forget this, command will be left with dangling pointers
        command.clear();
        //Garbage data for tokens.size, there's nothing here
        //This was a result of calling tokens.erase() on an empty vector, fixed now 
        if (tokens.size() > 0){
            tokens.erase(tokens.begin(), tokens.begin() + end_pos + 1);
        }
        end_pos = 0;
    }

    void Tokenizer::initializeRedirects(){
        if (std::holds_alternative<PipeRedirect>(stdoutRedirect)){
            stdinRedirect = stdoutRedirect;
            stdoutRedirect = NoRedirect{};
        }else{
            stdinRedirect = NoRedirect{};
            stdoutRedirect = NoRedirect{};
        }
    }

    void Tokenizer::reset(){
        command.clear();
        tokens.clear();
        state = TokenizerStates::None;
        end_pos = 0;
        stdinRedirect = NoRedirect{};
        stdoutRedirect = NoRedirect{};
    }
}
