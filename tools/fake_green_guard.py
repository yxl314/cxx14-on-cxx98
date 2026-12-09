#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""反假绿自检门禁 fake_green_guard（v8.1 吸收项：参考项目 CXX14 的「反假绿三检查」）。

背景
    「全绿」只有在门禁能证明自己真的在检查时才算数。参考项目 CXX14 评估 §3
    P1 要求把三种直接制造假绿的形态机器化；本门禁实现其可落地版本，并把
    本仓已有的反假绿设施（test_purity / negative_tests / oracle 双标准差分）
    纳入「必须真实登记、真实运行」的校验：

    A. ctest 登记数：
       * 构建目录根必须有 CTestTestfile.cmake（没有 = ctest 无测试可发现 = 红）；
       * CTest 登记用例数必须 > 0（0 个登记用例的「全绿」= 红）。
    B. 测试源数 vs CTest 登记数：
       * `tests/unit/**/<name>_test.cpp`、`tests/integration/phase2/*.cpp`
         （以及 infra 打开时的 composite/repro 语料）每一个源文件都必须有
         对应 CTest 登记项 —— 源文件在树里但未登记 = 被静默丢弃 = 红；
       * 反向：每个登记名（cxx14_test_* / cxx14_repro_*）必须能解析回真实
         源文件 —— 幽灵/陈旧登记 = 红。
    C. 负向用例真失败 & 纯净度检查真运行：
       * 每条 `tests/negative/**/*.cpp` 必须同时有 NEG-EXPECT 与 NEG-LINE
         （否则「必须失败」无法判定原因）；
       * infra 打开时 `negative_tests`、`test_purity_guard` 两个 CTest 用例
         必须真实登记（登记了才真的跑；未登记 = 检查被静默摘除 = 红）。
    D. oracle 真编译 C++14 参考侧：
       * 每个 `oracle/<name>_stdref.cpp` 必须与 `<name>_test.cpp` 配对；
       * 用编译器 `-std=c++14 -fsyntax-only` 真实编译每个参考侧 TU ——
         参考侧编不过时 oracle 差分退化成跳过/自比较 = 红；
       * 参考侧编得过时，对应 CTest 用例必须登记（否则 = 静默跳过 = 红）。
    E. 编译器能力条件注册（task-76）：
       * 能力探测失败时 CMake 明确 SKIP 且**不注册**的测试属「条件注册」，
         本门禁按同一能力跳过 B 项对账而不是判「源被静默丢弃」：
           - oracle 配对测试：编译器无 C++14 参考侧（centos6 gcc4.4.7）；
           - `*_mixed_std_test.cpp`：第二 TU 需 C++14；
           - `*consumer_dialect*`：C++11 消费方言守卫 TU 需 -std=c++11。

用法
    python3 tools/fake_green_guard.py --repo . --build-dir build
    python3 tools/fake_green_guard.py --repo . --gate   # 无 build-dir 时自动临时 configure
    python3 tools/fake_green_guard.py --selftest
退出码：0 = 反假绿检查通过；1 = 违规（--gate 下）；2 = 环境/用法错误。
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

PUBLIC_MODULES = [
    "algorithm", "atomic", "bitset", "chrono", "concurrency", "container",
    "error", "functional", "iterator", "memory", "move", "smart_ptr", "tuple",
    "typeindex", "type_traits", "utility", "variadic",
]
UMBRELLA_TEST_DIR = "cxx14"
PUBLIC_TEST_DIRS = PUBLIC_MODULES + [UMBRELLA_TEST_DIR]

ADD_TEST_RE = re.compile(r'add_test\(\s*(?:NAME\s+)?([^\s()"]+)', re.IGNORECASE)
NEG_EXPECT_RE = re.compile(r'//[ \t]*NEG-EXPECT:[ \t]*\S')
NEG_LINE_RE = re.compile(r'//[ \t]*NEG-LINE\b')
CACHE_INFRA_RE = re.compile(r'CXX14_ENABLE_INFRA_TESTS:BOOL=(\w+)')


