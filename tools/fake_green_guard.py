#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""反假绿自检门禁 fake_green_guard（新测试架构版）。

背景
    「全绿」只有在门禁能证明自己真的在检查时才算数。旧版反假绿守卫围绕
    oracle 双标准差分与 `-std=c++14` 真编译构建；新测试架构已删除 oracle/
    api_probe/gcc/msvc 资产，测试只有三类：

        tests/unit/<module>/<name>_test.cpp   → CTest cxx14_test_unit_<module>_<name>_test
        tests/integration/<name>_test.cpp     → CTest cxx14_test_integration_<name>_test
        tests/regression/<module>/<name>_test.cpp → CTest cxx14_test_regression_<module>_<name>_test
        tests/negative/**/*.cpp               → 由 negative_tests 单例门禁覆盖

    因此本门禁只做两件事：从源码推导「应登记的用例集合」，与构建目录里
    CTestTestfile.cmake 的真实登记集合对账——源在树里但没登记 = 被静默丢弃；
    登记了不存在的目标 = 幽灵/陈旧登记。辅助 TU（`<stem>_<xxx>.cpp`，不匹配
    `*_test.cpp`）会被链接进测试目标、不是独立用例，不得出现在期望集合里。

检查项
  A. 构建目录/登记数：构建目录必须有根 CTestTestfile.cmake；登记用例数 > 0。
  B. 源 → 登记：每个单元/集成/回归 `*_test.cpp` 的期望目标必须已登记
     （缺登记 FAIL；回归目录同样纳入，不允许成为被静默丢弃的「第五类」）。
  C. 登记 → 源：登记集合中带项目测试前缀（profile `test.target_prefix`）的目标
     必须在期望集合里（幽灵登记 FAIL）。
  D. infra 打开时（CMakeCache `test.infra_cache_option`），profile
     `test.infra_gate_tests`（negative_tests / test_purity_guard …）必须登记，
     否则「检查被静默摘除」。
  E. 源全归属：`tests/{unit,integration,regression}/**/*.cpp`（C++14 目录仅在
     构建目录报告 C++14 已启用时纳入）每个源都必须归属测试目标：
       - `*_test.cpp` = 用例（期望已登记，B）；
       - 其它 `.cpp` 必须是同目录 `<stem>_test.cpp` 的辅助 TU（文件名以
         `<stem>_test_` 开头）；目录无 `*_test.cpp` 或前缀不匹配 = 孤立源
         FAIL（被构建静默忽略的测试代码）。
  F. 禁测试侧注入：CMakeCache 不得出现 CXX14_TEST_*/CXX14_TT_*/
     CXX14_EXPECT_TRAIT_*/CXX14_STD14_A*/MOVE_*/NOTHROW_*/VALUE_* 或
     CXX14_CHRONO_HAS_*/CXX14_HAS_*/CXX14_GTHREAD_* 变量（测试侧分档/能力宏
     注入已废除；C++14 注册只按语言能力，cache 只允许注册开关
     `test.std14_cache_option`）。
  G. 不再有 --exclude（不再容忍按 sanitizer/编译器裁剪测试 TU）；不再做
     oracle 配对/`-std=c++14` 真编译检查（资产已删除）。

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
REGRESSION_DIR = PROF.test("regression_dir", "tests/regression")
# C++14 标准模式测试（tests/cxx14/**）：只在 C++14 支持时注册，按构建目录的
# 内部 cache 开关条件对账（CMake 侧 CXX14_STD14_TESTS_ENABLED）。
STD14_DIR = PROF.test("std14_dir", "")
STD14_CACHE_OPTION = PROF.test("std14_cache_option", "")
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

    def __init__(self, repo, build_dir=None, cxx="g++", do_compile=True):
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
        self.infra = False
        self.std14 = False
        self._cache_text = ""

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
        """从 tests/unit|integration|regression/** 的 *_test.cpp 推导期望集合；
        tests/cxx14/** 仅在构建目录报告「已注册 C++14 标准模式测试」时纳入
        （条件对账：旧编译器不注册本目录，源存在不算漏登记）。辅助 TU 不是
        用例，不进期望集合。"""
        out = set()
        subs = [UNIT_DIR, INTEGRATION_DIR, REGRESSION_DIR]
        if self.std14 and STD14_DIR:
            subs.append(STD14_DIR)
        for sub in subs:
            base = os.path.join(self.src, sub)
            pattern = os.path.join(base, "**", "*" + GTEST_SUFFIX)
            for path in glob.glob(pattern, recursive=True):
                rel = os.path.relpath(path, self.tests_root).replace(os.sep, "/")
                rel = re.sub(r"/+", "/", rel)
                out.add(self.target_name(rel))
        return out

    def stray_sources(self):
        """源全归属：返回 (孤立目录/无匹配测试的辅助 TU, 无同目录测试的 .cpp)。

        目录 = tests/{unit,integration,regression}（C++14 目录仅在
        `self.std14` 为真时纳入）；`*_test.cpp` 是目标，其它 .cpp 必须名为
        `<stem>_<xxx>.cpp` 且同目录存在 `<stem>_test.cpp`。
        """
        bad = []
        subs = [UNIT_DIR, INTEGRATION_DIR, REGRESSION_DIR]
        if self.std14 and STD14_DIR:
            subs.append(STD14_DIR)
        for sub in subs:
            base = os.path.join(self.src, sub)
            for dirpath, dirnames, filenames in os.walk(base):
                dirnames.sort()
                cpp = sorted(f for f in filenames if f.endswith(".cpp"))
                if not cpp:
                    continue
                tests = [f[:-len(GTEST_SUFFIX)] for f in cpp if f.endswith(GTEST_SUFFIX)]
                if not tests:
                    today = os.path.relpath(dirpath, self.src).replace(
                        os.sep, "/") + "/"
                    bad.append((today, ", ".join(cpp)))
                    continue
                for f in cpp:
                    if f.endswith(GTEST_SUFFIX):
                        continue
                    if not any(f.startswith(t + "_") for t in tests):
                        bad.append((os.path.relpath(
                            os.path.join(dirpath, f), self.src).replace(
                                os.sep, "/"), "同目录无同名 *_test.cpp"))
        return bad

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

    def read_cache_flag(self, option):
        """读构建目录 cache 中任意 BOOL/INTERNAL 开关；缺失或不可读返回 None。"""
        if not option:
            return None
        path = os.path.join(self.build_dir or "", "CMakeCache.txt")
        if not os.path.isfile(path):
            return None
        text = read_text(path, default=None)
        if text is None:
            return None
        m = re.search(r"%s:[A-Z]+=(\w+)" % re.escape(option), text)
        if not m:
            return None
        return m.group(1).upper() in ("ON", "TRUE", "1", "YES")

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
        cache_path = os.path.join(self.build_dir or "", "CMakeCache.txt")
        if not os.path.isfile(cache_path):
            return self._env_error("构建目录缺少 CMakeCache.txt：%s"
                                   % self.build_dir)
        self._cache_text = read_text(cache_path, default="") or ""
        self.infra = self.read_cache()
        # F. 禁测试侧宏注入：旧 CXX14_TEST_*/TT_*/STD14_A*… 变量不得出现在构建 cache。
        injected = sorted(set(re.findall(
            r"(?m)^(CXX14_(?:TEST_|TT_|EXPECT_TRAIT_|STD14_(?:A\d|MOVE_|"
            r"NOTHROW_|VALUE_)|CHRONO_HAS_|HAS_|GTHREAD_|ARCH_|PLATFORM_)"
            r"[A-Za-z0-9_]*):[A-Za-z]+=", self._cache_text)))
        self.check(not injected,
                   "构建 cache 出现测试侧分档/能力/注入变量（已废除；C++14 注册"
                   "只按语言能力）：seen=%s" % ", ".join(injected[:8]))
        self.std14 = bool(self.read_cache_flag(STD14_CACHE_OPTION))

        self.registered = self.parse_ctest_files()
        self.expected = self.expected_targets()

        self.check(len(self.expected) > 0,
                   "单元/集成/回归测试源为 0（%s、%s、%s 下没有 *_test.cpp）"
                   % (UNIT_DIR, INTEGRATION_DIR, REGRESSION_DIR))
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

        # E. 源全归属：每个 .cpp 要么是已登记用例（B），要么是某测试目标的
        # 辅助 TU；孤立源/错前缀 aux = 被构建静默忽略的测试代码。
        stray = self.stray_sources()
        self.check(not stray,
                   "测试源未归属任何测试目标（孤立源/无同目录 *_test.cpp 的"
                   "辅助 TU）%d 处：%s"
                   % (len(stray), "; ".join("%s[%s]" % x for x in stray[:8])))

        if self.infra:
            for gate in INFRA_GATE_TESTS:
                self.check(gate in self.registered,
                           "infra 门禁用例未登记 CTest（检查被静默摘除）：%s"
                           % gate)
        return self.finish()

    def finish(self, env_error=False):
        inf = "ON" if self.infra else "OFF"
        s14 = "已注册" if self.std14 else "未注册"
        return self.report(
            "fake_green_guard（CTest 登记 ↔ 测试源对账；infra=%s；C++14 标准模式"
            "测试%s；源全归属/无测试侧注入）" % (inf, s14),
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
def _fixture_sources(root, with_unit, aux_tu, with_regression,
                     with_std14=False):
    """写合成测试源树（可选单元/辅助 TU/回归用例/C++14 标准模式用例）。"""
    write_text(os.path.join(root, "include/cxx14/cxx14.hpp"), "// umbrella\n")
    write_text(os.path.join(root, "cmake/.keep"), "")
    if with_unit:
        write_text(os.path.join(root, "tests/unit/demo/demo_smoke_test.cpp"),
               "#include <cxx14/cxx14.hpp>\n")
        if aux_tu:
            # 辅助 TU 不是用例：被链接进测试目标，不得出现在期望集合。
            write_text(os.path.join(root, "tests/unit/demo/demo_smoke_tu1.cpp"),
                   "int demo_aux = 0;\n")
    if with_regression:
        write_text(os.path.join(
            root, "tests/regression/demo/hunt_r1_c1_01_test.cpp"),
            "#include <cxx14/cxx14.hpp>\n")
    if with_std14 and STD14_DIR:
        write_text(os.path.join(
            root, STD14_DIR, "demo/std14_demo_test.cpp"),
            "#include <cxx14/cxx14.hpp>\n")


def _fixture_build(build, tests, testfile, infra, infra_gates, std14=None,
                   cache_extra=""):
    """写合成构建目录（CTest 登记 + CMakeCache infra / C++14 开关）。"""
    if testfile:
        write_text(os.path.join(build, "CTestTestfile.cmake"),
               'subdirs("tests")\n' + "\n".join(tests) + "\n")
    cache = "CXX14_ENABLE_INFRA_TESTS:BOOL=%s\n" % ("ON" if infra else "OFF")
    if std14 is not None:
        cache += "%s:INTERNAL=%s\n" % (
            STD14_CACHE_OPTION or "CXX14_STD14_TESTS_ENABLED",
            "TRUE" if std14 else "FALSE")
    cache += cache_extra
    write_text(os.path.join(build, "CMakeCache.txt"), cache)
    if infra and infra_gates:
        extra = ['add_test(negative_tests "x")',
                 'add_test(test_purity_guard "x")',
                 'add_test(tools_audit_guard "x")']
        write_text(os.path.join(build, "CTestTestfile.cmake"),
               'subdirs("tests")\n' + "\n".join(tests + extra) + "\n")


def _fixture(base, name, with_unit=True, register=True, testfile=True,
             infra=False, infra_gates=True, phantom=None, aux_tu=True,
             with_build=True, with_regression=False, register_regression=None,
             with_std14=False, register_std14=None, std14=None,
             cache_extra=""):
    """合成树：include/cxx14 + cmake 标记 + 一个单元测试（可选辅助 TU / 回归用例 /
    C++14 标准模式用例）。

    register_regression / register_std14 为 None 时跟随 register；显式 False 用于
    构造「源存在但未登记」的反例；std14（cache 开关）为 None 时不会写入 C++14
    注册决策（旧构建目录兼容）。
    """
    root = os.path.join(base, name)
    _fixture_sources(root, with_unit, aux_tu, with_regression, with_std14)
    build = os.path.join(root, "build")
    if not with_build:
        return root, build
    if register_regression is None:
        register_regression = register
    if register_std14 is None:
        register_std14 = register
    tests = []
    if with_unit and register:
        tests.append('add_test(cxx14_test_unit_demo_demo_smoke_test "x")')
    if with_regression and register_regression:
        tests.append(
            'add_test(cxx14_test_regression_demo_hunt_r1_c1_01_test "x")')
    if with_std14 and register_std14:
        tests.append('add_test(cxx14_test_cxx14_demo_std14_demo_test "x")')
    if phantom:
        tests.append('add_test(%s "x")' % phantom)
    _fixture_build(build, tests, testfile, infra, infra_gates, std14,
                   cache_extra=cache_extra)
    return root, build


def _run_guard(root, build):
    guard = Guard(root, build)
    return guard.run(), guard.violations


def _selftest_positive(base, checks):
    """合规树（infra OFF/ON）：辅助 TU 不被期望，回归用例进期望且已登记。"""
    for infra in (False, True):
        root, build = _fixture(base, "good_%d" % infra, infra=infra,
                               with_regression=True)
        rc, bad = _run_guard(root, build)
        checks.expect("合规合成树（infra=%s，含回归用例）PASS"
                      % ("ON" if infra else "OFF"),
                      rc == 0 and not bad,
                      "rc=%d violations=%s" % (rc, bad[:3]))


def _selftest_missing(base, checks):
    """源未登记 / 回归源未登记 / 幽灵登记都必须真实 FAIL。"""
    cases = (
        ("unregistered", {"register": False}, "未登记",
         "源存在但未登记被判 FAIL"),
        ("regression_unregistered",
         {"register_regression": False, "with_regression": True},
         "未登记", "回归用例源存在但未登记被判 FAIL"),
        ("phantom", {"phantom": "cxx14_test_unit_demo_ghost_test"},
         "幽灵", "幽灵登记被判 FAIL"),
    )
    for name, kwargs, keyword, title in cases:
        root, build = _fixture(base, name, **kwargs)
        rc, bad = _run_guard(root, build)
        checks.expect(title, rc == 1 and any(keyword in x for x in bad),
                      "rc=%d violations=%s" % (rc, bad[:3]))


def _selftest_env(base, checks):
    """0 个测试源 / 缺 CTestTestfile / 缺 build-dir / infra 门禁缺登记。"""
    root, build = _fixture(base, "empty", with_unit=False, register=False,
                           phantom="coverage_gate")
    rc, bad = _run_guard(root, build)
    checks.expect("测试源为 0 被判 FAIL",
                  rc == 1 and any("测试源为 0" in x for x in bad),
                  "rc=%d violations=%s" % (rc, bad[:3]))
    root, build = _fixture(base, "notestfile", testfile=False)
    rc, _bad = _run_guard(root, build)
    checks.expect("缺根 CTestTestfile 报环境错误 2", rc == 2, "rc=%d" % rc)
    rc, _bad = _run_guard(root, None)
    checks.expect("缺 --build-dir 报环境错误 2", rc == 2, "rc=%d" % rc)
    root, build = _fixture(base, "infra_missing", infra=True,
                           infra_gates=False)
    rc, bad = _run_guard(root, build)
    checks.expect("infra 门禁用例未登记被判 FAIL",
                  rc == 1 and any("门禁用例未登记" in x for x in bad),
                  "rc=%d violations=%s" % (rc, bad[:3]))


def _selftest_std14(base, checks):
    """C++14 标准模式目录：按 cache 开关条件对账（注册/未注册/幽灵）。"""
    root, build = _fixture(base, "std14_on", with_std14=True, std14=True)
    rc, bad = _run_guard(root, build)
    checks.expect("C++14 标准模式测试已注册且登记一致 PASS",
                  rc == 0 and not bad,
                  "rc=%d violations=%s" % (rc, bad[:3]))
    root, build = _fixture(base, "std14_on_missing", with_std14=True,
                           std14=True, register_std14=False)
    rc, bad = _run_guard(root, build)
    checks.expect("C++14 标准模式源存在但未登记 FAIL",
                  rc == 1 and any("未登记" in x for x in bad),
                  "rc=%d violations=%s" % (rc, bad[:3]))
    root, build = _fixture(base, "std14_off", with_std14=True,
                           std14=False, register_std14=False)
    rc, bad = _run_guard(root, build)
    checks.expect("C++14 不支持而未注册：源不进入期望集合（不误报）PASS",
                  rc == 0 and not bad,
                  "rc=%d violations=%s" % (rc, bad[:3]))
    root, build = _fixture(base, "std14_off_phantom", with_std14=True,
                           std14=False)
    rc, bad = _run_guard(root, build)
    checks.expect("C++14 不支持却登记了目标：幽灵登记 FAIL",
                  rc == 1 and any("幽灵" in x for x in bad),
                  "rc=%d violations=%s" % (rc, bad[:3]))


def _selftest_isolated(base, checks):
    """源全归属：孤立源（目录无 *_test.cpp）与无匹配测试的辅助 TU 必须 FAIL；
    测试侧宏注入 cache 变量必须 FAIL（不再有 --exclude 豁免）。"""
    root, build = _fixture(base, "isolated_orphan")
    write_text(os.path.join(root, "tests/unit/demo/orphan_probe.cpp"),
               "int orphan = 0;\n")
    checks.expect("无同目录 *_test.cpp 的孤立 .cpp 被判 FAIL",
                  _run_guard(root, build)[0] == 1
                  and any("未归属" in x for x in _run_guard(root, build)[1]),
                  "rc=%d violations=%s" % _run_guard(root, build))
    root, build = _fixture(base, "aux_wrong_prefix")
    write_text(os.path.join(root, "tests/unit/demo/demo_other_test.cpp"),
               "#include <cxx14/cxx14.hpp>\n")
    write_text(os.path.join(root, "tests/unit/demo/other_smoke_tu1.cpp"),
               "int other_aux = 0;\n")
    rc, bad = _run_guard(root, build)
    checks.expect("辅助 TU 前缀不匹配同目录测试目标被判 FAIL",
                  rc == 1 and any("未归属" in x for x in bad),
                  "rc=%d violations=%s" % (rc, bad[:3]))
    root, build = _fixture(base, "old_inject_cache",
                           cache_extra="CXX14_TEST_STD_LEVEL:INTERNAL=201402L\n"
                                       "CXX14_TT_TRAIT_EXACT:INTERNAL=1\n"
                                       "CXX14_STD14_A3_EXACT:INTERNAL=1\n")
    rc, bad = _run_guard(root, build)
    checks.expect("构建 cache 旧测试侧注入变量被判 FAIL",
                  rc == 1 and any("注入变量" in x for x in bad),
                  "rc=%d violations=%s" % (rc, bad[:3]))
    root, build = _fixture(base, "aux_ok", aux_tu=True)
    rc, bad = _run_guard(root, build)
    checks.expect("辅助 TU 归属同目录 *_test.cpp 不误报 PASS",
                  rc == 0 and not bad, "rc=%d violations=%s" % (rc, bad[:3]))


def run_selftest():
    """返回退出码；每条反例都必须真实 FAIL（或环境错误退出 2）。"""
    base = tempfile.mkdtemp(prefix="fake-green-selftest-")
    checks = SelfChecks()
    try:
        _selftest_positive(base, checks)
        _selftest_missing(base, checks)
        _selftest_env(base, checks)
        _selftest_std14(base, checks)
        _selftest_isolated(base, checks)
    finally:
        shutil.rmtree(base, ignore_errors=True)
    return checks.report("合规树 PASS；源未登记/回归用例未登记/幽灵登记/0 源/"
                         "infra 缺登记/C++14 标准模式条件对账/孤立源/辅助 TU 错"
                         "前缀/cache 旧注入变量均真实判定；缺 build-dir/"
                         "CTestTestfile 报 2；不再提供 --exclude 豁免")


def main():
    def setup(parser):
        parser.add_argument("--no-compile", action="store_true",
                            help="兼容保留：新架构不再做 oracle 真编译检查")

    def make_guard(repo, args):
        global _GATE_MODE
        _GATE_MODE = bool(args.gate)
        return Guard(repo, args.build_dir, args.cxx,
                     do_compile=not args.no_compile)

    return guard_main(
        "反假绿自检：构建目录 CTest 登记数 ↔ tests/unit|integration|regression|"
        "cxx14 测试源对账（源全归属；infra 打开时校验门禁用例已登记；禁测试侧"
        "注入变量）",
        make_guard, run_selftest, setup)


if __name__ == "__main__":
    sys.exit(main())
