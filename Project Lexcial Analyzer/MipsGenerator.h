#ifndef MIPSGENERATOR_H
#define MIPSGENERATOR_H

#include "Parser.h"
#include <vector>
#include <string>

class MipsGenerator {
public:
    static void generate(std::vector<Quat>& quats,
        std::map<std::string, Symbol>& symTable,
        std::ofstream& out);
};

#endif