#include "parser.h"

#define TEST(x) if (x.error) {std::cerr<< "parser terminated due to error\n"; return 1;}
#define TEST_RES(x) if (x.error) { return Result{ASTNode{}, true}; }
#define TEST_INT(x) if (x) { std::cerr << "parser terminated due to error\n"; return 1; }

#define peak(x) tokens->at(x)

int getPrecedence(tokenFormat t) {
switch (t) {
        case tokenFormat::t_orcmp:  return 1;  // ||
        case tokenFormat::t_andcmp: return 2;  // &&
        case tokenFormat::t_or:     return 3;  // |
        case tokenFormat::t_xor:    return 4;  // ^
        case tokenFormat::t_and:    return 5;  // &
        case tokenFormat::t_eq:
        case tokenFormat::t_neq:    return 6;  // == !=
        case tokenFormat::t_lt:
        case tokenFormat::t_gt:
        case tokenFormat::t_lte:
        case tokenFormat::t_gte:    return 7;  // < > <= >=
        case tokenFormat::t_shl:
        case tokenFormat::t_shr:    return 8;  // << >>
        case tokenFormat::t_add:
        case tokenFormat::t_sub:    return 9;  // + -
        case tokenFormat::t_mul:
        case tokenFormat::t_div:    return 10; // * /
        default:                    return 0;
    }
}

// helper func
bool canPrecedebinaryOp(tokenFormat t) {
    return t == tokenFormat::t_identifier ||
           t == tokenFormat::t_number     ||
           t == tokenFormat::t_rparen     ||
           t == tokenFormat::t_rbracket;
}

