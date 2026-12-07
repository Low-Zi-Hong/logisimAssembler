#include <iostream>
#include <vector>

#include "load.h"
#include "parse.h"
#include "encoder.h"
#include "writeFile.h"

#define TEST(x) if (x) {std::cerr<< "program terminated due to error"; return 1;}
#define DEBUG

// compile
//  g++ -std=c++11 -static assembler/main.cc assembler/load.cc assembler/parse.cc assembler/encoder.cc assembler/writeFile.cc -o assembler.exe 
// ./assembler.exe test.asm output.txt

int main(int argc, char *argv[]) {
  if (argc < 2){
    std::cout << "pls provide target file.";
    return 1;
  }

  int numOfFile = argc - 1;
  std::vector<std::string> fileNames;  // get the file name from argument
  for (int i =0; i < numOfFile; i++) fileNames.push_back(argv[i+1]);
  file rawFile;

  // Load asm file to file struct
  TEST(loadFile(fileNames,&rawFile));

  TEST(cleanFile(&rawFile));
  #ifdef DEBUG
  rawFile.print();
  #endif

  std::vector<Instruction> instructionList;
  int pc;

  TEST(parseInstruction(&rawFile, &instructionList, &pc));
  
  std::vector<uint32_t> machineCode;
  
  TEST(encode(&instructionList, &machineCode, pc));
  
  #ifdef DEBUG

  for (Instruction ins: instructionList) {
    ins.print();
  }
  
  for (uint32_t code : machineCode)
    std::cout << std::hex << code << "\n";

  #endif

  std::string outputFile;
  //if (argc > 2) 
  //  outputFile = argv[2];
  //else {
  outputFile = fileNames[0].substr(0, fileNames[0].length() - 3) + "txt";
  //}

  TEST(writeFile(&machineCode, outputFile));

  std::cout << "Program exits without error :D";

  return 0;
}