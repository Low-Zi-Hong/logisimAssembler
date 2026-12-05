#pragma once
#include <fstream>
#include <iostream>
#include <vector>
#include <cstdint>

int writeFile(std::vector<uint32_t> * machineCode, std::string outputFile);