// parse expression
Result parseExpr(std::vector<Token> * tokens, int start, int end)
{
    // create node for the expression
    ASTNode node;
    if (start >= end) {
        std::cerr << peak(start).file << ":" << peak(start).line << ": error: " <<"Error: empty expressopm\n";
        return Result{node, true};
    }

    int depth = 0;
    int minPrec = 999;
    int splitPos = -1;

    // loop throught the expression
    for (int i = start; i < end; i++) {
        tokenFormat t = peak(i).type;

        // only parse the outermost code
        if(t == tokenFormat::t_lparen || t == tokenFormat::t_lbracket) {depth++; continue;}
        if(t == tokenFormat::t_rparen || t == tokenFormat::t_rbracket) {depth--; continue;}
        if (depth > 0) continue;

        // exclude the uniary operation, skip the rest of the loop
        if((t==tokenFormat::t_and||t==tokenFormat::t_sub || t == tokenFormat::t_mul) &&
            (i == start || !canPrecedebinaryOp(peak(i-1).type))) {
                continue;
        }
        
        // determine the rank of the operation
        int prec = getPrecedence(t);
        // determine the lowest rank in the expression
        if (prec > 0 && prec <= minPrec) {
            minPrec = prec;
            splitPos = i;
        }
    }

    // if have any binary operation
    if (splitPos != -1) {
        // create node for the operation
        node.type = NodeType::BinaryOp;
        node.op = peak(splitPos).type;
        node.fromFile = peak(splitPos).file;

        // one binary operation const of two part, left and right
        // a [op] b; eg: a + b;
        Result leftRest = parseExpr(tokens, start, splitPos);
        Result rightRest = parseExpr(tokens, splitPos + 1, end);

        TEST_RES(leftRest);
        TEST_RES(rightRest);

        node.children.push_back(leftRest.node);
        node.children.push_back(rightRest.node);
        return Result{node,false};

    }

    // for lvl 11 and 12
    // and also for uninary operation
    tokenFormat first = peak(start).type;

    // if it is any of !, -, &, * which is a uninary op
    if (first == tokenFormat::t_not || first == tokenFormat::t_sub ||
        first == tokenFormat::t_and || first == tokenFormat::t_mul) {
        // create node
        node.type = NodeType::UnaryOp;
        node.op = first;
        node.fromFile = peak(start).file;
        
        // parse the following as expression like:
        // !x which x is an expression like !(x+x+x+x+x+x+x+x+x+x)
        Result operand = parseExpr(tokens, start + 1, end);
        TEST_RES(operand);

        node.children.push_back(operand.node);
        return Result{node, false};
    }

    // if it s a empth paren like (), skip the current first and last token
    if (first == tokenFormat::t_lparen && peak(end - 1).type == tokenFormat::t_rparen) {
        return parseExpr(tokens, start + 1, end - 1);
    }

    // if it is a number
    if (end - start == 1 && first == tokenFormat::t_number) {
        node.type = NodeType::Number;
        node.value = peak(start).value;
        node.fromFile = peak(start).file;
        return Result{node, false};
    }

    // if it is a variable
    if (end - start == 1 && first == tokenFormat::t_identifier) {
        node.type = NodeType::Variable;
        node.name = peak(start).str;
        node.fromFile = peak(start).file;
        return Result{node, false};
    }

    // if it is a array
    if (end - start >= 4 && first == tokenFormat::t_identifier &&
        peak(start + 1).type == tokenFormat::t_lbracket && peak(end - 1).type == tokenFormat::t_rbracket) {
        
        int d = 0;
        bool wholeMatch = true;
        for (int k = start + 1; k < end; k++) {
            if (peak(k).type == tokenFormat::t_lbracket) d++;
            else if (peak(k).type == tokenFormat::t_rbracket) d--;
            if (d == 0 && k < end - 1) { wholeMatch = false; break; }
        }

        if (wholeMatch) {
            Result idxRst = parseExpr(tokens, start + 2, end - 1);
            TEST_RES(idxRst);

            node.type = NodeType::Variable;
            node.name = peak(start).str;
            node.fromFile = peak(start).file;
            node.children.push_back(idxRst.node);
            return Result{node, false};
        }
    }

    // if it is a function call: func(...)
    if (end - start >= 3 && first == tokenFormat::t_identifier &&
        peak(start + 1).type == tokenFormat::t_lparen && peak(end - 1).type == tokenFormat::t_rparen) {

        int d = 0;
        bool wholeMatch = true;
        for (int k = start + 1; k < end; k++) {
            tokenFormat tk = peak(k).type;
            if (tk == tokenFormat::t_lparen || tk == tokenFormat::t_lbracket) d++;
            else if (tk == tokenFormat::t_rparen || tk == tokenFormat::t_rbracket) d--;
            if (d == 0 && k < end - 1) { wholeMatch = false; break; }
        }

        if (wholeMatch) {
            node.type = NodeType::Call;
            node.name = peak(start).str;
            node.fromFile = peak(start).file;

            if (end - start > 3) {
                int argStart = start + 2;
                int argDepth = 0;
                for (int k = start + 2; k <= end - 1; k++) {
                    tokenFormat tk = peak(k).type;
                    if (tk == tokenFormat::t_lparen || tk == tokenFormat::t_lbracket) argDepth++;
                    else if (tk == tokenFormat::t_rparen || tk == tokenFormat::t_rbracket) argDepth--;

                    if ((argDepth == 0 && tk == tokenFormat::t_comma) || k == end - 1) {
                        Result argRst = parseExpr(tokens, argStart, k);
                        TEST_RES(argRst);
                        node.children.push_back(argRst.node);
                        argStart = k + 1;
                    }
                }
            }
            return Result{node, false};
        }
    }

    // if none of above match then return error
    std::cerr << peak(start).file << ":" << peak(start).line << ": error: " << "Syntax error in expression at line " << peak(start).line << "\n";
    return Result{node, true};
}

int parse(std::vector<Token>* tokens, int start, int end, ASTNode* node); // declear here cuz parseIf use it...

