#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""许可合规门禁 license_guard（v8.1 吸收项：参考项目 CXX14 的 license_guard）。

背景
    本仓库是 GCC 6.4 libstdc++ 的 C++98 移植：派生头文件按 **GPLv3 + GCC
    Runtime Library Exception v3.1** 授权，仓库根分发 `COPYING3`（GPLv3 逐字
    副本）与 `COPYING.RUNTIME`（RLE v3.1 逐字副本），`LICENSE` 声明派生文件
    清单。参考项目 CXX14 把 FSF 版权头剥掉再把派生代码纳入仓库 —— 那等于
    「去掉版权的 GPL 代码再分发」，比不抄更糟。本门禁把「分发文件不得丢失
    GPLv3 + RLE 声明」机器化，防止任何一次重构/裁剪静默剥掉许可头。

检查项（零白名单：规则只表达必须成立的事实，违规即 FAIL）
    A. 根许可文件：`COPYING3`、`COPYING.RUNTIME`、`LICENSE` 存在且非空；
       COPYING3 是 GPLv3 逐字副本（标题行 + 版本 + FSF 地址 + LICENSE 声明的
       MD5）；COPYING.RUNTIME 是 RLE v3.1（标题 + 版本 + FSF 版权行）。
    B. `LICENSE` §1「派生文件」表的每一行目标文件必须存在，且携带完整声明：
       FSF 版权行、`GNU General Public License`、`GCC Runtime Library
       Exception`、以及对 `COPYING3`/`COPYING.RUNTIME` 的指向。
    C. 全树兜底：任何分发头文件只要出现 FSF 版权行（即声称 GCC 来源），就必须
       同时带齐 B 的五个标记 —— 防「只留版权行、剥掉 GPL/RLE 条款」。
    D. `third_party/gcc-6.4/README.md` 的许可引用可解析：根许可文件存在，
       且 README 明确指向 COPYING3/COPYING.RUNTIME。
    E. 安装规则：CMake 安装清单必须分发根许可文件（`install(FILES ... COPYING3
       ... COPYING.RUNTIME ...)`）——否则二进制/头文件包裹再分发会丢许可。
    F. `LICENSE` 表引用的所有文件真实存在（防清单漂移）。

用法
    python3 tools/license_guard.py --repo .          # 只报告
    python3 tools/license_guard.py --repo . --gate   # 门禁（违规退出 1）
    python3 tools/license_guard.py --selftest          # 合成树自检
