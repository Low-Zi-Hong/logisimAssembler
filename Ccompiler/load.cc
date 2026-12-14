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
      rawFile->fileName.push_back(file);
    }
  }
  return 0;
}

int cleanFile(file* rawFile){
  std::vector<std::string> cleaned;
  for (std::string& currentLine : rawFile->lines) {
    // 1. 去掉分号及之后的注释
    size_t pos = currentLine.find("//");
    if (pos != std::string::npos) {
      currentLine.erase(pos);
    }

    size_t end = currentLine.find_last_not_of(" \t\n\r\f\v");
    cleaned.push_back(currentLine.substr(0, end+1));
  }

  rawFile->lines = std::move(cleaned);
  return 0;
};

bool saveAsmToFile(const std::string& outPath, const std::vector<std::string>& asmLines) {
    std::ofstream outFile(outPath);
    if (!outFile.is_open()) {
        std::cerr << "Error: Cannot open output file '" << outPath << "'\n";
        return false;
    }

    for (const auto& line : asmLines) {
        if (line.empty()) continue;
        // 标签顶格写，普通指令缩进 4 格，方便阅读和排查行号
        if (line.back() == ':') {
            outFile << line << "\n";
        } else {
            outFile << "    " << line << "\n";
        }
    }

    outFile.close();
    return true;
}