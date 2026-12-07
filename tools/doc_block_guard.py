#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""文档代码块可编译门禁 doc_block_guard（v8.1 吸收项：参考项目 CXX14 的
「文档代码块可编译门」）。

背景
    本仓文档多次出现计数/路径/示例漂移（参考项目 CXX14 评估 §3 P2 记录了同类
    问题）。文档里的 C++ 示例若从不编译，就会在 API 改名/语义收紧后静默腐烂。
    本门禁把 `docs/*.md`（以及 README）里的 C++ 代码块抽出来**真实编译**：

    标记约定（写在代码围栏 info string 上，如 ```cpp statement）：
      * 无标记 / `cpp` / `c++`：整段是一个完整 TU，必须 `-std=c++98`
        `-fsyntax-only` 编译通过；
      * `statement`：代码块是语句片段，自动包进
        `#include <cxx14/cxx14.hpp>` + `int main() { ... }` 后编译；
      * `must-fail`：必须编译失败（负向示例/反面教材；编译通过 = 文档说谎）；
      * `fragment` / `ignore`：示意片段（伪代码、路径模板、输出片段），不编译；
        只允许对**确实无法编译**的示意内容使用，并在文中写清是示意；
      * `cxx14`：把该块用 `-std=c++14` 编译（用于 std:: 对照示例；编译器无
        C++14 模式时明确 SKIP 并打印原因，不静默通过）。
      * 语言不是 C++（bash/text/...）的围栏忽略（不计入）。

用法
    python3 tools/doc_block_guard.py --repo .
    python3 tools/doc_block_guard.py --repo . --cxx g++ --gate
    python3 tools/doc_block_guard.py --selftest
