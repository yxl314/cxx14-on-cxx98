#!/usr/bin/env python3
"""「先红后绿」破坏性验证最小机制（Phase 0 测试重写，task-45，细化 C）。

目标：证明测试**真的能抓住 bug**，而不是恒真/空跑。做法（最小可自动化版）：
  1. 基线：构建模块测试目标并运行，必须全绿；
  2. 对指定公开头文件的指定行注入一处语义改动（replace / flip-comparison /
     change-literal）；
  3. 重新构建模块测试目标并运行：**必须有测试 FAIL**（编译失败单独提示，
     因为编译失败不能证明断言有效）；
  4. 无论结果如何都还原头文件（try/finally + 还原校验），不留脏改动。

Phase 0 只交付这个可跑最小机制 + 1 个可跑示例（见 docs/test-spec.md「先红后绿」）；
完整变异测试框架（多点注入、自动挑选行、变异算子集合、mutation score）留到
Phase 1 首个模块任务按需扩展。

示例（本仓库骨架自带 oracle smoke 测试，覆盖 cxx14::is_same 契约）：
  cmake -S src -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build -j
  python3 src/tools/test_mutation_smoke.py --repo src --build-dir build \
      --module cxx14 \
      --file include/cxx14/type_traits/type_traits.hpp --line 731 \
      --kind replace --old 'is_same<T, U>' --new 'is_same<T, T>'
  # 期望输出：MUTATION KILLED（测试失败）→ PASS；若仍全绿则说明测试抓不住。

用法
  python3 src/tools/test_mutation_smoke.py --repo src --build-dir build \
      --module <模块> --file <公开头> --line N [--kind ...] [--old ...] [--new ...]
退出码：0 = 变异被测试杀死（PASS）；1 = 变异存活（测试无效）或过程错误；
        2 = 用法错误。
"""
from __future__ import print_function

import argparse
import os
import re
import subprocess
import sys

PUBLIC_MODULES = [
    "algorithm", "atomic", "bitset", "chrono", "concurrency", "container",
    "error", "functional", "iterator", "memory", "move", "smart_ptr", "tuple",
    "typeindex", "type_traits", "utility", "variadic", "cxx14",
]
TEST_NAME_RE = re.compile(r"Test\s+#\d+:\s+(\S+)")


def run(cmd, cwd=None, timeout=600):
    return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          universal_newlines=True, encoding="utf-8",
                          errors="replace", cwd=cwd, timeout=timeout)


def die(msg, code=2):
    print("test_mutation_smoke: ERROR: %s" % msg, file=sys.stderr)
    sys.exit(code)


def module_tests(build_dir, module):
    p = run(["ctest", "--test-dir", build_dir, "-N",
             "-L", "cxx14_module_%s" % module])
    names = TEST_NAME_RE.findall(p.stdout or "")
    return names


def build_targets(build_dir, targets):
    cmd = ["cmake", "--build", build_dir, "--target"] + list(targets)
    return run(cmd)


def run_tests(build_dir, module):
    args = ["ctest", "--test-dir", build_dir,
            "-L", "cxx14_module_%s" % module, "--output-on-failure",
            "--no-tests=error"]
    return run(args)


def mutate(text, lineno, kind, old, new):
    """在 text 的 lineno 行注入变异，返回 (新 text, 描述) 或抛 ValueError。"""
    lines = text.splitlines(True)
    if lineno < 1 or lineno > len(lines):
        raise ValueError("--line %d 越界（文件共 %d 行）" % (lineno, len(lines)))
    idx = lineno - 1
    src = lines[idx]
    if kind == "replace":
        if not old or not new:
            raise ValueError("--kind replace 需要 --old 与 --new")
        if old not in src:
            raise ValueError("第 %d 行不含 --old 文本 %r：%r" %
                             (lineno, old, src.strip()))
        lines[idx] = src.replace(old, new, 1)
        return "".join(lines), "replace %r -> %r" % (old, new)
    if kind == "flip-comparison":
        for a, b in (("==", "!="), ("!=", "=="), ("&&", "||"), ("||", "&&"),
                     ("<=", ">"), (">=", "<")):
            if a in src:
                lines[idx] = src.replace(a, b, 1)
                return "".join(lines), "flip %r -> %r" % (a, b)
        raise ValueError("第 %d 行不含可翻转的比较/逻辑运算：%r" %
                         (lineno, src.strip()))
    if kind == "change-literal":
        m = re.search(r'\b(\d+)\b', src)
        if m:
            val = int(m.group(1))
            repl = "0" if val != 0 else "1"
            lines[idx] = src[:m.start(1)] + repl + src[m.end(1):]
            return "".join(lines), "literal %s -> %s" % (val, repl)
        for a, b in (("true", "false"), ("false", "true")):
            if a in src:
                lines[idx] = src.replace(a, b, 1)
                return "".join(lines), "literal %r -> %r" % (a, b)
        raise ValueError("第 %d 行没有可替换的字面量：%r" % (lineno, src.strip()))
    raise ValueError("未知 --kind %s" % kind)


