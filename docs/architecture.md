# 编译器架构与设计文档

## 1. 总览

```mermaid
flowchart LR
    S[testfile.txt<br/>SysY 子集源码] --> L[Lexer<br/>手写词法扫描]
    L --> T[Token 流]
    T --> P[Parser<br/>递归下降语法分析]
    P --> IR[四元式 Quat 序列]
    P --> ST[符号表 SymbolTable<br/>int 按 4 字节栈偏移分配]
    P --> O[output.txt<br/>语法成分输出]
    IR --> G[MipsGenerator]
    ST --> G
    G --> M[mips.txt<br/>MIPS 汇编]
    M --> R[QtSPIM / MARS 运行]
```

## 2. 模块与文件

| 文件 | 职责 |
|------|------|
| `Common.h` | 基础定义：`TokenType`、`Token`、`Op`、四元式 `Quat` |
| `Lexer.h/.cpp` | 词法分析：关键字/标识符/整数/字符串/运算符，跳过空白与注释 |
| `Parser.h/.cpp` | 递归下降语法分析：输出语法成分 + 生成四元式 + 维护符号表 |
| `SymbolTable.h` | 符号表：变量名 → 栈偏移（每个 int 4 字节，向下增长） |
| `MipsGenerator.h/.cpp` | 中间代码后端：遍历四元式翻译为 MIPS |
| `Compiler.cpp` | 主流程：读源文件 → Lexer → Parser → MipsGenerator |

## 3. 关键数据结构

### Token

```cpp
enum TokenType { IDENFR, INTCON, STRCON, MAINTK, CONSTTK, /* ... */ };
struct Token { TokenType type; std::string value; int line; };
```

### 四元式（中间代码）

```cpp
enum Op {
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,   // 算术
    OP_ASSIGN, OP_GETINT, OP_PRINT_STR, OP_PRINT_INT,  // 赋值 / IO
    OP_LABEL, OP_GOTO, OP_RET                 // 控制流（预留）
};
struct Quat { Op op; std::string res, arg1, arg2; };
```

> `OP_LABEL / OP_GOTO` 已定义，为后续实现 `if / while` 留好接口。

### 符号表与栈分配

- 符号表：`std::map<std::string, Symbol>`，`Symbol{name, offset}`；
- 每个 `int` 分配 4 字节，`currentOffset` 从 0 向下递减（`offset -= 4`）；
- 生成 MIPS 时以 `$fp` 为基址：`sw $t0, offset($fp)`；
- 临时变量（`newTemp()` 产生）同样入栈，确保表达式求值有确定的存储位置。

## 4. 表达式优先级（递归下降天然实现）

```
Exp    → AddExp
AddExp → MulExp (('+'|'-') MulExp)*
MulExp → UnaryExp (('*'|'/'|'%') UnaryExp)*
UnaryExp → ('+'|'-'|'!') UnaryExp | PrimaryExp
PrimaryExp → '(' Exp ')' | Number | LVal
```

每一层返回“结果所在变量/临时量”的名字，并在此前把运算发射为一条四元式。

## 5. I/O 与目标代码生成

| SysY 语句 | MIPS 翻译 |
|-----------|-----------|
| `printf("str")` | `.data` 定义 `str_x: .asciiz "str"`；`li $v0,4; la $a0,str_x; syscall` |
| `printf("%d", e)` | 求值 e 到 `$a0`；`li $v0,1; syscall` |
| `a = getint()` | `li $v0,5; syscall; sw $v0, offset($fp)` |
| `return` | `li $v0,10; syscall`（当前仅 main，视为程序退出） |

## 6. 已知限制与演进路线

1. **控制流**：Token 已含 `IFTK/WHILETK/ELSETK`，IR 已含 `OP_LABEL/OP_GOTO`，Parser 头文件声明了 `parseCond/LOrExp/...` ——下一步实现短路求值（`temp = a || b` 用跳转翻译）与 Label 回填。
2. **数组**：目前声明阶段能识别 `[`，需要补充“符号表记录数组基址与维度 → 下标寻址（`sll + addu`）” 的逻辑。
3. **函数调用**：需要 `jal`/`jr $ra`、活动记录（保存/恢复 `$ra`、参数按栈传递）。
4. **健壮性**：`peek()` 越界返回伪 token，但 `consume()` 未做越界保护——后续补充语法错误定位与恢复。