# ---------------------------------------------------------------------------
# 平台条件注册豁免（显式、带理由，供 B 项「源文件必须登记 CTest」对账使用）
#
# 有些测试源只在部分平台注册（如 POSIX pthread 专属用例在 MSVC 上整 TU 为空、
# CMake 按能力 #define 跳过注册）。这类「平台条件注册」必须在下面显式登记，
# 否则 B 项会把它当成「被静默丢弃」判红。键 = 相对 tests/ 的路径，
# 值 = (sys.platform 元组, 理由)；理由会随违规/审计信息一起出现。
# ---------------------------------------------------------------------------
PLATFORM_CONDITIONAL_SKIPS = {
    "unit/atomic/atomic_spinlock_contention_test.cpp": (
        ("win32",),
        "POSIX pthread/__sync_* 平台门控：MSVC 无 pthread 与 sync builtins，"
        "TU 整空且 tests/CMakeLists.txt 按 CXX14_SKIP_... 不注册（Linux/macOS 注册运行）",
    ),
}


class Guard(object):
    def __init__(self, repo, build_dir=None, cxx="g++", do_compile=True):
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
        self.build_dir = os.path.abspath(build_dir) if build_dir else None
        self.cxx = cxx
        self.do_compile = do_compile
        self.violations = []
        self.checks = 0
        self.expected = set()
        self.platform_skips = []
        self.registered = set()
        self.infra = False
        self._tmp_build = None

    # -- helpers ---------------------------------------------------------
    def add(self, msg):
        self.violations.append(msg)

    def check(self, cond, msg):
        self.checks += 1
        if not cond:
            self.add(msg)
        return bool(cond)

    def rel(self, path):
        return os.path.relpath(path, self.repo_root).replace(os.sep, "/")

    def platform_skipped(self, rel_from_tests):
        """该测试源在当前平台是否属于「显式登记的平台条件注册豁免」。"""
        rule = PLATFORM_CONDITIONAL_SKIPS.get(rel_from_tests)
        if not rule:
            return False
        return sys.platform in rule[0]

    # -- A/B helpers：源文件 → 目标名（与 CMake cxx14_add_gtest_test 同算法） --
    @staticmethod
    def target_name(rel_from_tests):
        name = rel_from_tests.replace("/", "_")
        if name.endswith(".cpp"):
            name = name[:-4]
        return "cxx14_test_" + name

    def public_sources(self):
        out = []
        for mod in PUBLIC_TEST_DIRS:
            out.extend(sorted(glob.glob(os.path.join(
                self.src, "tests", "unit", mod, "*_test.cpp"))))
        return out

    def integration_sources(self):
        return sorted(glob.glob(os.path.join(
            self.src, "tests", "integration", "phase2", "*_test.cpp")))

    def infra_sources(self):
        out = []
        out.extend(sorted(glob.glob(os.path.join(
            self.src, "tests", "integration", "composite", "*_test.cpp"))))
        return out

    def repro_sources(self):
        return sorted(glob.glob(os.path.join(
            self.src, "tests", "gcc", "fail_lib_repros", "*.cpp")))

    def negative_sources(self):
        return sorted(glob.glob(os.path.join(
            self.src, "tests", "negative", "**", "*.cpp"), recursive=True))

    def oracle_stdrefs(self):
        return sorted(glob.glob(os.path.join(
            self.src, "tests", "unit", "**", "oracle", "*_stdref.cpp"),
            recursive=True))

    def test_sources_for(self, targets):
        """把 targets 列表算成相对 tests/ 的路径。"""
        tests_root = os.path.join(self.src, "tests")
        return [os.path.relpath(p, tests_root).replace(os.sep, "/")
                for p in targets]

    # -- CTest 登记解析 --------------------------------------------------
    def parse_ctest_files(self):
        if not self.build_dir:
            return None
        root_file = os.path.join(self.build_dir, "CTestTestfile.cmake")
        if not os.path.isfile(root_file):
            self.add("构建目录缺少根 CTestTestfile.cmake（ctest 无法发现任何用例）"
                     "：%s" % self.build_dir)
            return None
        names = set()
        for dirpath, dirnames, filenames in os.walk(self.build_dir):
            dirnames.sort()
            for fn in filenames:
                if fn != "CTestTestfile.cmake":
                    continue
                path = os.path.join(dirpath, fn)
                try:
                    with open(path, "r", encoding="utf-8", errors="replace") as fp:
                        text = fp.read()
                except OSError:
                    continue
                for m in ADD_TEST_RE.finditer(text):
                    names.add(m.group(1).strip('"'))
        return names

    def read_cache(self):
        cache = os.path.join(self.build_dir or "", "CMakeCache.txt")
        try:
            with open(cache, "r", encoding="utf-8", errors="replace") as fp:
                text = fp.read()
        except OSError:
            return False
        m = CACHE_INFRA_RE.search(text)
        return bool(m and m.group(1).upper() == "ON")

    # -- 临时配置（无 --build-dir 时） -----------------------------------
    def configure_temp_build(self):
        cmake = shutil.which("cmake") or shutil.which("cmake3")
        if not cmake:
            return None, "环境缺 cmake，无法验证 CTestTestfile/登记数"
        tmp = tempfile.mkdtemp(prefix="cxx14_fake_green_cfg_")
        self._tmp_build = tmp
        try:
            out = subprocess.run([cmake, "--version"], stdout=subprocess.PIPE,
                                 stderr=subprocess.STDOUT)
            ver_text = out.stdout.decode("utf-8", "replace")
            m = re.search(r"version\s+(\d+)\.(\d+)", ver_text)
            modern = bool(m and (int(m.group(1)) > 3 or
                                 (int(m.group(1)) == 3 and int(m.group(2)) >= 13)))
            if modern:
                cmd = [cmake, "-S", self.src, "-B", tmp,
                       "-DCXX14_BUILD_TESTS=ON",
                       "-DCXX14_ENABLE_INFRA_TESTS=ON",
                       "-DCXX14_ENABLE_INSTALL=OFF",
                       "-DCMAKE_BUILD_TYPE=Release"]
            else:
                cmd = [cmake, self.src,
                       "-DCXX14_BUILD_TESTS=ON",
                       "-DCXX14_ENABLE_INFRA_TESTS=ON",
                       "-DCXX14_ENABLE_INSTALL=OFF",
                       "-DCMAKE_BUILD_TYPE=Release"]
            proc = subprocess.run(cmd, cwd=None if modern else tmp,
                                  stdout=subprocess.PIPE,
                                  stderr=subprocess.STDOUT, timeout=600)
            if proc.returncode != 0:
                tail = proc.stdout.decode("utf-8", "replace")[-800:]
                return None, "临时 configure 失败（rc=%d）：%s" % (
                    proc.returncode, tail)
            return tmp, ""
        finally:
            pass

    def cxx14_capable(self):
        """编译器是否支持 -std=c++14（centos6 gcc 4.4.7 不支持：oracle 真编译
        检查必须按环境跳过，否则会把「编译器无 C++14」误判成假绿）。"""
        if getattr(self, "_assume_cxx14", False):
            # selftest 的合成树与编译器能力无关：显式假定支持 C++14，
            # 否则老编译器（centos6 gcc 4.4.7）上 selftest 会因 oracle 配对
            # 测试被「能力跳过」而与合成构建目录的登记对账自相矛盾。
            return True
        if getattr(self, "_cxx14_ok", None) is not None:
            return self._cxx14_ok
        fd, path = tempfile.mkstemp(suffix=".cpp", prefix="cxx14_probe_")
        os.close(fd)
        try:
            with open(path, "w") as fp:
                fp.write("int main() { return 0; }\n")
            proc = subprocess.run([self.cxx, "-std=c++14", "-fsyntax-only", path],
                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                  timeout=120)
            self._cxx14_ok = (proc.returncode == 0)
        except (OSError, subprocess.TimeoutExpired):
            self._cxx14_ok = False
        finally:
            try:
                os.unlink(path)
            except OSError:
                pass
        return self._cxx14_ok

    def cxx11_capable(self):
        """编译器是否支持 -std=c++11（centos6 gcc 4.4.7 / clang 3.4.2 不支持：
        task-76 的 consumer_dialect C++11 守卫 TU 按能力不注册，B 项对账必须
        同口径跳过，否则会把「按能力不注册」误判成假绿）。"""
        if getattr(self, "_assume_cxx14", False) or getattr(self, "_assume_cxx11", False):
            return True
        if getattr(self, "_cxx11_ok", None) is not None:
            return self._cxx11_ok
        fd, path = tempfile.mkstemp(suffix=".cpp", prefix="cxx11_probe_")
        os.close(fd)
        try:
            with open(path, "w") as fp:
                fp.write("int main() { auto __f = [](int __x) -> decltype(__x) "
                         "{ return __x; }; return __f(0); }\n")
            proc = subprocess.run([self.cxx, "-std=c++11", "-fsyntax-only", path],
                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                  timeout=120)
            self._cxx11_ok = (proc.returncode == 0)
        except (OSError, subprocess.TimeoutExpired):
            self._cxx11_ok = False
        finally:
            try:
                os.unlink(path)
            except OSError:
                pass
        return self._cxx11_ok

    # -- 检查主体 --------------------------------------------------------
    def run(self):
        # ---- 1) 源清单 ----
        pub = self.public_sources()
        integ = self.integration_sources()
        self.check(len(pub) > 0, "公开测试源为 0（tests/unit/<模块>/*_test.cpp）")
        self.check(len(pub) + len(integ) > 0,
                   "公开+集成测试源为 0：全绿将是假绿")

        # ---- 2) 负向用例「真失败规格」 ----
        neg = self.negative_sources()
        self.check(len(neg) > 0, "负向用例为 0（必须失败的规格缺失）")
        for path in neg:
            try:
                with open(path, "r", encoding="utf-8", errors="replace") as fp:
                    text = fp.read()
            except OSError:
                self.add("负向用例不可读：%s" % self.rel(path))
                continue
            self.check(NEG_EXPECT_RE.search(text) is not None,
                       "负向用例缺 NEG-EXPECT（无法证明失败原因正确）：%s"
                       % self.rel(path))
            self.check(NEG_LINE_RE.search(text) is not None,
                       "负向用例缺 NEG-LINE（无法定位预期出错语句）：%s"
                       % self.rel(path))

        # ---- 3) oracle 参考侧配对 + 真编译 ----
        # 编译器不支持 C++14（如 centos6 gcc 4.4.7）时，oracle 参考侧按平台
        # 能力不构建、不登记；真编译检查显式跳过（不算违规，但打印环境说明）。
        cxx14_ok = self.cxx14_capable()
        cxx11_ok = self.cxx11_capable()
        if self.do_compile and not cxx14_ok:
            print("fake_green_guard：环境跳过 oracle 真编译检查（%s 不支持 -std=c++14）"
                  % self.cxx)
        stdrefs = self.oracle_stdrefs()
        self.check(len(stdrefs) > 0,
                   "oracle C++14 参考侧为 0（双标准差分不存在 → 只剩自我比较）")
        oracle_pairs = []
        for path in stdrefs:
            oracle_dir = os.path.dirname(path)
            base = os.path.basename(path)[:-len("_stdref.cpp")]
            test_cpp = os.path.join(os.path.dirname(oracle_dir), base + "_test.cpp")
            self.check(os.path.isfile(test_cpp),
                       "oracle 参考侧没有配对测试 TU（静默丢弃）：%s"
                       % self.rel(path))
            if os.path.isfile(test_cpp):
                oracle_pairs.append((path, test_cpp))
            if self.do_compile and cxx14_ok:
                rc, diag = self.compile_stdref(path, oracle_dir)
                self.check(rc == 0,
                           "oracle 参考侧无法用 C++14 真编译（差分退化为跳过/"
                           "自比较）：%s :: %s" % (self.rel(path), diag))

        # ---- 4) 构建目录 / CTest 登记 ----
        if not self.build_dir:
            tmp, err = self.configure_temp_build()
            if err:
                return self._env_error(err)
            self.build_dir = tmp
        if not os.path.isdir(self.build_dir):
            return self._env_error("构建目录不存在：%s" % self.build_dir)
        names = self.parse_ctest_files()
        if names is None:
            return self.finish()
        self.registered = names
        self.infra = self.read_cache()

        self.check(len(names) > 0, "CTest 登记用例数为 0（全绿是假绿）")

        # 期望登记集合（与 CMake 注册算法一致）
        # 编译器无 C++14 时 oracle 配对测试 TU 按平台能力不构建/不登记（如
        # centos6 gcc 4.4.7），不能按「被静默丢弃」判红。
        oracle_test_rels = set()
        if not cxx14_ok:
            for _path, _test_cpp in oracle_pairs:
                oracle_test_rels.add(self.test_sources_for([_test_cpp])[0])
        for rel in self.test_sources_for(pub + integ):
            if not cxx14_ok and rel in oracle_test_rels:
                continue
            # 双标准 mixed_std 测试的第二 TU 需要 C++14（centos6 gcc 4.4.7 无
            # C++14 → CMake 不构建/不登记）；按能力跳过，不判「被静默丢弃」。
            if not cxx14_ok and "mixed_std" in rel:
                continue
            # task-76：C++11 消费方言守卫 TU 需要 -std=c++11（centos6
            # gcc4.4.7/clang3.4.2 无该模式 → CMake 明确 SKIP 且不注册）；
            # 按能力跳过，不判「被静默丢弃」。
            if not cxx11_ok and "consumer_dialect" in rel:
                continue
            if self.platform_skipped(rel):
                self.platform_skips.append(
                    "%s（%s）" % (self.target_name(rel),
                                  PLATFORM_CONDITIONAL_SKIPS[rel][1]))
                continue
            self.expected.add(self.target_name(rel))
        if self.infra:
            for rel in self.test_sources_for(self.infra_sources()):
                self.expected.add(self.target_name(rel))
            for path in self.repro_sources():
                self.expected.add("cxx14_repro_" +
                                  os.path.basename(path)[:-4])
        missing = sorted(self.expected - names)
        self.check(not missing,
                   "测试源存在但未登记 CTest（被静默丢弃）%d 个：%s"
                   % (len(missing), ", ".join(missing[:10])))
        phantom = sorted(n for n in names
                         if n.startswith(("cxx14_test_", "cxx14_repro_"))
                         and n not in self.expected)
        self.check(not phantom,
                   "CTest 登记了不存在的测试目标（幽灵/陈旧登记）%d 个：%s"
                   % (len(phantom), ", ".join(phantom[:10])))

        # oracle 侧：参考侧在**本平台可编译**时，对应测试必须登记；
        # 编译器无 C++14 时 oracle 测试本就不构建（按能力跳过，不算假绿）。
        if self.do_compile and cxx14_ok:
            for path, test_cpp in oracle_pairs:
                rel = self.test_sources_for([test_cpp])[0]
                target = self.target_name(rel)
                self.check(target in names,
                           "oracle 参考侧可编译但对应测试未登记（静默跳过）：%s"
                           % target)

        # 反假绿设施本身必须真实登记（否则纯净度/负向检查被静默摘除）
        if self.infra:
            for gate in ("negative_tests", "test_purity_guard"):
                self.check(gate in names,
                           "反假绿设施未登记 CTest（检查被静默摘除）：%s" % gate)
        return self.finish()

    def compile_stdref(self, path, oracle_dir):
        cmd = [self.cxx, "-std=c++14", "-fsyntax-only",
               "-I", oracle_dir, path]
        try:
            proc = subprocess.run(cmd, stdout=subprocess.PIPE,
                                  stderr=subprocess.STDOUT, timeout=180)
        except (OSError, subprocess.TimeoutExpired) as exc:
            return 1, "编译失败：%s" % exc
        out = proc.stdout.decode("utf-8", "replace")
        diag = ""
        for line in out.splitlines():
            if "error" in line.lower():
                diag = line.strip()[:200]
                break
        return proc.returncode, diag or "rc=%d" % proc.returncode

    def _env_error(self, msg):
        self.add("环境错误：" + msg)
        return self.finish(env_error=True)

    # -- 输出 ------------------------------------------------------------
    def finish(self, env_error=False):
        if self.violations:
            print("fake_green_guard：检查 %d 项（登记数/源数对账/负向规格/"
                  "oracle 真编译/门禁登记）" % self.checks)
            print("违规 %d 项：" % len(self.violations))
            for item in self.violations:
                print("  - %s" % item)
            print("小结：FAIL（违规 %d）" % len(self.violations))
            if env_error:
                return 2
            return 1 if _GATE_MODE else 0
        print("fake_green_guard：检查 %d 项（登记数/源数对账/负向规格/"
              "oracle 真编译/门禁登记）" % self.checks)
        print("SUMMARY violations=0")
        print("小结：PASS（预期登记 %d / 实际登记 %d / 源对账一致）"
              % (len(self.expected), len(self.registered)))
        return 0

    def cleanup(self):
        if self._tmp_build:
            shutil.rmtree(self._tmp_build, ignore_errors=True)
            self._tmp_build = None