// this if is slightly different with the previous parser
// it use the global t instead of focusing only the body
// just due to I lazy to refactor the logic and the flow lol
Result parseIf(std::vector<Token> * tokens, int start, int end, int* t){
    ASTNode rstNode;
    rstNode.type = (peak(*t).type == tokenFormat::t_if) ? NodeType::If : NodeType::While;
    rstNode.fromFile = peak(*t).file;
    
    // parse paren which stands for condition
    if (*t + 1 >= end || peak(*t + 1).type != tokenFormat::t_lparen) {
        std::cerr << peak(*t).file << ":" << peak(*t).line << ": error: expected '(' after if/while\n";
        return {rstNode, true};
    }
    *t += 2;
    if (*t >= end || peak(*t).type == tokenFormat::t_rparen) {
        std::cerr << peak(*t - 1).file << ":" << peak(*t - 1).line << ": error: empty condition in if/while\n";
        return {rstNode, true};
    }

    // parse contitions
    int startParam = *t;
    int endParam;
    int parenDepth = 0;

    while (*t < end && !(parenDepth == 0 && peak(*t).type == tokenFormat::t_rparen)) {
        if (peak(*t).type == tokenFormat::t_lparen) parenDepth++;
        else if (peak(*t).type == tokenFormat::t_rparen) parenDepth--;
        (*t)++;
    }
    if (*t >= end) {
        std::cerr << peak(*t - 1).file << ":" << peak(*t - 1).line << ": error: expected ')'\n";
        return {rstNode, true};
    }
    endParam = *t;

    // parse condition
    Result rst = parseExpr(tokens, startParam, endParam);
    TEST_RES(rst);
    rstNode.params.push_back(rst.node);

    

    // parse body
    // search for the start of the body
    (*t)++;
    if (*t >= end || peak(*t).type != tokenFormat::t_lbrace) {
        std::cerr << peak(*t).file << ":" << peak(*t).line << ": error: " << "Error: expected '{'\n";
        return {rstNode, true};
    }
    (*t)++;

    // for body 
    int bodyStart = *t;
    // we are only working on the outermost layer
    int braceDepth = 1;
    // if we ran into a child bracket do not parse anythin which means if we encounter a '{' do not do anything until '}'
    while (*t < end && braceDepth > 0) {
        // if we find a '{', depth + 1
        if (peak(*t).type == tokenFormat::t_lbrace) braceDepth++;
        // if we find a  '}', depth - 1
        else if (peak(*t).type == tokenFormat::t_rbrace) braceDepth--;
        // if we are at the main body, t++
        if (braceDepth > 0) (*t)++;
    }
    // so we find the end of the body
    // dump back the body and threat it as a program
    if (braceDepth != 0) {
        std::cerr << peak(*t - 1).file << ":" << peak(*t - 1).line << ": error: unclosed '{'\n";
        return {rstNode, true};
    }
    if (parse(tokens, bodyStart, *t, &rstNode) != 0) {
        return {rstNode, true};
    }

    // parse else (if exist)
    if (rstNode.type == NodeType::If && *t + 1 < end && peak(*t + 1).type == tokenFormat::t_else){
        // if an else exist
        *t += 2;
        if (*t >= end) {
            std::cerr << peak(*t - 1).file << ":" << peak(*t - 1).line << ": error: unexpected end after else\n";
            return {rstNode, true};
        }

        ASTNode Enode;
        Enode.type = NodeType::Else;
        Enode.fromFile = peak(*t).file;

        if (peak(*t).type == tokenFormat::t_if) {
            // for 'else if'
            Result subIf = parseIf(tokens, start, end, t);
            TEST_RES(subIf);
            Enode.children.push_back(subIf.node);
        } else {
            // for just else 
            if (peak(*t).type != tokenFormat::t_lbrace) {
                std::cerr << peak(*t).file << ":" << peak(*t).line << ": error: expected '{' after else\n";
                return {rstNode, true};
            }
            (*t)++;

            int elseStart = *t;
            int elseDepth = 1;
            while (*t < end && elseDepth > 0) {
                if (peak(*t).type == tokenFormat::t_lbrace) elseDepth++;
                else if (peak(*t).type == tokenFormat::t_rbrace) elseDepth--;
                if (elseDepth > 0) (*t)++;
            }
            if (elseDepth != 0) {
                std::cerr << peak(*t - 1).file << ":" << peak(*t - 1).line << ": error: unclosed '{' in else\n";
                return {rstNode, true};
            }
            if (parse(tokens, elseStart, *t, &Enode) != 0) {
                return {rstNode, true};
            }
        }
        rstNode.children.push_back(Enode);

    }
    return {rstNode,false};
}

