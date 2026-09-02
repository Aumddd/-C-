"""SysY-C 子集编译器 · 回归测试

对 examples/ 下所有示例执行编译并做结构断言 + 快照比对。

用法：
    python scripts/regression.py            # 校验（与 tests/snapshots 快照比对）
    python scripts/regression.py --update   # 刷新快照（首次或确认变更时）
"""
import argparse
import pathlib
import sys

from run_compiler import compile_source, ROOT

EXAMPLES_DIR = ROOT / "examples"
SNAP_DIR = ROOT / "tests" / "snapshots"


def main() -> int:
    parser = argparse.ArgumentParser(description="编译器回归测试")
    parser.add_argument("--update", action="store_true", help="刷新快照")
    parser.add_argument("--exe", default=None, help="编译器可执行文件路径")
    args = parser.parse_args()

    SNAP_DIR.mkdir(parents=True, exist_ok=True)
    sources = sorted(EXAMPLES_DIR.glob("*.sy"))
    if not sources:
        print("[ERROR] examples/ 下没有 .sy 文件")
        return 1

    failed = 0
    for src in sources:
        ok = True
        try:
            result = compile_source(str(src), args.exe)
        except Exception as exc:  # noqa: BLE001
            print(f"[FAIL] {src.name}: 运行异常 -> {exc}")
            failed += 1
            continue

        checks = [
            ("退出码为 0", result["exit"] == 0),
            (".text 段存在", ".text" in result["mips"]),
            ("main 标号存在", "main:" in result["mips"]),
            ("语法成分非空", bool(result["output"].strip())),
        ]
        for name, cond in checks:
            if not cond:
                print(f"[FAIL] {src.name}: {name}")
                ok = False

        snapshot = SNAP_DIR / f"{src.stem}.mips"
        if args.update:
            snapshot.write_text(result["mips"], encoding="utf-8")
            print(f"[SNAP] {src.name} 快照已写入 -> {snapshot.relative_to(ROOT)}")
        elif snapshot.exists():
            if snapshot.read_text(encoding="utf-8") != result["mips"]:
                print(f"[FAIL] {src.name}: 生成的 MIPS 与快照不一致（确认变更请用 --update）")
                ok = False
            elif ok:
                print(f"[PASS] {src.name}: 与快照一致")
        elif ok:
            print(f"[SKIP] {src.name}: 无快照，可运行 --update 生成")

        if not ok:
            failed += 1

    print(f"\n共 {len(sources)} 个示例，失败 {failed} 个")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