_GATE_MODE = True


# ---------------------------------------------------------------------------
# selftest：合成仓库 + 合成构建目录，证明门禁能真实判 FAIL
# ---------------------------------------------------------------------------
def _write(path, text):
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fp:
        fp.write(text)


def _fixture(base, name, *, with_test=True, register=True, testfile=True,
             negative_ok=True, unpaired_stdref=False):
    root = os.path.join(base, name)
    _write(os.path.join(root, "src", "include", "cxx14", "cxx14.hpp"), "// x\n")
    if with_test:
        _write(os.path.join(root, "src", "tests", "unit", "move",
                            "move_smoke_test.cpp"), "// test\n")
    neg = ("// NEG-EXPECT: no matching\n// NEG-LINE: x\nint main(){return 0;}\n"
           if negative_ok else "int main(){return 0;}\n")
    _write(os.path.join(root, "src", "tests", "negative", "move", "neg_x.cpp"),
           neg)
    if unpaired_stdref:
        _write(os.path.join(root, "src", "tests", "unit", "move", "oracle",
                            "orphan_stdref.cpp"), "int x;\n")
    elif with_test:
        _write(os.path.join(root, "src", "tests", "unit", "move", "oracle",
                            "move_smoke_stdref.cpp"), "int x;\n")
    build = os.path.join(root, "build")
    if not os.path.isdir(build):
        os.makedirs(build)
    if testfile:
        lines = []
        if register and with_test:
            lines.append('add_test(cxx14_test_unit_move_move_smoke_test "x")')
        lines.append('add_test(negative_tests "x")')
        lines.append('add_test(test_purity_guard "x")')
        _write(os.path.join(build, "CTestTestfile.cmake"), "\n".join(lines) + "\n")
        _write(os.path.join(build, "CMakeCache.txt"),
               "CXX14_ENABLE_INFRA_TESTS:BOOL=ON\n")
    return root


