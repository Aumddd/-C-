# SysY-C 子集 → MIPS 编译器

> 从零手写「词法分析 → 语法分析 → 四元式中间代码 → MIPS 目标代码」的 C 子集编译器（C++）。课程实验的强化版个人项目，全部代码原创。

![C++](https://img.shields.io/badge/C%2B%2B-11-00599C)
![Windows/VS](https://img.shields.io/badge/Build-MSVC%20Visual%20Studio-blue)

## 🧭 项目定位

本项目面向类 **SysY 语言的子集**，实现一条可运行的编译链路，最终产物为可在 QtSPIM / MARS 模拟器中直接运行的 MIPS 汇编。

```
SysY-C 子集源码 ──► 词法分析 ──► 递归下降语法分析 ──► 四元式 IR + 符号表 ──► MIPS 汇编
```

## ✅ 已支持语法子集

- 全局/局部 `int`、`const int` 变量声明与初始化
- 单个 `main` 函数（`int main() { ... }`）
- 赋值语句、`return` 语句、`printf("...")` / `printf("%d", 表达式)`
- 表达式：`+ - * / %`、一元正负号、括号、运算符优先级
- `//` 与 `/* */` 注释

## 🚧 已知限制（Roadmap）

| 限制 | 说明 |
|------|------|
| 控制流 | `if / else / while` 尚未实现（Token 与 IR 的 `OP_LABEL/OP_GOTO` 已预留） |
| 数组 | 仅声明可识别到 `[`，赋值与下标访问未实现 |
| 函数调用 | 仅 `main`；多函数与栈帧调用未实现 |
| 错误处理 | 无异常恢复，非法输入可能越界（`consume()` 未做边界校验） |

> 目标：逐步补齐控制流（短路求值 + Label 回填）→ 一维数组 → 函数调用栈帧，最终对齐标准 SysY 文法。

## 🗂 目录结构

```
.
├── Project Lexcial Analyzer/     # Visual Studio 工程（源码 + .sln）
│   ├── Common.h                  # Token 类型 / Token / Op / 四元式 Quat
│   ├── Lexer.h / Lexer.cpp       # 词法分析器（手写扫描 + 注释/字符串处理）
│   ├── Parser.h / Parser.cpp     # 递归下降语法分析 + 四元式生成 + 符号表
│   ├── MipsGenerator.h/.cpp      # 四元式 → MIPS 汇编
│   ├── Compiler.cpp              # 主流程驱动
│   └── testfile.txt / output.txt / mips.txt   # 本地调试输入输出
├── examples/                     # 可编译示例（*.sy）
├── scripts/
│   ├── run_compiler.py           # 一键对指定 .sy 编译并输出 MIPS
│   └── regression.py             # 回归测试（结构断言 + 快照比对）
├── tests/snapshots/              # 回归快照（示例生成的 MIPS）
└── README.md
```

## 🔨 构建与运行

### 1. 构建（Visual Studio）
用 Visual Studio 打开 `Project Lexcial Analyzer/Project Lexcial Analyzer.sln`，选择 **x64 / Debug** 编译。
产物：`Project Lexcial Analyzer/x64/Debug/Project Lexcial Analyzer.exe`

### 2. 编译一个 SysY 程序

```bash
# 一键编译 examples/hello.sy 并查看生成的 MIPS
python scripts/run_compiler.py examples/hello.sy

# 也可手动：把 .sy 复制为工作目录下的 testfile.txt，然后运行 exe，
# 会在当前目录生成 output.txt（语法成分）与 mips.txt（MIPS 汇编）
```

### 3. 回归测试

```bash
python scripts/regression.py            # 跑示例 + 与快照比对
python scripts/regression.py --update   # 首次/有变更时刷新快照
```

## 🔬 编译链路各阶段产物

以 `examples/hello.sy` 为例：

| 阶段 | 产物 |
|------|------|
| 词法分析 | Token 流（关键字/标识符/常量/运算符） |
| 语法分析 | `output.txt`：逐 Token 类型 + 语法成分（`<CompUnit>` 等），同时生成四元式 |
| 中间代码 | 四元式序列：`(OP_ADD, temp_1, a, b)` 形式 |
| 代码生成 | `mips.txt`：`.data` 字符串常量 + `.text` 指令，QtSPIM 可直接运行 |

## 📄 设计要点

- **Lexer**：手写状态扫描，支持双字符运算符（`&& || <= >= == !=`）与两种注释；
- **Parser**：按文法分层处理表达式优先级（`AddExp → MulExp → UnaryExp → PrimaryExp`），天然解决运算符优先级与括号；
- **符号表**：`std::map<std::string, Symbol>`，每个 `int` 在栈帧（`$fp` 基址）上分配 4 字节，临时变量同样入栈；
- **中间代码**：`Quat{op, res, arg1, arg2}` 四元式，`MipsGenerator` 逐条翻译为 MIPS；
- **I/O**：`printf` 拆分为 `li $v0,4/1 + syscall`，`getint` 用 `li $v0,5 + syscall`。

## 📄 License

[MIT](LICENSE)

