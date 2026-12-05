#include <iostream>
#include <vector>

#include "load.h"
#include "parse.h"
#include "encoder.h"
#include "writeFile.h"

#define TEST(x) if (x) return 1;

// compile
// g++ -std=c++11 -static main.cc load.cc parse.cc encoder.cc writeFile.cc -o compiler.exe
// ./compiler.exe test.asm output.txt

int main(int argc, char *argv[]) {
  if (argc < 2){
    std::cout << "pls provide target file.";
    return 1;
  }

  std::string fileName = argv[1];  // get the file name from argument
  file rawFile;

  // Load asm file to file struct
  TEST(loadFile(fileName,&rawFile));

  TEST(cleanFile(&rawFile));
  rawFile.print();

  std::vector<Instruction> instructionList;

  TEST(parseInstruction(&rawFile, &instructionList));
  
  std::vector<uint32_t> machineCode;
  for (Instruction ins: instructionList) {
    ins.print();
  }

  TEST(encode(&instructionList, &machineCode));

  for (uint32_t code : machineCode)
    std::cout << std::hex << code << "\n";

  std::string outputFile;
  if (argc > 2) 
    outputFile = argv[2];
  else {
    outputFile = fileName.substr(0, fileName.length() - 3) + "txt";
  }

  TEST(writeFile(&machineCode, outputFile));

  return 0;
}