def main():
    ap = argparse.ArgumentParser(
        description="破坏性验证（先红后绿）最小机制（Phase 0，task-45）")
    ap.add_argument("--repo", default="src", help="项目 src 目录（默认 src）")
    ap.add_argument("--build-dir", required=True, help="已构建的测试构建目录")
    ap.add_argument("--module", required=True, choices=PUBLIC_MODULES,
                    help="被测模块（决定构建/运行哪些 CTest）")
    ap.add_argument("--file", required=True,
                    help="公开头文件（相对 --repo 或绝对路径，须在 include/cxx14/ 内）")
    ap.add_argument("--line", type=int, required=True, help="注入变异的行号（1 基）")
    ap.add_argument("--kind", choices=["replace", "flip-comparison",
                                       "change-literal"], default="replace")
    ap.add_argument("--old", default="", help="kind=replace 时的被替换文本")
    ap.add_argument("--new", default="", help="kind=replace 时的替换文本")
    ap.add_argument("--skip-baseline", action="store_true",
                    help="跳过基线全绿检查（不推荐）")
    ap.add_argument("--keep-mutated", action="store_true",
                    help="保留变异文件（调试用，默认必须还原）")
    args = ap.parse_args()

    repo = os.path.abspath(args.repo)
    build_dir = os.path.abspath(args.build_dir)
    if not os.path.isdir(build_dir):
        die("--build-dir 不存在：%s" % build_dir)
    header = args.file
    if not os.path.isabs(header):
        header = os.path.join(repo, header)
    header = os.path.abspath(header)
    include_root = os.path.join(repo, "include", "cxx14") + os.sep
    if not header.startswith(include_root):
        die("--file 必须是 include/cxx14/ 下的公开头（不在 detail/）：%s" % header)
    if "/detail/" in header.replace("\\", "/"):
        die("--file 不允许是 detail 私有实现（黑盒测试不应覆盖私有代码）：%s"
            % header)
    if not os.path.isfile(header):
        die("头文件不存在：%s" % header)

    tests = module_tests(build_dir, args.module)
    if not tests:
        die("构建目录里没有 cxx14_module_%s 标签的测试；先 configure/build，"
            "并确认该模块已有测试目标（Phase 0 骨架只有 cxx14 模块有示例）"
            % args.module)

    orig = open(header, encoding="utf-8", errors="surrogateescape").read()
    mutated = None
    try:
        # ---- 1) 基线必须全绿 ----
        if not args.skip_baseline:
            p = build_targets(build_dir, tests)
            if p.returncode != 0:
                die("基线构建失败，无法做破坏性验证：\n%s" % (p.stdout or "")[-1500:])
            p = run_tests(build_dir, args.module)
            if p.returncode != 0:
                die("基线测试未全绿（先修测试再验证测试有效性）：\n%s"
                    % (p.stdout or "")[-1500:])
            print("baseline: PASS（%d 个测试全绿）" % len(tests))

        # ---- 2) 注入变异 ----
        try:
            mutated, desc = mutate(orig, args.line, args.kind, args.old, args.new)
        except ValueError as e:
            die(str(e))
        if mutated == orig:
            die("变异未产生实际文本改动")
        with open(header, "w", encoding="utf-8", errors="surrogateescape") as f:
            f.write(mutated)
        print("mutation: %s:%d %s" % (os.path.relpath(header, repo),
                                      args.line, desc))

        # ---- 3) 重编译 + 运行，期望 FAIL ----
        p = build_targets(build_dir, tests)
        if p.returncode != 0:
            print("MUTATION KILLED-BY-BUILD（变异导致编译失败；能暴露缺陷，"
                  "但不如断言失败强）")
            return 0
        p = run_tests(build_dir, args.module)
        if p.returncode == 0:
            print("MUTATION SURVIVED（测试仍全绿 = 测试抓不住该行为）")
            print("  --> 不合格：请给该接口补契约测试（见 docs/test-spec.md）")
            return 1
        print("MUTATION KILLED（测试失败，证明断言有效）")
        for line in (p.stdout or "").splitlines():
            if "Failed" in line or "failed" in line or "FAILED" in line:
                print("  %s" % line.strip())
        return 0
    finally:
        # ---- 4) 必须还原 ----
        if mutated is not None and not args.keep_mutated:
            with open(header, "w", encoding="utf-8",
                      errors="surrogateescape") as f:
                f.write(orig)
            restored = open(header, encoding="utf-8",
                            errors="surrogateescape").read()
            if restored != orig:
                print("test_mutation_smoke: FATAL: 头文件还原失败：%s" % header,
                      file=sys.stderr)
                sys.exit(2)
            print("restore: OK（%s 已还原）" % os.path.relpath(header, repo))
        elif args.keep_mutated:
            print("restore: SKIPPED（--keep-mutated）：%s 仍是变异版本"
                  % header)


if __name__ == "__main__":
    sys.exit(main())