退出码：0 = 合规；1 = 违规（--gate 下）；2 = 环境/用法错误。
"""

from __future__ import print_function

import argparse
import hashlib
import os
import re
import shutil
import sys
import tempfile

FSF_MARK = "Free Software Foundation"
GPL_MARK = "GNU General Public License"
RLE_MARK = "GCC Runtime Library Exception"
COPYING3_MARK = "COPYING3"
COPYING_RUNTIME_MARK = "COPYING.RUNTIME"

# LICENSE 声明的 COPYING3 MD5（GPLv3 逐字副本）
GPLV3_MD5 = "d32239bcb673463ab874e80d47fae504"

# 分发头文件根（相对 src）
INCLUDE_ROOT = os.path.join("include", "cxx14")

# LICENSE §1 表格里可能出现的派生文件模式（`*` 通配）；其余路径逐字校验。
# 表格解析得到的 pattern 直接用于展开。
BRACE_RE = re.compile(r"\{([^}]*)\}")


class Checker(object):
    def __init__(self, repo):
        self.repo = repo
        self.src = repo
        self.repo_root = os.path.dirname(os.path.normpath(repo))
        if not os.path.isdir(os.path.join(self.src, INCLUDE_ROOT)):
            # --repo 可能直接给仓库根
            cand = os.path.join(repo, "src")
            if os.path.isdir(os.path.join(cand, INCLUDE_ROOT)):
                self.repo_root = os.path.normpath(repo)
                self.src = cand
        else:
            # 新布局：--repo 直接给仓库根（include/cxx14 与 cmake/、src/ 同级）。
            # 旧布局 --repo . 时 src 目录下没有 cmake/（构建描述在仓库根）。
            if os.path.isdir(os.path.join(repo, "cmake")):
                self.repo_root = os.path.normpath(repo)
                self.src = repo
        # 派生文件路径解析用的候选根（新旧布局都兼容）
        self.path_roots = [self.repo_root]
        if os.path.isdir(os.path.join(self.repo_root, "src")):
            self.path_roots.append(os.path.join(self.repo_root, "src"))
        self.violations = []
        self.checked = 0

    # -- helpers ---------------------------------------------------------
    def rel(self, path):
        return os.path.relpath(path, self.repo_root).replace(os.sep, "/")

    def add(self, msg):
        self.violations.append(msg)

    def check(self, cond, msg):
        self.checked += 1
        if not cond:
            self.add(msg)
        return bool(cond)

    def read(self, path):
        try:
            with open(path, "r", encoding="utf-8", errors="replace") as fp:
                return fp.read()
        except OSError:
            return ""

    # -- A: 根许可文件 ---------------------------------------------------
    def check_license_files(self):
        gpl_path = os.path.join(self.repo_root, "COPYING3")
        rle_path = os.path.join(self.repo_root, "COPYING.RUNTIME")
        lic_path = os.path.join(self.repo_root, "LICENSE")

        gpl = self.read(gpl_path)
        rle = self.read(rle_path)
        lic = self.read(lic_path)

        self.check(bool(gpl), "缺少根许可文件 COPYING3（GPLv3 逐字副本）")
        self.check(bool(rle), "缺少根许可文件 COPYING.RUNTIME（GCC RLE v3.1）")
        self.check(bool(lic), "缺少根许可文件 LICENSE（派生清单/来源声明）")

        if gpl:
            self.check("GNU GENERAL PUBLIC LICENSE" in gpl.upper(),
                       "COPYING3 不是 GPLv3 文本（缺标题行）")
            self.check("Version 3, 29 June 2007" in gpl,
                       "COPYING3 不是 GPLv3 逐字副本（缺版本行）")
            self.check(FSF_MARK in gpl, "COPYING3 缺 FSF 版权行")
            self.check(hashlib.md5(gpl.encode("utf-8")).hexdigest() == GPLV3_MD5,
                       "COPYING3 内容与 LICENSE 声明的 GPLv3 逐字副本 MD5 不符"
                       "（声明 %s）" % GPLV3_MD5)
        if rle:
            self.check("GCC RUNTIME LIBRARY EXCEPTION" in rle.upper(),
                       "COPYING.RUNTIME 不是 RLE 文本（缺标题行）")
            self.check("Version 3.1, 31 March 2009" in rle,
                       "COPYING.RUNTIME 不是 RLE v3.1（缺版本行）")
            self.check(FSF_MARK in rle, "COPYING.RUNTIME 缺 FSF 版权行")
        if lic:
            self.check("COPYING3" in lic and "COPYING.RUNTIME" in lic,
                       "LICENSE 未指向 COPYING3/COPYING.RUNTIME 全文")

    # -- B/F: LICENSE §1 派生文件表 --------------------------------------
    def parse_derived_table(self):
        """解析 LICENSE §1 表格第一列的反引号路径，展开 {a,b} 与 `*`。

        返回 (patterns, literal_paths)；pattern 是相对仓库根的路径。
        """
        lic = self.read(os.path.join(self.repo_root, "LICENSE"))
        patterns = []
        literals = []
        for line in lic.splitlines():
            if not line.strip().startswith("|"):
                continue
            cols = [c.strip() for c in line.strip().strip("|").split("|")]
            if len(cols) < 2:
                continue
            first = cols[0]
            m = re.match(r"^`([^`]*)`$", first)
            if not m:
                continue
            raw = m.group(1)
            # 派生清单行：新布局写 include/cxx14/...，旧布局写 include/cxx14/...
            # 两种都接受（本仓库正在从旧布局迁移到标准模块化布局）。
            if raw.startswith("src/include/cxx14/"):  # 兼容旧布局前缀（历史许可证文本）
                raw = raw[len("src/"):]
            if not raw.startswith("include/cxx14/"):
                continue
            expanded = expand_braces(raw)
            for item in expanded:
                if "*" in item:
                    patterns.append(item)
                else:
                    literals.append(item)
        return patterns, literals

    def check_derived_files(self):
        patterns, literals = self.parse_derived_table()
        self.check(bool(patterns or literals),
                   "LICENSE §1 派生文件表为空/无法解析（无法证明派生清单完整）")
        targets = []
        for path in literals:
            full = self._resolve(path)
            self.check(bool(full),
                       "LICENSE 声明的派生文件不存在：%s" % path)
            if full:
                targets.append(os.path.relpath(full, self.repo_root).replace(
                    os.sep, "/"))
        for pattern in patterns:
            # `*` 通配 → 在 include/cxx14 下展开
            base_dir = os.path.dirname(pattern)
            name_re = re.compile(
                "^" + re.escape(os.path.basename(pattern)).replace(r"\*",
                                                                  ".*") + "$")
            full_dir = self._resolve(base_dir)
            found = False
            if full_dir and os.path.isdir(full_dir):
                for fn in sorted(os.listdir(full_dir)):
                    if name_re.match(fn):
                        found = True
                        targets.append(
                            os.path.relpath(os.path.join(full_dir, fn),
                                            self.repo_root).replace(os.sep, "/"))
            self.check(found, "LICENSE 声明的派生文件模式未命中任何文件：%s"
                       % pattern)
        for rel in sorted(set(targets)):
            self.check_derived_notice(rel)

    def _resolve(self, rel):
        """把 LICENSE 里的相对路径解析到真实文件/目录（新旧布局都兼容）。"""
        for root in self.path_roots:
            cand = os.path.join(root, rel)
            if os.path.exists(cand):
                return cand
        return ""

    def check_derived_notice(self, rel):
        path = self._resolve(rel) or os.path.join(self.repo_root, rel)
        text = self.read(path)
        missing = []
        if FSF_MARK not in text:
            missing.append("FSF 版权行")
        if GPL_MARK not in text:
            missing.append("GPLv3 条款")
        if RLE_MARK not in text:
            missing.append("GCC RLE v3.1 条款")
        if COPYING3_MARK not in text:
            missing.append("COPYING3 指向")
        if COPYING_RUNTIME_MARK not in text:
            missing.append("COPYING.RUNTIME 指向")
        self.checked += 1
        if missing:
            self.add("派生文件许可声明缺失（%s）：%s" % ("、".join(missing), rel))

    # -- C: 全树兜底 -----------------------------------------------------
    def walk_headers(self):
        root = os.path.join(self.src, INCLUDE_ROOT)
        for dirpath, dirnames, filenames in os.walk(root):
            dirnames.sort()
            for fn in sorted(filenames):
                if fn.endswith((".hpp", ".h")):
                    yield os.path.join(dirpath, fn)

    def check_stripped_headers(self):
        for path in self.walk_headers():
            text = self.read(path)
            if FSF_MARK not in text:
                continue
            # 声称 FSF 版权（派生）→ 必须带齐条款（防只留版权行）
            missing = [mark for mark in (GPL_MARK, RLE_MARK,
                                         COPYING3_MARK,
                                         COPYING_RUNTIME_MARK)
                       if mark not in text]
            self.checked += 1
            if missing:
                self.add("头文件有 FSF 版权行但缺失条款（%s）：%s"
                         % ("、".join(missing), self.rel(path)))

    # -- D: third_party 许可引用 ----------------------------------------
    def check_third_party_reference(self):
        # 新布局 third_party/ 在仓库根；旧布局在 third_party/。
        readme = os.path.join(self.repo_root, "third_party",
                              "gcc-6.4", "README.md")
        if not os.path.isfile(readme):
            readme = os.path.join(self.repo_root, "src", "third_party",
                                  "gcc-6.4", "README.md")
        text = self.read(readme)
        self.check(bool(text), "缺少 third_party/gcc-6.4/README.md")
        if not text:
            return
        self.check("许可" in text or "License" in text or "GPL" in text,
                   "third_party/gcc-6.4/README.md 未说明许可")
        self.check(COPYING3_MARK in text,
                   "third_party/gcc-6.4/README.md 未指向 COPYING3")
        self.check(COPYING_RUNTIME_MARK in text,
                   "third_party/gcc-6.4/README.md 未指向 COPYING.RUNTIME")
        self.check(os.path.isfile(os.path.join(self.repo_root, "COPYING3")),
                   "third_party 许可引用 COPYING3 无法解析")
        self.check(
            os.path.isfile(os.path.join(self.repo_root, "COPYING.RUNTIME")),
            "third_party 许可引用 COPYING.RUNTIME 无法解析")

    # -- E: 安装规则必须分发许可文件 ------------------------------------
    def check_install_rules(self):
        # 安装规则可能分布在：新布局 cmake/cxx14_install.cmake / 顶层
        # CMakeLists.txt / CMakeLists.txt；旧布局 CMakeLists.txt。
        candidates = [
            os.path.join(self.repo_root, "cmake", "cxx14_install.cmake"),
            os.path.join(self.repo_root, "CMakeLists.txt"),
            os.path.join(self.repo_root, "src", "CMakeLists.txt"),
            os.path.join(self.src, "CMakeLists.txt"),
        ]
        text = ""
        for cand in candidates:
            part = self.read(cand)
            if part:
                text += "\n" + part
        self.check(bool(text), "缺少安装规则 CMakeLists（cmake/cxx14_install.cmake 等）")
        if not text:
            return
        # 逐个提取 install(...) 的完整实参（跨行、括号配平），只在这些实参里
        # 找许可文件 —— 防止只在注释里提到 COPYING3 就被判通过。
        calls = []
        for m in re.finditer(r"\binstall\s*\(", text):
            depth = 0
            pos = m.end() - 1
            while pos < len(text):
                ch = text[pos]
                if ch == "(":
                    depth += 1
                elif ch == ")":
                    depth -= 1
                    if depth == 0:
                        calls.append(text[m.start():pos + 1])
                        break
                pos += 1
        joined = "\n".join(calls)
        self.check(COPYING3_MARK in joined,
                   "CMake 安装规则未分发 COPYING3（再分发会丢失 GPLv3 全文）")
        self.check(COPYING_RUNTIME_MARK in joined,
                   "CMake 安装规则未分发 COPYING.RUNTIME（再分发会丢失 RLE 全文）")
        self.check("LICENSE" in joined,
                   "CMake 安装规则未分发 LICENSE（派生清单/来源声明）")

    # -- 汇总 ------------------------------------------------------------
    def run(self):
        self.check_license_files()
        self.check_derived_files()
        self.check_stripped_headers()
        self.check_third_party_reference()
        self.check_install_rules()
        return self.violations


def expand_braces(pattern):
    """把 `a/{b,c}.hpp` 展开为 [`a/b.hpp`, `a/c.hpp`]（支持多组花括号）。"""
    m = BRACE_RE.search(pattern)
    if not m:
        return [pattern]
    options = [o.strip() for o in m.group(1).split(",") if o.strip()]
    out = []
    for opt in options:
        out.extend(expand_braces(pattern[:m.start()] + opt + pattern[m.end():]))
    return out


# ---------------------------------------------------------------------------
# selftest：合成树证明门禁能真实判 FAIL / PASS
# ---------------------------------------------------------------------------
def _write(path, text):
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fp:
        fp.write(text)


def make_fixture(repo, *, good_license=True, stripped_header=False,
                 missing_install=False, bad_md5=False):
    """构造最小仓库树。返回仓库根。"""
    root = repo
    src = os.path.join(root, "src")
    _write(os.path.join(src, "include", "cxx14", "smart_ptr", "smart_ptr.hpp"),
           "// 自研聚合头\n")
    _write(os.path.join(src, "include", "cxx14", "smart_ptr",
                        "unique_ptr.hpp"),
           "// Copyright (C) 2007-2016 Free Software Foundation, Inc.\n"
           "// GNU General Public License\n"
           "// GCC Runtime Library Exception\n"
           "// COPYING3 / COPYING.RUNTIME\n")
    _write(os.path.join(src, "include", "cxx14", "detail", "stripped.hpp"),
           "// Copyright (C) 2007-2016 Free Software Foundation, Inc.\n"
           if stripped_header else "// 自研\n")
    _write(os.path.join(src, "third_party", "gcc-6.4", "README.md"),
           "# 许可\nCOPYING3 / COPYING.RUNTIME\n")
    install = ("install(FILES COPYING3 COPYING.RUNTIME LICENSE DESTINATION "
               "share/cxx14)\n")
    if missing_install:
        install = "install(DIRECTORY include/ DESTINATION include)\n"
    _write(os.path.join(src, "CMakeLists.txt"),
           "add_library(cxx14_smart_ptr STATIC src/libs.cpp)\n" + install)
    _write(os.path.join(src, "src", "libs.cpp"), "// self\n")
    lic = ("# 许可与来源\n\n许可全文见 COPYING3 与 COPYING.RUNTIME。\n"
           "## 1. 派生文件\n"
           "| 本仓库文件 | 改造自 |\n|---|---|\n"
           "| `include/cxx14/smart_ptr/unique_ptr.hpp` | `bits/unique_ptr.h` |\n")
    _write(os.path.join(root, "LICENSE"), lic)
    gpl = ("                    GNU GENERAL PUBLIC LICENSE\n"
           "                       Version 3, 29 June 2007\n"
           " Copyright (C) 2007 Free Software Foundation, Inc.\n")
    if bad_md5:
        gpl += "tampered\n"
    _write(os.path.join(root, "COPYING3"), gpl)
    _write(os.path.join(root, "COPYING.RUNTIME"),
           "GCC RUNTIME LIBRARY EXCEPTION\n\nVersion 3.1, 31 March 2009\n"
           "Copyright (C) 2009 Free Software Foundation, Inc.\n")
    if good_license:
        _write(os.path.join(root, "COPYING3"), gpl + "x" * 0)
    return root


def run_selftest():
    base = tempfile.mkdtemp(prefix="cxx14_license_guard_selftest_")
    failures = []
    try:
        # 1) 合规树必须 PASS
        good = make_fixture(os.path.join(base, "good"))
        # good 树 COPYING3 需要匹配声明 MD5：直接复制真实 GPLv3 文本不可得，
        # 因此 selftest 用环境仓库的 COPYING3 副本保证 MD5 一致。
        # tools/ 在仓库根（标准布局）：仓库根 = tools/..；旧布局是 tools/../..
        real_gpl = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                "..", "COPYING3")
        if not os.path.isfile(real_gpl):
            real_gpl = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                    "..", "..", "COPYING3")
        if os.path.isfile(real_gpl):
            shutil.copyfile(real_gpl, os.path.join(good, "COPYING3"))
        violations = Checker(good).run()
        if violations:
            failures.append("合规合成树被判 FAIL：%s" % violations[:3])

        # 2) 剥掉派生文件的 GPL/RLE 条款 → 必须 FAIL
        bad = make_fixture(os.path.join(base, "stripped"), stripped_header=True)
        # 把派生文件里的条款删掉（只留 FSF 版权行）
        _write(os.path.join(bad, "src", "include", "cxx14", "smart_ptr",
                            "unique_ptr.hpp"),
               "// Copyright (C) 2007-2016 Free Software Foundation, Inc.\n")
        if os.path.isfile(real_gpl):
            shutil.copyfile(real_gpl, os.path.join(bad, "COPYING3"))
        bad_v = Checker(bad).run()
        if not bad_v:
            failures.append("剥掉 GPL/RLE 条款的合成树未被判 FAIL（假绿）")

        # 3) 安装规则不分发许可文件 → 必须 FAIL
        bad2 = make_fixture(os.path.join(base, "noinstall"),
                            missing_install=True)
        if os.path.isfile(real_gpl):
            shutil.copyfile(real_gpl, os.path.join(bad2, "COPYING3"))
        bad2_v = Checker(bad2).run()
        if not any("安装规则" in v for v in bad2_v):
            failures.append("安装规则缺失未被判 FAIL（假绿）")

        # 4) COPYING3 被篡改（MD5 不符）→ 必须 FAIL
        bad3 = make_fixture(os.path.join(base, "badgpl"), bad_md5=True)
        bad3_v = Checker(bad3).run()
        if not any("MD5" in v for v in bad3_v):
            failures.append("COPYING3 篡改未被判 FAIL（假绿）")
    finally:
        shutil.rmtree(base, ignore_errors=True)

    if failures:
        print("SELFTEST FAIL")
        for item in failures:
            print("  - %s" % item)
        return 1
    print("SELFTEST PASS（4/4：合规 PASS；剥条款/缺安装规则/许可篡改 均真实 FAIL）")
    return 0


def main():
    parser = argparse.ArgumentParser(
        description="许可合规门禁：分发文件不得丢失 GPLv3 + GCC RLE 声明")
    parser.add_argument("--repo", default=None,
                        help="仓库 src 目录（或仓库根）")
    parser.add_argument("--gate", action="store_true",
                        help="门禁模式：有违规退出 1")
    parser.add_argument("--selftest", action="store_true",
                        help="合成树自检（证明门禁能真实判 FAIL）")
    args = parser.parse_args()

    if args.selftest:
        return run_selftest()

    repo = args.repo
    if not repo:
        repo = os.path.normpath(
            os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
    repo = os.path.abspath(repo)

    checker = Checker(repo)
    violations = checker.run()

    print("license_guard：检查 %d 项（根许可文件/派生清单/分发头条款/"
          "third_party 引用/安装规则）" % checker.checked)
    if violations:
        print("违规 %d 项：" % len(violations))
        for item in violations:
            print("  - %s" % item)
        print("小结：FAIL（违规 %d）" % len(violations))
        return 1
    print("SUMMARY violations=0")
    print("小结：PASS（%d 项检查，派生文件许可声明完整）" % checker.checked)
    return 0


if __name__ == "__main__":
    sys.exit(main())
