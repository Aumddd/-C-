"""SysY-C 子集编译器 · 一键运行脚本

用法：
    python scripts/run_compiler.py examples/hello.sy
    python scripts/run_compiler.py examples/hello.sy --exe <compiler.exe>
"""
import argparse
import pathlib
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
DEFAULT_EXE = ROOT / "Project Lexcial Analyzer" / "x64" / "Debug" / "Project Lexcial Analyzer.exe"


def compile_source(source: str, exe: str | None = None) -> dict:
    """编译单个 .sy 源文件，返回产物（output.txt / mips.txt）。

    编译器从工作目录读取固定文件名 testfile.txt，因此脚本在临时目录中运行。
    """
    src = pathlib.Path(source)
    if not src.exists():
        raise FileNotFoundError(f"源文件不存在: {src}")

    exe_path = pathlib.Path(exe) if exe else DEFAULT_EXE
    if not exe_path.exists():
        raise FileNotFoundError(
            f"编译器可执行文件不存在: {exe_path}\n"
            "请先用 Visual Studio 打开 Project Lexcial Analyzer.sln，"
            "以 x64 / Debug 配置编译一次。"
        )

    work = pathlib.Path(tempfile.mkdtemp(prefix="sysyc_"))
    shutil.copyfile(src, work / "testfile.txt")
    proc = subprocess.run(
        [str(exe_path)], cwd=str(work), capture_output=True, text=True, timeout=60
    )

    def read(name: str) -> str:
        p = work / name
        return p.read_text(encoding="utf-8", errors="replace") if p.exists() else ""

    return {
        "exit": proc.returncode,
        "stdout": proc.stdout,
        "stderr": proc.stderr,
        "output": read("output.txt"),
        "mips": read("mips.txt"),
        "workdir": str(work),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description="对单个 .sy 源文件运行编译器")
    parser.add_argument("source", help="SysY 子集源文件路径")
    parser.add_argument("--exe", default=None, help="编译器可执行文件路径（默认使用 x64/Debug 产物）")
    args = parser.parse_args()

    result = compile_source(args.source, args.exe)
    print("exit code :", result["exit"])
    print("\n--- output.txt（语法成分输出）---")
    print(result["output"] or "(空)")
    print("\n--- mips.txt（MIPS 汇编）---")
    print(result["mips"] or "(空)")
    return 0 if result["exit"] == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
