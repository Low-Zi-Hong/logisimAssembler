#include "parse.h"

void cleanString(std::string* str) {
      //clear empty spcae
    size_t first = str->find_first_not_of(" \t\n\r\f\v");
    if (first != std::string::npos) {
      str->erase(0, first);
    }
    size_t end = str->find_last_not_of(" \t\n\r\f\v");
    if (end != std::string::npos) {
        str->erase(str->begin() + end +1, str->end());
    }
}

int extractOprand(std::vector<Instruction> * InstructionList, int * totalPC) {
  std::unordered_map<std::string, int> labelMap; 

  // Check main function:
  bool hasMain = false;
    for (const auto& inst : *InstructionList) {
      if (inst.code == Opcode::LABEL) {
        std::string lbl = inst.v_rand[0];
        std::transform(lbl.begin(), lbl.end(), lbl.begin(), ::toupper);
        if (lbl == "MAIN") {
          hasMain = true;
          break;
        }
      }
    }
    int pc = 0;
  /*  
  Instruction nop = ISA_TABLE.at("NOP");
  nop.address = 0;
  InstructionList->push_back(nop);
  nop.address = 1;
  InstructionList->push_back(nop);
  pc += 2;
  if (hasMain) {
    Instruction boot = ISA_TABLE.at("JMP");
    boot.address = pc++;
    boot.v_rand.push_back("MAIN");
    InstructionList->push_back(boot);    
  }
  */

  for (int i = 0; i < InstructionList->size(); i++) {
    Instruction inst = InstructionList->at(i);
    if (inst.address < 0) {
      if (inst.code == Opcode::LABEL) {
        std::string label = inst.v_rand[0];
        std::transform(label.begin(), label.end(), label.begin(), ::toupper);
        labelMap.insert({label, pc});
        InstructionList->erase(InstructionList->begin() + i);
        i--;
      }
      else {
        if (inst.code == Opcode::DIR_ORG) {
            pc = std::stoi(inst.v_rand[0], nullptr, 0);
            InstructionList->erase(InstructionList->begin() + i);
            i--;
        } else {
            InstructionList->at(i).address = pc;
            pc++;
        }
      }
    }
  }

  // debug
  //for (auto i : labelMap) {
  //  std::cout << i.first << " : " << i. second << "\n";
  //}

  for (int i = 0; i < InstructionList->size(); i++) {
    Instruction* inst = &(InstructionList->at(i));
    for (int o = 0; o < inst->v_rand.size(); o++) {
      std::string * Opr = &(inst->v_rand[o]);
      std::transform(Opr->begin(), Opr->end(), Opr->begin(), ::toupper);
      
      // search for label
      auto it = labelMap.find(*Opr);
      if (it != labelMap.end()) {
        *Opr =std::to_string(it->second);
      }

      // serach for reg
      auto it2 = REG_TABLE.find(*Opr);
      if (it2 != REG_TABLE.end()) {
        *Opr = std::to_string(static_cast<int>(it2->second));
      }


    }
  }
  *totalPC = pc;
  return 0;
}


// parse raw vector of string to opcode and oprand
int parseInstruction(file* rawFile, std::vector<Instruction> * InstructionList, int * pc) {

  std::vector<std::string>* lines = &(rawFile->lines);

  for (std::string line : *lines) {
    size_t spacePos = line.find(' ');
    std::string Opcode;
    std::string Oprand;
    if (spacePos != std::string::npos) {
        Opcode = line.substr(0,spacePos);
        Oprand = line.substr(spacePos +1, line.length());
        std::transform(Opcode.begin(), Opcode.end(), Opcode.begin(), ::toupper);
        std::transform(Oprand.begin(), Oprand.end(), Oprand.begin(), ::toupper);
    }
    else {
        Opcode = line;
    }
      
    Instruction inst;

    // process Opcode
    auto it = ISA_TABLE.find(Opcode);
    if (it == ISA_TABLE.end()) {

      // check if is label
      size_t semiPos = line.find(':');
      if ( semiPos != std::string::npos) {
        inst = ISA_TABLE.find("LABEL") -> second;
        Oprand = Opcode.substr(0, Opcode.length() - 1);
      } else {
        std::cerr << "Unknow instruction: " << Opcode << "\n";
        std::cout << line;
        return 1;
      }

    } else {
        inst = it -> second;
    }

    // process Oprand
    if (inst.expectedOprabds > 0) {
        size_t commaPos;
        commaPos = Oprand.find(',');
        while (commaPos != std::string::npos){
            std::string token = Oprand.substr(0, commaPos);
            cleanString(&token);
            inst.v_rand.push_back(token);
            Oprand.erase(0,commaPos + 1);
            commaPos = Oprand.find(',');
        }
        cleanString(&Oprand);
        inst.v_rand.push_back(Oprand);
    }
    

    InstructionList->push_back(inst);
    }

  extractOprand(InstructionList, pc);


  return 0;

}