def run_selftest():
    base = tempfile.mkdtemp(prefix="cxx14_fake_green_selftest_")
    failures = []

    def expect(root, want_fail, label):
        g = Guard(os.path.join(root, "src"), os.path.join(root, "build"),
                  do_compile=False)
        g._assume_cxx14 = True
        g.run()
        v = g.violations
        if want_fail and not v:
            failures.append("合成树「%s」未被判 FAIL（假绿）" % label)
        if not want_fail and v:
            failures.append("合规合成树「%s」被误判 FAIL：%s" % (label, v[:3]))

    try:
        expect(_fixture(base, "good"), False, "合规树")
        expect(_fixture(base, "empty", with_test=False), True, "0 测试源")
        expect(_fixture(base, "notestfile", testfile=False), True,
               "缺 CTestTestfile")
        expect(_fixture(base, "unregistered", register=False), True,
               "源未登记")
        expect(_fixture(base, "badneg", negative_ok=False), True,
               "负向缺 NEG-EXPECT/LINE")
        expect(_fixture(base, "orphan", unpaired_stdref=True), True,
               "oracle 参考侧无配对测试")
    finally:
        shutil.rmtree(base, ignore_errors=True)

    if failures:
        print("SELFTEST FAIL")
        for item in failures:
            print("  - %s" % item)
        return 1
    print("SELFTEST PASS（6/6：合规树 PASS；0 测试源/缺 CTestTestfile/"
          "源未登记/负向缺规格/oracle 无配对 均真实 FAIL）")
    return 0


def main():
    global _GATE_MODE
    parser = argparse.ArgumentParser(
        description="反假绿自检：ctest 登记数/测试源数/CTestTestfile + "
                    "负向规格 + oracle 真编译 C++14 参考侧")
    parser.add_argument("--repo", default=None)
    parser.add_argument("--build-dir", default=None)
    parser.add_argument("--cxx", default="g++")
    parser.add_argument("--gate", action="store_true")
    parser.add_argument("--selftest", action="store_true")
    parser.add_argument("--no-compile", action="store_true",
                        help="跳过 oracle C++14 编译检查（仅调试用）")
    args = parser.parse_args()
    _GATE_MODE = bool(args.gate)

    if args.selftest:
        return run_selftest()

    repo = args.repo
    if not repo:
        repo = os.path.normpath(
            os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
    guard = Guard(repo, args.build_dir, args.cxx,
                  do_compile=not args.no_compile)
    try:
        return guard.run()
    finally:
        guard.cleanup()


if __name__ == "__main__":
    sys.exit(main())