退出码：0 = 全部可编译/符合标记；1 = 违规（--gate 下）；2 = 环境/用法错误。
"""

from __future__ import print_function

import argparse
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile

FENCE_RE = re.compile(r'^(\s{0,3})```(.*)$')
CPP_LANGS = {"cpp", "c++", "cxx"}
KNOWN_MARKERS = {"statement", "must-fail", "fragment", "ignore", "cxx14"}
MODES = ("compile", "statement", "must-fail", "fragment", "cxx14")


class Block(object):
    def __init__(self, doc, line, info, body):
        self.doc = doc
        self.line = line
        self.info = info
        self.body = body

    def describe(self):
        return "%s:%d（```%s）" % (self.doc, self.line, self.info)


def iter_blocks(path, rel):
    """产出 (Block, 错误) 对；未闭合围栏是错误。"""
    try:
        with open(path, "r", encoding="utf-8", errors="replace") as fp:
            lines = fp.read().splitlines()
    except OSError:
        yield None, "文档不可读：%s" % rel
        return
    i = 0
    while i < len(lines):
        m = FENCE_RE.match(lines[i])
        if not m:
            i += 1
            continue
        indent, info = m.group(1), m.group(2).strip()
        j = i + 1
        close_re = re.compile(r'^' + re.escape(indent) + r'```\s*$')
        while j < len(lines) and not close_re.match(lines[j]):
            j += 1
        if j >= len(lines):
            yield None, "代码围栏未闭合：%s:%d（```%s）" % (rel, i + 1, info)
            return
        yield Block(rel, i + 1, info, "\n".join(lines[i + 1:j])), None
        i = j + 1


def classify(block):
    """返回 (language, mode, marker_ok, error)。"""
    tokens = block.info.split()
    if not tokens:
        return "", "", True, ""
    lang = tokens[0].lower()
    markers = tokens[1:]
    unknown = [t for t in markers if t.lower() not in KNOWN_MARKERS]
    if unknown:
        return lang, "", False, "未知的代码块标记 %r（%s）" % (
            " ".join(unknown), block.describe())
    mode = "compile"
    cxx14 = False
    for t in markers:
        t = t.lower()
        if t in ("fragment", "ignore"):
            mode = "fragment"
        elif t == "must-fail":
            mode = "must-fail"
        elif t == "statement":
            mode = "statement"
        elif t == "cxx14":
            cxx14 = True
    if cxx14 and mode in ("compile", "statement"):
        mode = "cxx14" if mode == "compile" else "cxx14-statement"
    return lang, mode, True, ""


class Guard(object):
    def __init__(self, repo, cxx="g++", do_compile=True):
        self.repo = os.path.abspath(repo)
        if os.path.isdir(os.path.join(self.repo, "src", "include", "cxx14")):
            self.repo_root = self.repo
            self.src = os.path.join(self.repo, "src")
        elif os.path.isdir(os.path.join(self.repo, "include", "cxx14")):
            # include/cxx14 直接位于 --repo 下：区分
            #   新布局（--repo 仓库根，同时有 cmake/、config/、tools/）→ 根即仓库根；
            #   旧布局（--repo .）→ 仓库根是上一级。
            self.src = self.repo
            if os.path.isdir(os.path.join(self.repo, "cmake")):
                self.repo_root = self.repo
            else:
                self.repo_root = os.path.dirname(self.repo.rstrip(os.sep))
        else:
            raise SystemExit("无法定位仓库：%s（需要 include/cxx14）"
                             % self.repo)
        self.include = os.path.join(self.src, "include")
        self.cxx = cxx
        # MSVC 适配（task-55）：cl 不接受 -std=c++XX / -fsyntax-only / -o；
        # 文档/头为 UTF-8，必须 /utf-8（否则 cp936 解码 C2001/C4819 假红）。
        _cxx_name = os.path.basename(str(cxx)).lower()
        self.is_msvc = _cxx_name in ("cl.exe", "cl") or \
            _cxx_name.startswith("clang-cl")
        self.do_compile = do_compile
        self.violations = []
        self.checks = 0
        self.stats = {"docs": 0, "compile": 0, "must_fail": 0,
                      "fragment": 0, "noncpp": 0, "cxx14": 0}
        self._tmp = tempfile.mkdtemp(prefix="cxx14_doc_block_")

    def add(self, msg):
        self.violations.append(msg)

    def doc_files(self):
        files = []
        # docs/ 递归扫描（含 docs/API分析/ 等子目录：差分/模拟文档移入子目录后
        # 仍必须被真实编译，覆盖不因布局调整而缩小）。
        files.extend(sorted(glob.glob(os.path.join(self.repo_root, "docs",
                                                   "**", "*.md"),
                                      recursive=True)))
        for extra in (os.path.join(self.repo_root, "README.md"),
                      os.path.join(self.src, "README.md")):
            if os.path.isfile(extra):
                files.append(extra)
        # 去重并保持稳定顺序
        seen = set()
        out = []
        for f in files:
            real = os.path.realpath(f)
            if real not in seen:
                seen.add(real)
                out.append(f)
        return out

    def compile_block(self, block, mode):
        lang_std = "-std=c++14" if mode.startswith("cxx14") else "-std=c++98"
        idx = self.stats["compile"] + self.stats["must_fail"] + 1000
        name = "block_%04d.cpp" % idx
        path = os.path.join(self._tmp, name)
        body = block.body
        if mode.endswith("statement") or mode == "statement":
            # statement 片段：把片段里的 #include 提到 TU 顶层（函数体内不能
            # 展开命名空间定义），其余语句包进 main。
            includes = []
            statements = []
            for line in body.splitlines():
                if re.match(r'^\s*#\s*include\b', line):
                    includes.append(line.strip())
                else:
                    statements.append(line)
            body = ("#include <cxx14/cxx14.hpp>\n"
                    + "\n".join(includes) + "\n"
                    "int main()\n{\n" + "\n".join(statements)
                    + "\nreturn 0;\n}\n")
        with open(path, "w", encoding="utf-8") as fp:
            fp.write(body)
        if self.is_msvc:
            # 真实编译到 .obj：/Zs（仅语法）不实例化模板，会漏语义错误；
            # 文档块是语句级片段，/c 足够且比链接快。
            obj = os.path.join(self._tmp, name[:-4] + ".obj")
            cmd = [self.cxx, "/nologo", "/EHsc", "/utf-8", "/Zc:__cplusplus",
                   "/std:c++14", "/I", self.include, "/c", path, "/Fo" + obj]
        else:
            cmd = [self.cxx, lang_std, "-I", self.include, "-fsyntax-only", path]
        try:
            proc = subprocess.run(cmd, stdout=subprocess.PIPE,
                                  stderr=subprocess.STDOUT, timeout=180)
        except (OSError, subprocess.TimeoutExpired) as exc:
            return 1, "编译失败：%s" % exc, ""
        out = proc.stdout.decode("utf-8", "replace")
        diag = ""
        for line in out.splitlines():
            if "error" in line.lower():
                diag = line.strip()[:240]
                break
        return proc.returncode, out, diag

    def compiler_supports_cxx14(self):
        if self.is_msvc:
            # cl 无 -std 选项（/std:c++14 是最低可用档），MSVC C++14 支持恒真。
            return True
        path = os.path.join(self._tmp, "cxx14_probe.cpp")
        with open(path, "w", encoding="utf-8") as fp:
            fp.write("int main() { auto __f = [](auto x) { return x; }; "
                     "return __f(0); }\n")
        try:
            proc = subprocess.run(
                [self.cxx, "-std=c++14", "-fsyntax-only", path],
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=120)
        except (OSError, subprocess.TimeoutExpired):
            return False
        self._cxx14_ok = (proc.returncode == 0)
        return self._cxx14_ok

    def run(self):
        docs = self.doc_files()
        self.stats["docs"] = len(docs)
        self.check_docs_present = bool(docs)
        if not docs:
            self.add("未找到任何文档（docs/*.md / README）")
            return self.finish()
        self._cxx14_ok = None
        for path in docs:
            rel = os.path.relpath(path, self.repo_root).replace(os.sep, "/")
            for block, err in iter_blocks(path, rel):
                if err:
                    self.violations.append(err)
                    continue
                lang, mode, ok, cerr = classify(block)
                if not ok:
                    self.violations.append(cerr)
                    continue
                if lang not in CPP_LANGS:
                    self.stats["noncpp"] += 1
                    continue
                if mode in ("fragment", "ignore"):
                    self.stats["fragment"] += 1
                    continue
                if mode.startswith("cxx14"):
                    if self._cxx14_ok is None:
                        self.compiler_supports_cxx14()
                    if not self._cxx14_ok:
                        self.stats["cxx14"] += 1
                        print("SKIP cxx14 代码块（编译器无 C++14 模式）：%s"
                              % block.describe())
                        continue
                    self.stats["cxx14"] += 1
                if not self.do_compile:
                    continue
                rc, out, diag = self.compile_block(block, mode)
                self.checks += 1
                if mode == "must-fail":
                    if rc == 0:
                        self.add("must-fail 代码块竟然编译通过（文档说谎）：%s"
                                 % block.describe())
                    else:
                        self.stats["must_fail"] += 1
                else:
                    if rc != 0:
                        self.add("文档代码块编译失败：%s :: %s"
                                 % (block.describe(), diag or "见编译器输出"))
                    else:
                        self.stats["compile"] += 1
        return self.finish()

    def finish(self):
        s = self.stats
        head = ("doc_block_guard：文档 %d 篇；C++ 代码块编译通过 %d、"
                "必须失败 %d、C++14 块 %d、片段跳过 %d；非 C++ 块 %d"
                % (s["docs"], s["compile"], s["must_fail"], s["cxx14"],
                   s["fragment"], s["noncpp"]))
        if self.violations:
            print(head)
            print("违规 %d 项：" % len(self.violations))
            for item in self.violations:
                print("  - %s" % item)
            print("小结：FAIL（违规 %d）" % len(self.violations))
            return 1 if _GATE_MODE else 0
        print(head)
        print("SUMMARY violations=0")
        print("小结：PASS（文档代码块全部可编译/符合标记）")
        return 0

    def cleanup(self):
        shutil.rmtree(self._tmp, ignore_errors=True)


_GATE_MODE = True


# ---------------------------------------------------------------------------
# selftest：合成 docs 目录，验证 编译通过/must-fail/片段/错误标记/未闭合 的判定
# ---------------------------------------------------------------------------
def _write(path, text):
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fp:
        fp.write(text)


def run_selftest(cxx):
    base = tempfile.mkdtemp(prefix="cxx14_doc_block_selftest_")
    failures = []

    def make(name, docs_text):
        root = os.path.join(base, name)
        _write(os.path.join(root, "src", "include", "cxx14", "cxx14.hpp"),
               "// stub\n")
        os.makedirs(os.path.join(root, "docs"))
        _write(os.path.join(root, "docs", "sample.md"), docs_text)
        return root

    good_md = """# sample

