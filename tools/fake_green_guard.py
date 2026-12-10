#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""反假绿自检门禁 fake_green_guard（新测试架构版）。

背景
    「全绿」只有在门禁能证明自己真的在检查时才算数。旧版反假绿守卫围绕
    oracle 双标准差分与 `-std=c++14` 真编译构建；新测试架构已删除 oracle/
    api_probe/gcc/msvc 资产，测试只有三类：

        tests/unit/<module>/<name>_test.cpp   → CTest cxx14_test_unit_<module>_<name>_test
        tests/integration/<name>_test.cpp     → CTest cxx14_test_integration_<name>_test
        tests/negative/**/*.cpp               → 由 negative_tests 单例门禁覆盖

    因此本门禁只做两件事：从源码推导「应登记的用例集合」，与构建目录里
    CTestTestfile.cmake 的真实登记集合对账——源在树里但没登记 = 被静默丢弃；
    登记了不存在的目标 = 幽灵/陈旧登记。辅助 TU（`<stem>_<xxx>.cpp`，不匹配
    `*_test.cpp`）会被链接进测试目标、不是独立用例，不得出现在期望集合里。

检查项
  A. 构建目录/登记数：构建目录必须有根 CTestTestfile.cmake；登记用例数 > 0。
  B. 源 → 登记：每个单元/集成 `*_test.cpp` 的期望目标必须已登记（缺登记 FAIL）。
  C. 登记 → 源：登记集合中带项目测试前缀（profile `test.target_prefix`）的目标
     必须在期望集合里（幽灵登记 FAIL）。
  D. infra 打开时（CMakeCache `test.infra_cache_option`），profile
     `test.infra_gate_tests`（negative_tests / test_purity_guard …）必须登记，
     否则「检查被静默摘除」。
  E. 不再做 oracle 配对/`-std=c++14` 真编译检查（资产已删除）。

CLI 契约（tests/CMakeLists.txt 调用）：--repo/--build-dir/--cxx/--gate/
--no-compile/--selftest 保持不变；--build-dir 缺省是环境错误（退出 2）——本工具
不再自动临时 configure（构建目录由调用方提供，避免隐式网络/配置副作用）。

用法
    python3 tools/fake_green_guard.py --repo . --build-dir build --cxx g++ --gate
    python3 tools/fake_green_guard.py --selftest
