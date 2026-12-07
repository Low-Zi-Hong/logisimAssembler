#include "load.h"
#include <string>

int loadFile(std::vector<std::string> fileName, file* rawFile) {
  rawFile->lines.clear();
  for (auto file : fileName) {
    std::ifstream inFile(file);
    if (!inFile.is_open()) {
      std::cerr << "Error: cannot open file " << file << "\n";
      return 1;
    }

    std::string line;
    while (std::getline(inFile, line)) {
      rawFile->lines.push_back(line);
    }
  }
  return 0;
}

int cleanFile(file* rawFile) {
  std::vector<std::string> cleaned;
  for (std::string& currentLine : rawFile->lines) {
    // 1. 去掉分号及之后的注释
    size_t pos = currentLine.find(';');
    if (pos != std::string::npos) {
      currentLine.erase(pos);
    }

    // 2. 去掉首尾空白（若全为空白则直接跳过）
    size_t first = currentLine.find_first_not_of(" \t\n\r\f\v");
    if (first == std::string::npos) {
      continue;
    }
    size_t end = currentLine.find_last_not_of(" \t\n\r\f\v");
    cleaned.push_back(currentLine.substr(first, end - first + 1));
  }

  rawFile->lines = std::move(cleaned);
  return 0;
}