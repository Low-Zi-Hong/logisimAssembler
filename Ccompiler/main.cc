#include <iostream>
#include <vector>
#include <string>

#include "load.h"
#include "lexer.h"
#include "parser.h"
#include "codegen.h"

#define TEST(x) if (x) {std::cerr<< "program terminated due to error"; return 1;}
#define DEBUG

// compile
//  g++ -std=c++11 -static Ccompiler/main.cc Ccompiler/lexer.cc Ccompiler/load.cc Ccompiler/parser.cc Ccompiler/codegen.cc -o compiler.exe 
// ./compiler.exe test.c

int main(int argc, char *argv[]) {
    if (argc <= 1) {
        std::cout << "Pls input atleast one input file to compile";
        return 1;
    }
    std::vector<std::string> files;
    for (int i = 1; i < argc; i++) files.push_back(argv[i]);

    file rawFile;

    TEST(loadFile(files,&rawFile));

    TEST(cleanFile(&rawFile));
    rawFile.print();

    // lexer
    std::vector<Token> tokens;

    TEST(lex(&rawFile, &tokens));

    for (auto line : tokens) {
        std:: cout << line.str << "\n";
    }


    // parser

    ASTNode program;
    program.type = NodeType::Program;
    program.name = "Program";
    TEST(parse(&tokens, 0, tokens.size(), &program));

    printAST(program);

    // symbol table

    // codegen
    std::vector<std::string> output;
    CodeGen code;
    code.generate(program, output);

    saveAsmToFile("output.asm",output);

    std::cout << "Program exit withou error :D";
    return 0;

}