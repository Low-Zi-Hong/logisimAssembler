#pragma once
#include <iostream>
#include <fstream>
#include <string.h>
#include <vector>

struct file{
  std::vector<std::string> lines;
  std::vector<std::string> fileName;

  void print() {
    for (std::string line : lines) {
      std::cout << line << "\n";
    }
  }

};

int loadFile(std::vector<std::string> fileName,file* rawFile);
int cleanFile(file* rawFile);
bool saveAsmToFile(const std::string& outPath, const std::vector<std::string>& asmLines) ;