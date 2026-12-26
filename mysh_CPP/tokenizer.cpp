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

    //File redirection handler
    //getCommand needs to call this
    //The reason I had this be one token long is because it's handled in getCommand
    //I don't want it walking all of tokens
    //Fix it
    //Handle the case where an end character is next
    //The way I've designed it an end character should always be last
    //So this design shouldn't even work
    //Again, there should never be a case where </> is the last character?
    //Why? We leave the terminal in canonical mode. Every read line ends with a newline.
    //End chars aren't part of command but they are part of tokens
    bool Tokenizer::checkRedirect(std::size_t idx){
        // std::println("Handling redirect on {}. Next char is {}", tokens[idx], tokens[idx+1]);
        if (idx >= tokens.size()){
            std::println("idx of {} too big. Tokens size: {}", idx, tokens.size());
            return true;
        }
        const auto& curtoken = tokens[idx];
        if (curtoken.size() == 1){
            // if (idx >= tokens.size() - 1){
            if (idx + 1 >= tokens.size()){
                if (curtoken[0] == '|'){
                    stdoutRedirect = PipeRedirect{};
                }
                return true;
            }
            switch (curtoken[0]){
                case '>':
                    // if (idx < tokens.size() - 1){
                    if (tokens[idx+1].size() != 1 || !isEndChar(tokens[idx+1][0])){
                    // if (&curtoken != &tokens.back()){
                        stdoutRedirect = FileRedirect{std::filesystem::path(tokens[idx+1])};
                        // stdoutRedirect = FileRedirect{std::filesystem::path(*(&curtoken + 1))};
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
                    // if (idx < tokens.size() - 1){
                    if (tokens[idx+1].size() != 1 || !isEndChar(tokens[idx+1][0])){
                    // if (&curtoken != &tokens.back()){
                        stdinRedirect = FileRedirect{std::filesystem::path(tokens[idx+1])};
                        // stdinRedirect = FileRedirect{std::filesystem::path(*(&curtoken + 1))};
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
                // return std::get<1>(pair) == '"' || std::get<1>(pair) == ';';
                return std::get<1>(pair) == '"' || isEndChar(std::get<1>(pair));
                });
        std::size_t last = 0;
        for (auto&& [index, character]: imp_tokens){
            // std::println("{}, {}", character, index);
            if (character == '"'){
                tokens.back() += token.substr(last, index-last);
                state = (state == TokenizerStates::None) ? TokenizerStates::Quote : TokenizerStates::None;
            }
            else{
                //substr is really (start, len) and not (start, end)
                //Damn you Bjarne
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
                        //TODO: Note that token becomes a dangling pointer after this
                        //Make sure that isn't an issue
                        //I guess it should just point to the new token we add
                        tokens.pop_back();
                    }
                    //Check if the second last token is < or >
                    //Expand wildcard, select the first term in the expansion
                    // std::size_t currentSize = tokens.size();
                    if (tokens.size() > 0){
                        expandWildcard(&tokens);
                    }
                    // tokens.push_back(std::string(1, character));
                    tokens.emplace_back(std::string(1, character));
                    //Note that we can only redirect to one thing at a time
                    //handleRedirect(currentSize);
                    //pipes overrule file redirects
                    /*if (character == '|'){
                        stdoutRedirect = PipeRedirect{};
                    }*/
                }
                //Do we need this?
                // if (index != token.size() - 1){
                if (index + 1 != token.size()){
                    tokens.push_back("");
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

    //End character parsing
    //When an end character is found
    //TODO: backslash escaping
    //TODO: Redirection
    //TODO: How do we handle redirection state when we hold multiple commands in a line?
    //Let getCommand handle it instead
    void Tokenizer::tokenize(std::string_view line){
        auto result = line | std::views::split(' ');
        for (auto&& word : result){
            std::string_view token(word.begin(), word.end());
            if (state == TokenizerStates::None){
                if (word.empty()){
                    continue;
                }
                // std::println("Word: {}", token);
                if (token[0] == '#'){
                    state = TokenizerStates::Comment;
                }
                else{
                    tokens.push_back("");
                }
            }
            //Comment could end in the same token, so don't use else if
            if (state == TokenizerStates::Comment){
                std::size_t newline = token.find('\n');
                if (newline == std::string::npos){
                    continue;
                }
                else{
                    if (newline+1 < token.length()){
                        token.remove_prefix(newline+1);
                        tokens.push_back("");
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

    //consider the ls > ; case, or the rm \n case
    //I think I'll accept the limitation of not being able to name files end characters
    //";" would not be a valid filename. " ;" would be.
    //Then what should I do for ls > ;?
    //Maybe I should use the malformed command pattern
    //If I do: remember, check if the next character is an end character.
    //If it is, then only do we panic
    //Again there will never be a case when we get an incomplete command, canonical mode will take care of that for us
    //Just in case, check for "ls >" and handle it. Checking ahead is undefined behavior
    // std::optional<std::vector<const char*>> Tokenizer::getCommand(){
    // Handle redirects from here. Set the redirect state. We maintain whatever the last redirect is.
    std::expected<std::vector<const char*>, CommandResult> Tokenizer::getCommand(){
        //unsupported in GCC 14
        // std::println("Called get command. Current state of tokens: {}", tokens);
        // std::println("Called get command. Current state of tokens: ");
        // for (const auto& t : tokens){
        //     std::print("|{}, size: {}| ", t, t.size());
        // }
        // std::println();
        // if (std::holds_alternative<PipeRedirect>(stdoutRedirect)){
        //     swapPipes();
        // }
        using CommandError = std::expected<std::vector<const char*>, CommandResult>;
        if (state == TokenizerStates::Quote){
            return CommandError(std::unexpect, CommandResult::Incomplete);
        }

        initializeRedirects();
        if (tokens.empty()){
            // return std::nullopt;
            // return CommandError(std::unexpect, CommandResult::Incomplete);
            return CommandError(std::unexpect, CommandResult::Empty);
        }
        //TODO: Do we need this?
        // if (end_pos != 0){
        //     end_pos++;
        // }
        for (std::size_t i = end_pos; i < tokens.size(); i++){
            if (tokens[i].size() == 0){
                //TODO: monkey patch, find the actual issue
                continue;
            }
            //Note that the command vector does not own the string
            //A trailing </> is treated as malformed
            // std::println("Token: {}, size: {}", tokens[i], tokens)
            // if (tokens[i].size() == 1 && isEndChar(tokens[i][0])){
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
                // if (i > 0){
                    // std::println("Last token: {}, size: {}, char: {}", tokens[i-1], tokens[i-1].size(), tokens[i-1][0]);
                    // if (tokens[i-1].size() == 1){
                    // if (tokens[i].size() == 1){
                        //</> will always be a full token on their own
                        // if (tokens[i-1][0] == '>' || tokens[i-1][0] == '<'){
                //Malformed is only returned if the character in front of </> is and end char
                //This means tokens[i+1] must exist
                // if(!handleRedirect(i)){
                    // }
                // }
                // return command;
                // I have to do this, or RVO breaks
                // Thank you Bjarne
                // return std::optional<std::vector<const char*>>{command};
            }
            //Remember not to push back end characters or </>
            if (tokens[i].size() != 1 || (tokens[i][0] != '<' && tokens[i][0] != '>')){
                command.push_back(tokens[i].c_str());
            }else{
                i++;
            }
        }
        // return std::nullopt;
        return CommandError(std::unexpect, CommandResult::Incomplete);
    }

    //Should I still erase on incomplete command?
    //Theoretically we should never be there
    //Actually in the case of the malformed command we will be
    void Tokenizer::eraseCommand(){
        if (tokens[end_pos].size() != 1 || !isEndChar(tokens[end_pos][0])){
            std::println("Called erase without a full command");
            std::println("Final token: {}. One after: {}", tokens[end_pos], tokens[end_pos + 1]);
            // return;
        }
        //If I forget this, command will be left with dangling pointers
        command.clear();
        //Garbage data for tokens.size, there's nothing here
        // std::println("Tokens size: {}, end_pos: {}", tokens.size(), end_pos);
        // std::println("First elem? {}", tokens[0]);
        // Just to be safe
        if (tokens.size() > 0){
            tokens.erase(tokens.begin(), tokens.begin() + end_pos + 1);
        }
        end_pos = 0;
    }

    //Problem
    //We want to swap the states here
    //Swapping the actual pipes will have to be done in main
    //I don't like the logic being decoupled
    void Tokenizer::initializeRedirects(){
        if (std::holds_alternative<PipeRedirect>(stdoutRedirect)){
            stdinRedirect = stdoutRedirect;
            stdoutRedirect = NoRedirect{};
        }else{
            stdinRedirect = NoRedirect{};
            stdoutRedirect = NoRedirect{};
        }
        // std::swap()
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