// parse chuck of token which delclear a var
Result parseVarDeclr(std::vector<Token> * tokens, int start, int end) {
    int t = start;
    // main node
    ASTNode node;
    node.type = NodeType::VarDecl;
    node.name = peak(start + 1).str;
    node.fromFile = peak(start).file;
    
    // peak the third token
    tokenFormat third = peak(start +2).type;

    // determine type
    // for declearation we sure need a type while we only support int so just int
    if (peak(start).type == tokenFormat::t_int) {
        node.returnType = tokenFormat::t_int;
    }
    else {
        std::cerr << peak(start).file << ":" << peak(start).line << ": error: " << "cannot determine type of variable declearation which type:" << peak(start).str << " at line" << peak(start).line << " do not support in this version of c.\n";
        return Result{node, 1};
    }

    // check valid identifier (name of the var)
    if (peak(start +1).type != tokenFormat::t_identifier) {
        std::cerr << peak(start).file << ":" << peak(start).line << ": error: " << "cannot determine identifier of variable declearation which identifier:" << peak(start + 1).str << " at line" << peak(start).line << " do not support in this version of c.\n";
        return Result{node, 1};
    }


    // check assignment
    if (third == tokenFormat::t_semi){
        // no assignment occur
        return Result{node,0};
    }
    else if( third == tokenFormat::t_assign) {
        // parse the assignment to parse as Expression
        Result exprRest = parseExpr(tokens, start+3, end);
        TEST_RES(exprRest);

        node.children.push_back(exprRest.node);
        return Result{node, 0};
    }
    // check if is an array
    else if ( third == tokenFormat::t_lbracket) {
        t += 3;
        int idxStart = t;
        int bracketDepth = 1;
        while (t < end && bracketDepth > 0) {
            if (peak(t).type == tokenFormat::t_lbracket) bracketDepth++;
            else if (peak(t).type == tokenFormat::t_rbracket) bracketDepth--;
            if (bracketDepth > 0) t++;
        }
        if (bracketDepth != 0) {
            std::cerr << peak(t-1).file << ":" << peak(t-1).line << ": error: unclosed '['\n";
            return {ASTNode{}, true};
        }
        int idxEnd = t; // stop at ']'

        // check if the length of array is a number
        if (idxEnd - idxStart != 1 || peak(idxStart).type != tokenFormat::t_number || peak(idxStart).value <= 0) {
            std::cerr << peak(start).file << ":" << peak(start).line << ": error: array size must be a positive integer\n";
            return {ASTNode{}, true};
        }
        // put the value[length] to the node
        int arraySize = peak(idxStart).value; 
        node.value = peak(idxStart).value;
        
        // if no assignment occure
        if (t + 1 == end) {
            return Result{node, false};
        }

        // if asignment happen which means '=' is found
        // assignment of array need {}
        if (t + 1 >= end || peak(t + 1).type != tokenFormat::t_assign ||
            t + 2 >= end || peak(t + 2).type != tokenFormat::t_lbrace ||
            peak(end - 1).type != tokenFormat::t_rbrace) {
            std::cerr << peak(t).file << ":" << peak(t).line << ": error: expected ';' or '= { ... }' after ']'\n";
            return {ASTNode{}, true};
        }
        
        int listStart = t + 3; // token after '{'
        int listEnd = end - 1; // the pos of '}'

        if (listStart >= listEnd) {
            std::cerr << peak(t + 2).file << ":" << peak(t + 2).line << ": error: empty array initializer\n";
            return {ASTNode{}, true};
        }

        // slice according to comma ','
        int itemStart = listStart;
        int depth = 0;
        for (int i = listStart; i <= listEnd; i++) {
            if (i == listEnd || (depth == 0 && peak(i).type == tokenFormat::t_comma)) {
                Result elem = parseExpr(tokens, itemStart, i);
                TEST_RES(elem);
                node.children.push_back(elem.node);
                itemStart = i + 1;
            } else if (peak(i).type == tokenFormat::t_lparen || peak(i).type == tokenFormat::t_lbracket) {
                depth++;
            } else if (peak(i).type == tokenFormat::t_rparen || peak(i).type == tokenFormat::t_rbracket) {
                depth--;
            }
        }

        // look at element size
        if ((int)node.children.size() > arraySize) {
            std::cerr << peak(t + 2).file << ":" << peak(t + 2).line
                      << ": error: excess elements in array initializer (expected "
                      << arraySize << ", got " << node.children.size() << ")\n";
            return {ASTNode{}, true};
        }

        // if lower than element size then fill 0
        while ((int)node.children.size() < arraySize) {
            ASTNode zeroNode;
            zeroNode.type = NodeType::Number;
            zeroNode.value = 0;
            zeroNode.fromFile = peak(start).file;
            node.children.push_back(zeroNode);
        }

        return Result{node, false};

    }

    // find closing of the line
    std::cerr << peak(start).file << ":" << peak(start).line << ": error: " << " expected ';' or '=' at line " << peak(start).line << "\n";
    return Result{node, true};
}