退出码：0 = 通过；1 = 违规（--gate 下）；2 = 环境/用法错误。
"""
from __future__ import print_function

import glob
import os
import re
import shutil
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)

from gate import profile                             # noqa: E402
from gate.cli import guard_main                      # noqa: E402
from gate.layout import resolve_repo                 # noqa: E402
from gate.results import Checker                     # noqa: E402
from gate.selftest import SelfChecks                 # noqa: E402
from gate.source import read_text, write_text         # noqa: E402

PROF = profile.load()

UNIT_DIR = PROF.test("unit_dir", "tests/unit")
INTEGRATION_DIR = PROF.test("integration_dir", "tests/integration")
TARGET_PREFIX = PROF.test("target_prefix", "test_")
INFRA_CACHE_OPTION = PROF.test("infra_cache_option", "")
INFRA_GATE_TESTS = PROF.test("infra_gate_tests", [])
GTEST_SUFFIX = "_test.cpp"

ADD_TEST_RE = re.compile(r'add_test\(\s*(?:NAME\s+)?("?[^"\s()]+"?)', re.IGNORECASE)
CACHE_INFRA_RE = re.compile(r"%s:BOOL=(\w+)" % re.escape(INFRA_CACHE_OPTION or
                                                       "CXX14_ENABLE_INFRA_TESTS"))

_GATE_MODE = True


class Guard(Checker):
    """CTest 登记集合 ↔ 源码期望集合对账。"""

    def __init__(self, repo, build_dir=None, cxx="g++", do_compile=True,
                 excludes=None):
        Checker.__init__(self)
        layout = resolve_repo(repo, PROF.package, tool="fake_green_guard")
        self.repo_root = layout.root
        self.src = layout.src
        # 测试树位置：新布局 = <repo>/tests，旧布局 = <repo>/src/tests。
        self.tests_root = os.path.join(layout.src, "tests")
        self.build_dir = os.path.abspath(build_dir) if build_dir else None
        self.cxx = cxx                      # CLI 兼容保留（不再真编译）
        self.do_compile = do_compile        # --no-compile 兼容保留（无副作用）
        self.expected = set()
        self.registered = set()
        # 显式排除的 TU（相对 tests/ 的 POSIX 路径）：sanitizer 构建下
        # CXX14_SANITIZER_SAFE=ON 在注册层排除了与 runtime 冲突的 TU，
        # tests/CMakeLists.txt 用 --exclude 同步给本门禁，避免误报“未登记”。
        self.excludes = set(excludes or [])
        self.infra = False

    # -- 源 → 目标名（与 tests/CMakeLists.txt cxx14_add_test_exe 同算法） ------
    @staticmethod
    def target_name(rel_from_tests):
        """unit/demo/x_test.cpp → <prefix>unit_demo_x_test。

        路径分隔符先规范化：CMake 2.8 的 GLOB_RECURSE 会产出双 `/`，目标名
        推导必须与 tests/CMakeLists.txt 一致（矩阵 C-2/R29）。
        """
        name = re.sub(r"/+", "/", rel_from_tests).replace("/", "_")
        if name.endswith(".cpp"):
            name = name[:-4]
        return TARGET_PREFIX + name

    def expected_targets(self):
        """从 tests/unit/**、tests/integration/** 的 *_test.cpp 推导期望集合。"""
        out = set()
        for sub in (UNIT_DIR, INTEGRATION_DIR):
            base = os.path.join(self.src, sub)
            pattern = os.path.join(base, "**", "*" + GTEST_SUFFIX)
            for path in glob.glob(pattern, recursive=True):
                rel = os.path.relpath(path, self.tests_root).replace(os.sep, "/")
                rel = re.sub(r"/+", "/", rel)
                if rel in self.excludes:
                    continue
                out.add(self.target_name(rel))
        return out

    # -- CTest 登记解析 ------------------------------------------------------
    def parse_ctest_files(self):
        """递归读取 build-dir 下全部 CTestTestfile.cmake 的 add_test 名。"""
        names = set()
        for dirpath, dirnames, filenames in os.walk(self.build_dir):
            dirnames.sort()
            for fn in filenames:
                if fn != "CTestTestfile.cmake":
                    continue
                text = read_text(os.path.join(dirpath, fn), default="")
                for m in ADD_TEST_RE.finditer(text):
                    names.add(m.group(1).strip('"'))
        return names

    def read_cache(self):
        """返回 infra 开关（True/False）；CMakeCache 不可读返回 None。"""
        path = os.path.join(self.build_dir or "", "CMakeCache.txt")
        if not os.path.isfile(path):
            return None
        text = read_text(path, default=None)
        if text is None:
            return None
        m = CACHE_INFRA_RE.search(text)
        return bool(m and m.group(1).upper() == "ON")

    # -- 检查主体 ------------------------------------------------------------
    def run(self):
        if not self.build_dir:
            return self._env_error(
                "必须提供 --build-dir（本工具不再自动临时 configure；"
                "构建目录由 tests/CMakeLists.txt 传入）")
        if not os.path.isdir(self.build_dir):
            return self._env_error("构建目录不存在：%s" % self.build_dir)
        if not os.path.isfile(os.path.join(self.build_dir,
                                           "CTestTestfile.cmake")):
            return self._env_error(
                "构建目录缺少根 CTestTestfile.cmake（ctest 无法发现任何用例）：%s"
                % self.build_dir)
        self.infra = self.read_cache()
        if self.infra is None:
            return self._env_error("构建目录缺少 CMakeCache.txt：%s"
                                   % self.build_dir)

        self.registered = self.parse_ctest_files()
        self.expected = self.expected_targets()

        self.check(len(self.expected) > 0,
                   "单元/集成测试源为 0（%s、%s 下没有 *_test.cpp）"
                   % (UNIT_DIR, INTEGRATION_DIR))
        self.check(len(self.registered) > 0,
                   "CTest 登记用例数为 0（全绿是假绿）")

        missing = sorted(self.expected - self.registered)
        self.check(not missing,
                   "测试源存在但未登记 CTest（被静默丢弃）%d 个：%s"
                   % (len(missing), ", ".join(missing[:10])))

        phantom = sorted(n for n in self.registered
                         if n.startswith(TARGET_PREFIX)
                         and n not in self.expected)
        self.check(not phantom,
                   "CTest 登记了不存在的测试目标（幽灵/陈旧登记）%d 个：%s"
                   % (len(phantom), ", ".join(phantom[:10])))

        if self.infra:
            for gate in INFRA_GATE_TESTS:
                self.check(gate in self.registered,
                           "infra 门禁用例未登记 CTest（检查被静默摘除）：%s"
                           % gate)
        return self.finish()

    def finish(self, env_error=False):
        inf = "ON" if self.infra else "OFF"
        return self.report(
            "fake_green_guard（CTest 登记 ↔ 测试源对账；infra=%s）" % inf,
            _GATE_MODE,
            "预期登记 %d / 实际登记 %d / 源对账一致"
            % (len(self.expected), len(self.registered)),
            env_error=env_error)

    def _env_error(self, msg):
        self.add("环境错误：" + msg)
        return self.finish(env_error=True)

    def cleanup(self):
        pass


# ---------------------------------------------------------------------------
# selftest：合成仓库 + 合成构建目录，证明门禁能真实判 FAIL
# ---------------------------------------------------------------------------
def _fixture(base, name, with_unit=True, register=True, testfile=True,
             infra=False, infra_gates=True, phantom=None, aux_tu=True,
             with_build=True):
    """合成树：include/cxx14 + cmake 标记 + 一个单元测试（可选辅助 TU）。"""
    root = os.path.join(base, name)
    write_text(os.path.join(root, "include/cxx14/cxx14.hpp"), "// umbrella\n")
    write_text(os.path.join(root, "cmake/.keep"), "")
    if with_unit:
        write_text(os.path.join(root, "tests/unit/demo/demo_smoke_test.cpp"),
               "#include <cxx14/cxx14.hpp>\n")
        if aux_tu:
            # 辅助 TU 不是用例：被链接进测试目标，不得出现在期望集合。
            write_text(os.path.join(root, "tests/unit/demo/demo_smoke_tu1.cpp"),
                   "int demo_aux = 0;\n")
    if not with_build:
        return root, os.path.join(root, "build")
    build = os.path.join(root, "build")
    tests = []
    if with_unit and register:
        tests.append('add_test(cxx14_test_unit_demo_demo_smoke_test "x")')
    if phantom:
        tests.append('add_test(%s "x")' % phantom)
    if testfile:
        write_text(os.path.join(build, "CTestTestfile.cmake"),
               'subdirs("tests")\n' + "\n".join(tests) + "\n")
    write_text(os.path.join(build, "CMakeCache.txt"),
           "CXX14_ENABLE_INFRA_TESTS:BOOL=%s\n" % ("ON" if infra else "OFF"))
    if infra and infra_gates:
        extra = ['add_test(negative_tests "x")',
                 'add_test(test_purity_guard "x")',
                 'add_test(tools_audit_guard "x")']
        write_text(os.path.join(build, "CTestTestfile.cmake"),
               'subdirs("tests")\n' + "\n".join(tests + extra) + "\n")
    return root, build


def run_selftest():
    """返回退出码；每条反例都必须真实 FAIL（或环境错误退出 2）。"""
    base = tempfile.mkdtemp(prefix="fake-green-selftest-")
    checks = SelfChecks()

    def run_guard(root, build):
        guard = Guard(root, build)
        rc = guard.run()
        return rc, guard.violations

    try:
        # 合规树（infra OFF / ON 各一）：辅助 TU 不得被期望。
        for infra in (False, True):
            root, build = _fixture(base, "good_%d" % infra, infra=infra)
            rc, bad = run_guard(root, build)
            checks.expect("合规合成树（infra=%s）PASS" % ("ON" if infra else "OFF"),
                   rc == 0 and not bad, "rc=%d violations=%s" % (rc, bad[:3]))

        # 源未登记：被静默丢弃。
        root, build = _fixture(base, "unregistered", register=False)
        rc, bad = run_guard(root, build)
        checks.expect("源存在但未登记被判 FAIL",
               rc == 1 and any("未登记" in x or "静默丢弃" in x for x in bad),
               "rc=%d violations=%s" % (rc, bad[:3]))

        # 幽灵登记：登记了不存在的目标。
        root, build = _fixture(base, "phantom",
                               phantom="cxx14_test_unit_demo_ghost_test")
        rc, bad = run_guard(root, build)
        checks.expect("幽灵登记被判 FAIL",
               rc == 1 and any("幽灵" in x or "不存在" in x for x in bad),
               "rc=%d violations=%s" % (rc, bad[:3]))

        # 0 个源（全绿是假绿）。
        root, build = _fixture(base, "empty", with_unit=False, register=False,
                               phantom="coverage_gate")
        rc, bad = run_guard(root, build)
        checks.expect("测试源为 0 被判 FAIL",
               rc == 1 and any("测试源为 0" in x for x in bad),
               "rc=%d violations=%s" % (rc, bad[:3]))

        # 缺 CTestTestfile / build-dir 缺失 → 环境错误 2。
        root, build = _fixture(base, "notestfile", testfile=False)
        rc, _bad = run_guard(root, build)
        checks.expect("缺根 CTestTestfile 报环境错误 2", rc == 2, "rc=%d" % rc)
        rc, _bad = run_guard(root, None)
        checks.expect("缺 --build-dir 报环境错误 2", rc == 2, "rc=%d" % rc)

        # infra 打开但门禁用例未登记。
        root, build = _fixture(base, "infra_missing", infra=True,
                               infra_gates=False)
        rc, bad = run_guard(root, build)
        checks.expect("infra 门禁用例未登记被判 FAIL",
               rc == 1 and any("门禁用例未登记" in x for x in bad),
               "rc=%d violations=%s" % (rc, bad[:3]))

        # --exclude：只排除显式登记的 TU（CXX14_SANITIZER_SAFE 同步），
        # 未被排除的“源未登记”仍必须 FAIL（不能把排除当放行通道）。
        root, build = _fixture(base, "exclude_ok")
        write_text(os.path.join(root, "tests/unit/demo/demo_extra_test.cpp"),
                   "#include <cxx14/cxx14.hpp>\n")
        guard = Guard(root, build, excludes=["unit/demo/demo_extra_test.cpp"])
        rc = guard.run()
        checks.expect("--exclude 的 TU 不进入期望集合（不误报未登记）",
               rc == 0 and not guard.violations,
               "rc=%d violations=%s" % (rc, guard.violations[:3]))
        guard = Guard(root, build)
        rc = guard.run()
        checks.expect("--exclude 不掩盖未排除的“源未登记”",
               rc == 1 and any("未登记" in x or "静默丢弃" in x
                               for x in guard.violations),
               "rc=%d violations=%s" % (rc, guard.violations[:3]))
    finally:
        shutil.rmtree(base, ignore_errors=True)

    return checks.report("合规树 PASS；源未登记/幽灵登记/0 源/infra 缺登记 "
                         "均真实 FAIL；缺 build-dir/CTestTestfile 报 2")


def main():
    def setup(parser):
        parser.add_argument("--no-compile", action="store_true",
                            help="兼容保留：新架构不再做 oracle 真编译检查")
        parser.add_argument("--exclude", action="append", default=[],
                            metavar="TU",
                            help="排除的测试 TU（相对 tests/ 的路径，可重复）："
                                 "与 CXX14_SANITIZER_SAFE=ON 的注册层排除同步")

    def make_guard(repo, args):
        global _GATE_MODE
        _GATE_MODE = bool(args.gate)
        return Guard(repo, args.build_dir, args.cxx,
                     do_compile=not args.no_compile, excludes=args.exclude)

    return guard_main(
        "反假绿自检：构建目录 CTest 登记数 ↔ tests/unit|integration 测试源对账"
        "（infra 打开时校验门禁用例已登记）",
        make_guard, run_selftest, setup)


if __name__ == "__main__":
    sys.exit(main())
