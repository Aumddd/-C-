#include "MipsGenerator.h"
#include <cctype>

void MipsGenerator::generate(std::vector<Quat>& quats, std::map<std::string, Symbol>& symTable, std::ofstream& out) {
    out << ".data\n";
    std::map<std::string, std::string> strLabels;
    int strCount = 0;
    for (auto& q : quats) {
        if (q.op == OP_PRINT_STR && strLabels.find(q.arg1) == strLabels.end()) {
            std::string label = "str_" + std::to_string(strCount++);
            strLabels[q.arg1] = label;
            out << "  " << label << ": .asciiz " << q.arg1 << "\n";
        }
    }

    out << "\n.text\n.globl main\nmain:\n";
    out << "  move $fp, $sp\n"; // 使用 fp 记录基址
    out << "  addiu $sp, $sp, -4000\n"; // 预留大空间

    for (auto& q : quats) {
        auto load = [&](std::string reg, std::string val) {
            if (val.empty()) return;
            if (isdigit(val[0]) || (val[0] == '-' && isdigit(val[1]))) {
                out << "  li " << reg << ", " << val << "\n";
            }
            else {
                out << "  lw " << reg << ", " << symTable[val].offset << "($fp)\n";
            }
            };

        switch (q.op) {
        case OP_ADD: load("$t0", q.arg1); load("$t1", q.arg2); out << "  add $t2, $t0, $t1\n  sw $t2, " << symTable[q.res].offset << "($fp)\n"; break;
        case OP_SUB: load("$t0", q.arg1); load("$t1", q.arg2); out << "  sub $t2, $t0, $t1\n  sw $t2, " << symTable[q.res].offset << "($fp)\n"; break;
        case OP_MUL: load("$t0", q.arg1); load("$t1", q.arg2); out << "  mul $t2, $t0, $t1\n  sw $t2, " << symTable[q.res].offset << "($fp)\n"; break;
        case OP_DIV: load("$t0", q.arg1); load("$t1", q.arg2); out << "  div $t0, $t1\n  mflo $t2\n  sw $t2, " << symTable[q.res].offset << "($fp)\n"; break;
        case OP_MOD: load("$t0", q.arg1); load("$t1", q.arg2); out << "  div $t0, $t1\n  mfhi $t2\n  sw $t2, " << symTable[q.res].offset << "($fp)\n"; break;
        case OP_ASSIGN: load("$t0", q.arg1); out << "  sw $t0, " << symTable[q.res].offset << "($fp)\n"; break;
        case OP_GETINT: out << "  li $v0, 5\n  syscall\n  sw $v0, " << symTable[q.res].offset << "($fp)\n"; break;
        case OP_PRINT_STR: out << "  li $v0, 4\n  la $a0, " << strLabels[q.arg1] << "\n  syscall\n"; break;
        case OP_PRINT_INT: load("$a0", q.arg1); out << "  li $v0, 1\n  syscall\n"; break;
        case OP_RET: out << "  li $v0, 10\n  syscall\n"; break; // 处理 RET 且解决警告
        case OP_LABEL: case OP_GOTO: break; // 处理所有枚举项，消除警告
        }
    }
    out << "  li $v0, 10\n  syscall\n";
}