// parse the body of the program or code block
int parse(std::vector<Token> * tokens, int start, int end, ASTNode* node) {
    // loop through the tokens in the body
    for (int t = start; t < end; t++) {
        // get token at position t
        Token& tk = tokens->at(t);

        // determine the token type of position t
        // in a body of a code it can be a function, a var declearation or any assignment
        // according to getting the first token type we can determine the following operation.
        if (tk.type == tokenFormat::t_int || tk.type == tokenFormat::t_void) {  // if it is int or void it might be a fn or declearation
            
            // peak the 3rd token
            // if declear int x = 10; the 3rd token is =
            // if fn int x () {} the 3rd token is ()
            if (t + 2 < end && (peak(t + 2).type == tokenFormat::t_assign ||
                    peak(t + 2).type == tokenFormat::t_semi   ||
                    peak(t + 2).type == tokenFormat::t_lbracket)) {
                // then is a declaration format for both normal and array

                // find the end of statement which is ;
                int start = t++;
                // search for semicolon
                while (t < end && peak(t).type!=tokenFormat::t_semi) {
                    t++;
                }
                int end = t;
                // pass the body to the parser for variable declearation
                Result rest = parseVarDeclr(tokens,start,end);
                TEST(rest);
                // push to the children
                node->children.push_back(rest.node);
            }
            else if (t + 4 < end && peak(t+1).type == tokenFormat::t_identifier && peak(t+2).type == tokenFormat::t_lparen) {
                // then is a fn

                // create node for the function
                ASTNode Fnode;
                Fnode.type = NodeType::Function;
                Fnode.name = peak(t+1).str;
                Fnode.returnType = peak(t).type;
                Fnode.fromFile = peak(t).file;

                // for parameters
                // start from the 3rd token which correspond to:
                // int abc () -> the '(' left parenthesis
                t+=3;
                if (t < end && peak(t).type != tokenFormat::t_rparen) {
                    // search for the parameter range
                    int startParam = t;
                    std::vector<int> inter;
                    //search for ')' right parenthesis or a ',' which stands for multiple input.
                    while (t < tokens->size() && peak(t).type!=tokenFormat::t_rparen) {
                        if (peak(t).type == tokenFormat::t_comma) inter.push_back(t); 
                        t++;
                    }
                    inter.push_back(t); 
                    // inter vector consist of every parameter.

                    // if more than 0 parameter
                    if (inter.size() > 0) {
                        for(int itr = 0; itr < inter.size(); itr++) {
                            // slice the parameter out
                            int endParam = inter[itr];
                            // the format of parameter should be like int x or anything so it must consist of 2 tokens
                            if (endParam - startParam != 2 || peak(startParam).type != tokenFormat::t_int) {
                                std::cerr << peak(startParam).file << ":" << peak(startParam).line << ": error: " << "Error: invalid parameter at line " << peak(startParam).line << "\n";
                                return 1;
                            }
                            // create node for each parameter.
                            ASTNode pNode;
                            pNode.type = NodeType::VarDecl;
                            pNode.returnType = tokenFormat::t_int;
                            pNode.name = peak(startParam + 1).str;
                            pNode.fromFile = peak(startParam + 1).file;
                            Fnode.params.push_back(pNode);
                            startParam = endParam + 1;
                        }
                    }
                }

                // search for the start of the body
                t++;
                if (t >= end || peak(t).type != tokenFormat::t_lbrace) {
                    std::cerr << peak(t).file << ":" << peak(t).line << ": error: " << "Error: expected '{'\n";
                    return 1;
                }
                t++;

                // for body 
                int bodyStart = t;
                // we are only working on the outermost layer
                int braceDepth = 1;
                // if we ran into a child bracket do not parse anythin which means if we encounter a '{' do not do anything until '}'
                while (t < end && braceDepth > 0) {
                    // if we find a '{', depth + 1
                    if (peak(t).type == tokenFormat::t_lbrace) braceDepth++;
                    // if we find a  '}', depth - 1
                    else if (peak(t).type == tokenFormat::t_rbrace) braceDepth--;
                    // if we are at the main body, t++
                    if (braceDepth > 0) t++;
                }
                // so we find the end of the body
                int bodyEnd = t;
                // dump back the body and threat it as a program
                TEST_INT(parse(tokens, bodyStart, bodyEnd, &Fnode));
                node->children.push_back(Fnode);
            }
        } else if (tk.type == tokenFormat::t_return){   
            // if it is a return statement
            if (peak(t+1).type == tokenFormat::t_semi) {    // stands for -> return;
                // return;
                ASTNode Rnode;
                Rnode.type = NodeType::Return;
                Rnode.fromFile = peak(t+1).file;
                node->children.push_back(Rnode);
            } else {    // return 0; or return anything;
                int start = t+1;
                while (t < tokens->size() && peak(t).type!=tokenFormat::t_semi) {
                    t++;
                }
                int end = t;
                ASTNode Rnode;
                Rnode.type = NodeType::Return;
                Rnode.fromFile = peak(start).file;
                // threat the following as expression like we can do:
                // return x+1;
                Result rst = parseExpr(tokens, start, end);
                TEST(rst);
                Rnode.children.push_back(rst.node);
                node->children.push_back(Rnode);
            }
            t++;
        } else if (tk.type == tokenFormat::t_identifier) {  // a variable assignment or calling a function possible
            if (t + 1 >= end) {
                std::cerr << tk.file << ":" << tk.line << ": error: unexpected end after identifier '" << tk.str << "'\n";
                return 1;
            }
            tokenFormat tf = peak(t + 1).type;
            // if the next token is '=' which means a var assignment
            if (tf == tokenFormat::t_assign) {
                // a = b
                ASTNode Rnode;
                Rnode.type = NodeType::Assign;
                Rnode.name = tk.str;
                Rnode.fromFile = peak(t+1).file;
                int start = t+2;
                while (t < tokens->size() && peak(t).type!=tokenFormat::t_semi) {
                    t++;
                }
                int end = t;
                // parse the body after '=' and be4 ';' as expression
                Result rst = parseExpr(tokens, start, end);
                TEST(rst);
                Rnode.children.push_back(rst.node);
                node->children.push_back(Rnode);
            }
            // if it is like '[' an array
            else if (tf == tokenFormat::t_lbracket){

                t+=2;;
                int idxStart = t;
                int bracketDepth = 1;
                while (t < end && bracketDepth > 0) {
                    if (peak(t).type == tokenFormat::t_lbracket) bracketDepth++;
                    else if (peak(t).type == tokenFormat::t_rbracket) bracketDepth--;
                    if (bracketDepth > 0) t++;
                }
                if (bracketDepth != 0) {
                    std::cerr << tk.file << ":" << tk.line << ": error: unclosed '['\n";
                    return 1;
                }
                int idxEnd = t;

                if (t + 1 >= end || peak(t + 1).type != tokenFormat::t_assign) {
                    std::cerr << peak(t).file << ":" << peak(t).line << ": error: expected '=' after ']'\n";
                    return 1;
                }
                t += 2;
                int valStart = t;

                // search for ';'
                while (t < end && peak(t).type != tokenFormat::t_semi) {
                    t++;
                }
                if (t >= end) {
                    std::cerr << tk.file << ":" << tk.line << ": error: missing ';'\n";
                    return 1;
                }

                Result idxRst = parseExpr(tokens, idxStart, idxEnd);
                TEST(idxRst);
                Result valRst = parseExpr(tokens, valStart, t);
                TEST(valRst);

                ASTNode Rnode;
                Rnode.type = NodeType::Assign;
                Rnode.name = tk.str;
                Rnode.fromFile = tk.file;
                Rnode.children.push_back(idxRst.node);
                Rnode.children.push_back(valRst.node);
                node->children.push_back(Rnode);

            }
            // if the next token is a '(' which means a function calling
            else if (tf == tokenFormat::t_lparen) {
                // summon a function calling node
                ASTNode Rnode;
                Rnode.type = NodeType::Call;
                Rnode.name = tk.str;
                Rnode.fromFile = peak(t+1).file;

                // parse the parameters
                // it is possible to do fn(x+2, x+3-(x/2)); smt like this
                // so need to be carefull about the paren
                t += 2;
                if (t < end && peak(t).type != tokenFormat::t_rparen) {
                    int startParam = t;
                    std::vector<int> inter;
                    int parenDepth = 0;

                    while (t < end && !(parenDepth == 0 && peak(t).type == tokenFormat::t_rparen)) {
                        if (peak(t).type == tokenFormat::t_lparen) parenDepth++;
                        else if (peak(t).type == tokenFormat::t_rparen) parenDepth--;
                        else if (parenDepth == 0 && peak(t).type == tokenFormat::t_comma) {
                            inter.push_back(t);
                        }
                        t++;
                    }
                    inter.push_back(t);

                    // parse each parameters.
                    for (int itr = 0; itr < inter.size(); itr++) {
                        Result rst = parseExpr(tokens, startParam, inter[itr]);
                        TEST(rst);
                        Rnode.children.push_back(rst.node);
                        startParam = inter[itr] + 1;
                    }
                }

                // seach for the semicolon.
                while (t < end && peak(t).type != tokenFormat::t_semi) {
                    t++;
                }
                if (t >= end) {
                    std::cerr << peak(t).file << ":" << peak(t).line << ": error: " << "Error: missing ';' for statement starting at line " << peak(t).line << "\n";
                    return 1;
                }
                node->children.push_back(Rnode);
            } else if(tf == tokenFormat::t_inc || tf==tokenFormat::t_dec) { // for i++ and i--
                // for increment like i++ become i = i + 1;
                if (t + 2 >= end || peak(t + 2).type != tokenFormat::t_semi) {
                    std::cerr << tk.file << ":" << tk.line << ": error: '++'/'--' is only supported as a standalone statement\n";
                    return 1;
                }
                // below is the structure of [var] = [var] + 1
                // variable
                ASTNode assignNode;
                assignNode.type = NodeType::Assign;
                assignNode.name = tk.str;
                assignNode.fromFile = tk.file;

                // binary operation
                ASTNode binNode;
                binNode.type = NodeType::BinaryOp;
                binNode.op = (tf == tokenFormat::t_inc) ? tokenFormat::t_add : tokenFormat::t_sub;
                binNode.fromFile = peak(t + 1).file;

                // variable again
                ASTNode varNode;
                varNode.type = NodeType::Variable;
                varNode.name = tk.str;
                varNode.fromFile = tk.file;

                // the 1 at the last
                ASTNode oneNode;
                oneNode.type = NodeType::Number;
                oneNode.value = 1;
                oneNode.fromFile = peak(t + 1).file;

                binNode.children.push_back(varNode);
                binNode.children.push_back(oneNode);
                assignNode.children.push_back(binNode);

                node->children.push_back(assignNode);
                t += 2;
                // stop at the ';'
            }else if (tf == tokenFormat::t_addassign || tf == tokenFormat::t_subassign ||
                     tf == tokenFormat::t_mulassign || tf == tokenFormat::t_divassign) {
                // for complex assignment like i += 1 become i = i + 1
                int startExpr = t + 2;
                while (t < end && peak(t).type != tokenFormat::t_semi) {
                    t++;
                }
                if (t >= end) {
                    std::cerr << tk.file << ":" << tk.line << ": error: missing ';' in compound assignment\n";
                    return 1;
                }

                Result rhs = parseExpr(tokens, startExpr, t);
                TEST(rhs);

                // assign the variable
                ASTNode assignNode;
                assignNode.type = NodeType::Assign;
                assignNode.name = tk.str;
                assignNode.fromFile = tk.file;

                // binary operation + - * /
                ASTNode binNode;
                binNode.type = NodeType::BinaryOp;
                binNode.fromFile = peak(startExpr - 1).file;
                if (tf == tokenFormat::t_addassign) binNode.op = tokenFormat::t_add;
                else if (tf == tokenFormat::t_subassign) binNode.op = tokenFormat::t_sub;
                else if (tf == tokenFormat::t_mulassign) binNode.op = tokenFormat::t_mul;
                else binNode.op = tokenFormat::t_div;

                // the variable
                ASTNode varNode;
                varNode.type = NodeType::Variable;
                varNode.name = tk.str;
                varNode.fromFile = tk.file;

                binNode.children.push_back(varNode);
                binNode.children.push_back(rhs.node);
                assignNode.children.push_back(binNode);

                node->children.push_back(assignNode);
            }
        } else if (tk.type == tokenFormat::t_if || tk.type == tokenFormat::t_while) {
            Result rst = parseIf(tokens, start, end, &t);
            TEST(rst);
            node->children.push_back(rst.node);
        }else {
            std::cerr << peak(t).file << ":" << peak(t).line << ": error: " << "invalid token: " << peak(t).str << "\n";
            return 1;
        }

    }

    // safely return :D
    return 0;
}




