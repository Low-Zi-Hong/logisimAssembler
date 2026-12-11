#include "lexer.h"
#define TEST(x) if (x) {std::cerr<< "lexer terminated due to error"; return 1;}

int searchToken(std::string str,std::vector<Token> * token, int line, int col, bool isVal, std::string fileName) {
    auto it = TOKEN_TABLE.find(str);
    if (it != TOKEN_TABLE.end()) {
        token->push_back(Token{it-> second, str, 0, (size_t)line,  (size_t)col, fileName});
    } else {
        if (isVal) {
            try {
                int value = std::stoi(str,nullptr, 0);
                token->push_back(Token{tokenFormat::t_number, str, value, (size_t)line,  (size_t)col, fileName});
            } catch (...) {
                std::cerr << fileName <<":" << line << ": " <<  "error: Cannot identify number " << str << " col: " << col << "\n";
                return 1; 
            }
        } else {
            token->push_back(Token{tokenFormat::t_identifier, str, 0 , (size_t)line,  (size_t)col, fileName});
        }
        // I dont think we can identify unknow token? cuz can be classify to identifier
        //std::cerr << "Cannot identify token " << str << " at: line " << line << " col: " << col;
        //return 1;
    }

    return 0;
}

int lex(file* files, std::vector<Token> * token) {
    std::vector<std::string>& lines = files->lines;

    //for (auto& str : lines) {
        for (int s = 0; s < lines.size(); s++){
        auto& str = lines[s];
        int ptr = -1;
        bool isValue = false;   
        for (int i = 0; i < str.size(); i++) {
            char c = str[i];
            // skip space and tab
            switch (c){
                // these are all space tab and enter
                case 9:
                case 10:
                case 13:
                case 32:
                    if(ptr >= 0 && ptr != std::string::npos) {
                        TEST(searchToken(str.substr(ptr, i-ptr),token,s+1,i, isValue, files->fileName[s]));
                        isValue = false;
                        ptr = -1;
                        break;
                    }
                    break;

                // alphabet
                case 65 ... 90:
                case 97 ... 122:
                case 95:
                    if (ptr < 0) {
                        ptr =i;
                        break;
                    }
                    break;

                // digits
                case 48 ... 57:

                    if (ptr < 0 || ptr == std::string::npos) {
                        ptr = i;
                        if (i + 1 < str.size() && str[i+1] == 'x') i++;
                        isValue = true;
                        break;
                    }
                    break;
                
                case 33:  // !
                case 38:  // &
                case 60:  // <
                case 61:  // =
                case 62:  // >
                case 124: // |
                    if (ptr >= 0) {
                        TEST(searchToken(str.substr(ptr, i - ptr), token, s+1, i, isValue, files->fileName[s]));
                        ptr = -1;
                    }
                    if (i + 1 < str.size() && (
                        ((c == '!' || c == '<' || c == '=' || c == '>') && str[i + 1] == '=') ||
                        ((c == '&' || c == '<' || c == '>' || c == '|') && str[i + 1] == c)
                    )) {
                        TEST(searchToken(str.substr(i, 2), token, s+1, i, false, files->fileName[s]));
                        i++; // 跳过已经被合并的第二个字符
                    } else {
                        TEST(searchToken(std::string(1, c), token, s+1, i, false, files->fileName[s]));
                    }
                    isValue = false;
                    break;

                case 34 ... 37:
                case 39 ... 41:
                case 44:
                case 46:
                case 58 ... 59:
                case 63 ... 64:
                case 91 ... 94:
                case 123:
                case 125:
                case 126:
                    if(ptr >= 0 && ptr != std::string::npos) {
                        TEST(searchToken(str.substr(ptr, i-ptr),token,s+1,i, isValue, files->fileName[s]));
                        ptr = -1;
                    }
                    TEST(searchToken(std::string(1,c),token,s+1,i, false, files->fileName[s]));
                    isValue = false;
                    break;

                case 43: // +
                case 45: // -
                    if (ptr >= 0 && ptr != std::string::npos) {
                        TEST(searchToken(str.substr(ptr, i - ptr), token, s+1, i, isValue, files->fileName[s]));
                        ptr = -1;
                    }
                    if (i + 1 < str.size() && 
                    ((c == '+' && (str[i + 1] == '+' || str[i + 1] == '=')) || 
                    (c == '-' && (str[i + 1] == '-' || str[i + 1] == '=')))) {
                        TEST(searchToken(str.substr(i, 2), token, s+1, i, false, files->fileName[s]));
                        i++; // 跳过已经被合并的第二个字符
                    } else {
                        TEST(searchToken(std::string(1, c), token, s+1, i, false, files->fileName[s]));
                    }
                    isValue = false;
                    break;

                case 42:    
                case 47:
                 if(ptr >= 0 && ptr != std::string::npos) {
                        TEST(searchToken(str.substr(ptr, i-ptr), token, s+1, i, isValue, files->fileName[s]));
                        ptr = -1;
                    }
                    if (i + 1 < str.size() && str[i + 1] == '=') {
                        TEST(searchToken(str.substr(i, 2), token, s+1, i, false, files->fileName[s]));
                        i++;
                    } else {
                        TEST(searchToken(std::string(1,c), token, s+1, i, false, files->fileName[s]));
                    }
                    isValue = false;
                    break;   
            }
        }
        if (ptr >= 0) {
            TEST(searchToken(str.substr(ptr), token, s + 1, str.size(), isValue, files->fileName[s]));
        }
    }

    return 0;
}