```cpp
#include <cxx14/cxx14.hpp>
int main() { return 0; }
```

```cpp statement
cxx14::move_t_placeholder_should_not_be_used();
```
"""

    good_stmt = """# sample

```cpp
#include <cxx14/cxx14.hpp>
int main() { return 0; }
```

```cpp statement
int __x = 1;
(void)__x;
```

```cpp must-fail
int broken = ;
```

```cpp fragment
#include <cxx14/<module>/<module>.hpp>
```
"""
    bad_compile = """# sample

```cpp
int main() { this is not c++; }
```
"""
    bad_must_fail = """# sample

```cpp must-fail
int main() { return 0; }
```
"""
    bad_marker = """# sample

```cpp statment
int main() { return 0; }
```
"""
    bad_unclosed = """# sample

```cpp
int main() { return 0; }
"""
    try:
        cases = [
            (make("good", good_stmt), False, "合规文档"),
            (make("bad_compile", bad_compile), True, "编译失败块"),
            (make("bad_must_fail", bad_must_fail), True, "must-fail 假失败"),
            (make("bad_marker", bad_marker), True, "未知标记"),
            (make("bad_unclosed", bad_unclosed), True, "未闭合围栏"),
        ]
        for root, want_fail, label in cases:
            g = Guard(os.path.join(root, "src"), cxx)
            try:
                g.run()
                v = g.violations
            finally:
                g.cleanup()
            if want_fail and not v:
                failures.append("合成文档「%s」未被判 FAIL（假绿）" % label)
            if not want_fail and v:
                failures.append("合规合成文档「%s」被误判 FAIL：%s"
                                % (label, v[:3]))
    finally:
        shutil.rmtree(base, ignore_errors=True)

    if failures:
        print("SELFTEST FAIL")
        for item in failures:
            print("  - %s" % item)
        return 1
    print("SELFTEST PASS（5/5：合规文档 PASS；编译失败块/must-fail 假失败/"
          "未知标记/未闭合围栏 均真实 FAIL）")
    return 0


def main():
    global _GATE_MODE
    parser = argparse.ArgumentParser(
        description="文档代码块可编译门禁（must-fail/fragment/statement 标记）")
    parser.add_argument("--repo", default=None)
    parser.add_argument("--cxx", default="g++")
    parser.add_argument("--gate", action="store_true")
    parser.add_argument("--selftest", action="store_true")
    args = parser.parse_args()
    _GATE_MODE = bool(args.gate)

    if args.selftest:
        return run_selftest(args.cxx)

    repo = args.repo
    if not repo:
        repo = os.path.normpath(
            os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
    guard = Guard(repo, args.cxx)
    try:
        return guard.run()
    finally:
        guard.cleanup()


if __name__ == "__main__":
    sys.exit(main())