void printAST(const ASTNode& node, int depth) 
{
    // 每一层缩进 2 个空格
    std::string indent(depth * 2, ' ');
    std::cout << indent;

    switch (node.type) {
        case NodeType::Program:
            std::cout << "[Program]\n";
            break;
        case NodeType::Function:
            std::cout << "[Function] " << node.name << " (params: " << node.params.size() << ")\n";
            for (const auto& p : node.params) {
                std::cout << indent << "  (Param) " << p.name << "\n";
            }
            break;
        case NodeType::VarDecl:
            std::cout << "[VarDecl] " << node.name;
            if (node.value > 0) std::cout << "[" << node.value << "]";
            std::cout << "\n";
            break;
        case NodeType::BinaryOp:
            std::cout << "[BinaryOp] op=" << static_cast<int>(node.op) << "\n";
            break;
        case NodeType::UnaryOp:
            std::cout << "[UnaryOp] op=" << static_cast<int>(node.op) << "\n";
            break;
        case NodeType::Number:
            std::cout << "[Number] " << node.value << "\n";
            break;
        case NodeType::Variable:
            std::cout << "[Variable] " << node.name << "\n";
            break;
        case NodeType::Return:
            std::cout << "[Return]\n";
            break;
        case NodeType::Assign:
            std::cout << "[Assign] " << node.name << "\n";
            break;
        case NodeType::Call:
            std::cout << "[Call] " << node.name << "\n";
            break;
        case NodeType::If:
            std::cout << "[If]\n";
            for (const auto& cond : node.params) {
                std::cout << indent << "  (Cond)\n";
                printAST(cond, depth + 2);
            }
            break;
        case NodeType::While:
            std::cout << "[While]\n";
            for (const auto& cond : node.params) {
                std::cout << indent << "  (Cond)\n";
                printAST(cond, depth + 2);
            }
            break;
        case NodeType::Else:
            std::cout << "[Else]\n";
            break;
        default:
            std::cout << "[OtherNode]\n";
            break;
    }

    // 递归打印所有子节点，深度 + 1
    for (const auto& child : node.children) {
        printAST(child, depth + 1);
    }
}