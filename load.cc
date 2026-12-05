#include "load.h"
#include <string>

int loadFile(std::string fileName,file* rawFile) {

  std::ifstream inFile(fileName);
  if(!inFile.is_open()) {
    std::cerr << "Error: cannot open file " << fileName ;
    return 1; 
  }

  std::string line;
  while (std::getline(inFile, line)) {
    rawFile->lines.push_back(line);
  }

  return 0;
}

// This will clean up the command line
int cleanFile(file* rawFile) {
  for (int i = 0; i < (rawFile->lines).size(); i++) { // for each line
    std::string *currentLine = &(rawFile->lines)[i];
    
    
    // find the string ";"
    size_t pos = currentLine->find(';');
    if (pos != std::string::npos) {
        currentLine->erase(currentLine->begin() + pos, currentLine->end());
    }

    //clear empty spcae
    size_t first = currentLine->find_first_not_of(" \t\n\r\f\v");
    if (first != std::string::npos) {
      currentLine->erase(0, first);
    }
    size_t end = currentLine->find_last_not_of(" \t\n\r\f\v");
    if (end != std::string::npos) {
        currentLine->erase(currentLine->begin() + end +1, currentLine->end());
    }



    // remove empty lines
    if(currentLine->length() <= 0) {
      (rawFile->lines).erase((rawFile->lines).begin() + i);
      i--;
    }

  }

  return 0;
}