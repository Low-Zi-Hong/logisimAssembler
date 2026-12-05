#include "writeFile.h"
#include <iomanip>

int writeFile(std::vector<uint32_t> * machineCode, std::string outputFile){

    std::ofstream outFile(outputFile);
    outFile << "v3.0 raw\n";

    for (uint32_t code : *machineCode) {
        outFile << std::hex << std::setw(8) << std::setfill('0') << code << "\n";
    }
    outFile.close();
    return 0;
};