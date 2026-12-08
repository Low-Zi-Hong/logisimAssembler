#include "parser.h"

#define TEST(x) if (x.error) {std::cerr<< "parser terminated due to error"; return 1;}
#define TEST_RES(x) if (x.error) { return Result{ASTNode{}, true}; }
#define TEST_INT(x) if (x.error) { std::cerr << "parser terminated due to error\n"; return 1; }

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

Result parseExpr(std::vector<Token> * tokens, int start, int end)
{
    ASTNode node;
    if (start >= end) {
        std::cerr << "Error: empty expressopm\n";
        return Result{node, true};
    }

    int depth = 0;
    int minPrec = 999;
    int splitPos = -1;

    for (int i = start; i < end; i++) {
        tokenFormat t = peak(i).type;

        if(t == tokenFormat::t_lparen || t == tokenFormat::t_lbracket) {depth++; continue;}
        if(t == tokenFormat::t_rparen || t == tokenFormat::t_rbracket) {depth--; continue;}
        if (depth > 0) continue;

        if((t==tokenFormat::t_and||t==tokenFormat::t_sub || t == tokenFormat::t_mul) &&
            (i == start || !canPrecedebinaryOp(peak(i-1).type))) {
                continue;
        }
        
        int prec = getPrecedence(t);
        if (prec > 0 && prec <= minPrec) {
            minPrec = prec;
            splitPos = i;
        }
    }

    if (splitPos != -1) {
        node.type = NodeType::BinaryOp;
        node.op = peak(splitPos).type;

        Result leftRest = parseExpr(tokens, start, splitPos);
        Result rightRest = parseExpr(tokens, splitPos + 1, end);

        TEST_RES(leftRest);
        TEST_RES(rightRest);

        node.children.push_back(leftRest.node);
        node.children.push_back(rightRest.node);
        return Result{node,false};

    }

    // for lvl 11 and 12
    tokenFormat first = peak(start).type;

    if (first == tokenFormat::t_not || first == tokenFormat::t_sub ||
        first == tokenFormat::t_and || first == tokenFormat::t_mul) {
        node.type = NodeType::UnaryOp;
        node.op = first;

        Result operand = parseExpr(tokens, start + 1, end);
        TEST_RES(operand);

        node.children.push_back(operand.node);
        return Result{node, false};
    }

    if (first == tokenFormat::t_lparen && peak(end - 1).type == tokenFormat::t_rparen) {
        return parseExpr(tokens, start + 1, end - 1);
    }
    if (end - start == 1 && first == tokenFormat::t_number) {
        node.type = NodeType::Number;
        node.value = peak(start).value;
        return Result{node, false};
    }
    if (end - start == 1 && first == tokenFormat::t_identifier) {
        node.type = NodeType::Variable;
        node.name = peak(start).str;
        return Result{node, false};
    }

    std::cerr << "Syntax error in expression at line " << peak(start).line << "\n";
    return Result{node, true};
}


// parse chuck of token which delclear a var
Result parseVarDeclr(std::vector<Token> * tokens, int start, int end) {
    ASTNode node;
    node.type = NodeType::VarDecl;
    node.name = peak(start + 1).str;
    
    tokenFormat third = peak(start +2).type;

    // determine type
    if (peak(start).type == tokenFormat::t_int) {
        node.returnType = tokenFormat::t_int;
    }
    else {
        std::cerr << "cannot determine type of variable declearation which type:" << peak(start).str << " at line" << peak(start).line << " do not support in this version of c.";
        return Result{node, 1};
    }

    // check valid identifier
    if (peak(start +1).type != tokenFormat::t_identifier) {
        std::cerr << "cannot determine identifier of variable declearation which identifier:" << peak(start + 1).str << " at line" << peak(start).line << " do not support in this version of c.";
        return Result{node, 1};
    }
    
    // check assignment
    if (third == tokenFormat::t_semi){
        // no assignment occur
        return Result{node,0};
    }
    else if( third == tokenFormat::t_assign) {
        Result exprRest = parseExpr(tokens, start+3, end);
        TEST_RES(exprRest);

        node.children.push_back(exprRest.node);
        return Result{node, 0};
    }

    std::cerr << "Error: expected ';' or '=' at line " << peak(start).line << "\n";
    return Result{node, true};
}



int parse(std::vector<Token> * tokens, int start, int end, ASTNode* node) {
    // parseTopLevel
    for (int t = start; t < end; t++) {
        Token& tk = tokens->at(t);
        if (tk.type == tokenFormat::t_int || tk.type == tokenFormat::t_void) {
            // peak the 3rd token
            // if declear int x = 10; the 3rd token is =
            // if fn int x () {} the 3rd token is ()

            if (t + 2 < tokens->size() && (peak(t + 2).type == tokenFormat::t_assign || peak(t + 2).type == tokenFormat::t_semi)) {
                // then is a declaration format

                // find the end of statement which is ;
                int start = t++;
                while (t < tokens->size() && peak(t).type!=tokenFormat::t_semi) {
                    t++;
                }
                int end = t;
                Result rest = parseVarDeclr(tokens,start,end);
                TEST(rest);
                node->children.push_back(rest.node);
            }
            else if (t + 4 < tokens->size() && peak(t+1).type == tokenFormat::t_identifier && peak(t+2).type == tokenFormat::t_lparen) {
                // then is a fn
                ASTNode Fnode;
                Fnode.type = NodeType::Function;
                Fnode.name = peak(t+1).str;
                Fnode.returnType = peak(t).type;

                // for parameters
                t+=3;
                if (t < end && peak(t).type != tokenFormat::t_rparen) {
                    int startParam = t;
                    std::vector<int> inter;
                    while (t < tokens->size() && peak(t).type!=tokenFormat::t_rparen) {
                        if (peak(t).type == tokenFormat::t_comma) inter.push_back(t); 
                        t++;
                    }
                    inter.push_back(t); 
                    if (inter.size() > 0) {
                        for(int itr = 0; itr < inter.size(); itr++) {
                            int endParam = inter[itr];
                            if (endParam - startParam != 2 || peak(startParam).type != tokenFormat::t_int) {
                                std::cerr << "Error: invalid parameter at line " << peak(startParam).line << "\n";
                                return 1;
                            }
                            ASTNode pNode;
                            pNode.type = NodeType::VarDecl;
                            pNode.returnType = tokenFormat::t_int;
                            pNode.name = peak(startParam + 1).str;
                            Fnode.params.push_back(pNode);
                            startParam = endParam + 1;
                        }
                    }
                }
                t++;
                if (t >= end || peak(t).type != tokenFormat::t_lbrace) {
                    std::cerr << "Error: expected '{'\n";
                    return 1;
                }
                t++;

                // for body 
                int bodyStart = t;
                int braceDepth = 1;
                while (t < end && braceDepth > 0) {
                    if (peak(t).type == tokenFormat::t_lbrace) braceDepth++;
                    else if (peak(t).type == tokenFormat::t_rbrace) braceDepth--;
                    if (braceDepth > 0) t++;
                }
                int bodyEnd = t;
                parse(tokens, bodyStart, bodyEnd, &Fnode);
                node->children.push_back(Fnode);
            }
        }

    }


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
            std::cout << "[VarDecl] " << node.name << "\n";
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
        default:
            std::cout << "[OtherNode]\n";
            break;
    }

    // 递归打印所有子节点，深度 + 1
    for (const auto& child : node.children) {
        printAST(child, depth + 1);
    }
}