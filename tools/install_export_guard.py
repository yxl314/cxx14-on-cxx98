#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""install/export 包门禁 install_export_guard（v8.1 吸收项：参考项目 CXX14 的
「CMake install/export 包 + find_package(cxx14)」）。

背景
    本仓库长期只能被 add_subdirectory / 手工 -I 使用，是「能编译的测试仓库」而非
    「可交付库」。v8.1 增加 install/export 包后，本门禁做**端到端**验证（不是
    静态 grep）：
      1. 从真实构建目录执行 install（不改构建、不重编）；
      2. 校验安装树：头文件树、静态库、CMake 包配置/版本文件/导出目标、许可文件
         （COPYING3 + COPYING.RUNTIME + LICENSE，随安装包分发）；
      3. 写一个下游消费工程：find_package(cxx14 <major>.<minor> CONFIG REQUIRED)
         + 链接 cxx14::cxx14 与 cxx14::<module>，**真实编译并运行**；
      4. 版本兼容负向用例：find_package(cxx14 999.0) 必须失败（SameMajorVersion
         版本文件说谎 = 红）；
      5. 安装后的派生头文件仍带 GPLv3 + RLE 声明（防 install 规则漏文件/裁剪头）；
      6. 安装树 `include/` 下**只允许头文件**（`.hpp`，兼容 `.h`）：源码树里的
         `CMakeLists.txt` / `README.md` 属于源码分发元数据，必须被 install 规则
         排除；出现任何非头文件即 FAIL 并列出路径（防 P1-3 类回归）。
    没有构建目录时（run_all 自动发现场景）自动临时 configure + 只构建库目标。

用法
    python3 tools/install_export_guard.py --repo . --build-dir build
    python3 tools/install_export_guard.py --repo . --gate     # 自动临时构建
    python3 tools/install_export_guard.py --selftest
退出码：0 = 端到端可用；1 = 违规（--gate 下）；2 = 环境/用法错误。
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
from gate import profile                 # noqa: E402
from gate.cli import guard_main          # noqa: E402
from gate.layout import resolve_repo     # noqa: E402
from gate.proc import (cmake_configure as _cmake_configure,  # noqa: E402
                       cmake_version as _cmake_version, find_cmake)
from gate.proc import run as _run
from gate.results import Checker         # noqa: E402
from gate.source import read_text, write_text  # noqa: E402

PROF = profile.load()

CONSUMER_MAIN = r'''#include <cxx14/cxx14.hpp>

#include <cstdio>

int main()
{
  const char *__v = cxx14::smart_ptr_module_version();
  if (!__v)
    return 1;

  // 编译期版本宏可用性 + 取值一致性（与 version.hpp 单一事实源对账）
  if (!CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                             CXX14_VERSION_PATCH))
    return 2;

  std::printf("cxx14-content-version=%d.%d.%d\n", CXX14_VERSION_MAJOR,
              CXX14_VERSION_MINOR, CXX14_VERSION_PATCH);
  std::printf("cxx14-module-string=%s\n", __v);

  // 公开 API 可用（头文件/命名空间完整）
  typedef int (*__fn_ptr)(int);
  typedef cxx14::result_of<__fn_ptr(int)>::type __res;
  (void)static_cast<__res *>(0);
  return 0;
}
'''

CONSUMER_CMAKE = r'''cmake_minimum_required(VERSION 3.5)
project(cxx14_consumer CXX)

set(CXX14_EXPECTED_VERSION "@VERSION@")
find_package(cxx14 ${CXX14_EXPECTED_VERSION} CONFIG REQUIRED)

if(NOT TARGET cxx14::cxx14)
  message(FATAL_ERROR "cxx14::cxx14 imported target 缺失")
endif()
foreach(_mod algorithm atomic bitset chrono concurrency container error
            functional iterator memory move smart_ptr tuple typeindex
            type_traits utility variadic)
  if(NOT TARGET cxx14::${_mod})
    message(FATAL_ERROR "cxx14::${_mod} imported target 缺失")
  endif()
endforeach()
if(NOT TARGET cxx14::smart_ptr)
  message(FATAL_ERROR "cxx14::smart_ptr 向后兼容目标缺失")
endif()

add_executable(cxx14_consumer main.cpp)
target_link_libraries(cxx14_consumer PRIVATE cxx14::cxx14)

add_executable(cxx14_consumer_module main.cpp)
target_link_libraries(cxx14_consumer_module PRIVATE cxx14::algorithm
                                             cxx14::smart_ptr)
'''

VERSION_MISMATCH_CMAKE = r'''cmake_minimum_required(VERSION 3.5)
project(cxx14_consumer_version_mismatch CXX)
find_package(cxx14 999.0 CONFIG REQUIRED)
'''

DERIVED_PROBE_FILES = [
    "include/cxx14/smart_ptr/unique_ptr.hpp",
    "include/cxx14/container/vector.hpp",
    "include/cxx14/detail/container/tree.hpp",
]

# 安装树 include/ 下允许的文件扩展名（小写比较；.h 兼容旧式头）。
# 源码树 include/ 里有 19 个 CMakeLists.txt 与 2 个 README.md，属源码分发
# 元数据（见 docs/source-distribution.md），install(DIRECTORY ...) 必须排除；
# 一旦漏排除，这个断言会 FAIL 并给出路径（P1-3 防回归）。
ALLOWED_INSTALL_HEADER_EXTS = (".hpp", ".h")


_write = write_text


def _read(path):
    return read_text(path, default="")


def _parse_build_cache(cache):
    """读取 CMakeCache 的 C/CXX 旗标与覆盖率开关；不可读返回 None。"""
    flags = {}
    coverage = False
    try:
        with open(cache, "r", encoding="utf-8", errors="replace") as fp:
            for line in fp:
                entry = line.strip()
                if entry == "CXX14_ENABLE_COVERAGE:BOOL=ON":
                    coverage = True
                m = re.match(r"^(CMAKE_(?:C|CXX)_FLAGS(?::[A-Z]+)?)=(.*)$",
                             entry)
                if m:
                    flags[m.group(1).split(":")[0]] = m.group(2).strip()
    except OSError:
        return None
    return flags, coverage


def _with_msvc_required_flags(cxx, cxx_flags):
    """MSVC 消费者补齐 /EHsc /utf-8（幂等；非 MSVC 原样返回）。"""
    if not cxx or "cl.exe" not in cxx.lower():
        return cxx_flags
    low = cxx_flags.lower()
    for req in ("/EHsc", "/utf-8"):
        if req.lower() not in low:
            cxx_flags = (cxx_flags + " " + req).strip()
    return cxx_flags


class Guard(Checker):
    def __init__(self, repo, build_dir=None, cxx="g++", do_build=True):
        Checker.__init__(self)
        layout = resolve_repo(repo, PROF.package, tool="install_export_guard")
        self.repo_root, self.src = layout.root, layout.src
        self.build_dir = os.path.abspath(build_dir) if build_dir else None
        # task-55（32 位矩阵）：下游消费者必须继承构建架构，否则 32 位安装包
        # 的 version 文件按 CMAKE_SIZEOF_VOID_P 正确拒绝 64 位消费者（合理语义，
        # 不应放行）；这里把构建缓存里的 C/CXX 旗标（含 -m32）继承给下游，
        # 只让"架构匹配"成立，不改变任何版本/架构不兼容判定。
        self.cxx = cxx
        self.inherited_flags = self._read_build_cache_flags()
        self.do_build = do_build
        self.version = self.read_version()
        self._tmp = tempfile.mkdtemp(prefix="cxx14_install_export_")
        self._tmp_build = None

    def read_version(self):
        text = _read(os.path.join(self.src, "include", PROF.package,
                                  "version.hpp"))
        vals = {}
        for key in ("MAJOR", "MINOR", "PATCH"):
            m = re.search(r"#define\s+%s%s\s+(\d+)"
                          % (PROF.version_macro_prefix, key), text)
            if not m:
                raise SystemExit("version.hpp 缺 %s%s"
                                 % (PROF.version_macro_prefix, key))
            vals[key] = m.group(1)
        return "%s.%s.%s" % (vals["MAJOR"], vals["MINOR"], vals["PATCH"])

    # -- 构建缓存继承（32/64 位矩阵） -------------------------------------
    def _read_build_cache_flags(self):
        """从 --build-dir 的 CMakeCache.txt 读 C/CXX 编译旗标（含 -m32）。

        返回可直接追加到下游 cmake 的 -D 参数列表；缓存缺失/无旗标时为空，
        保持旧行为（单架构 CI 不变）。
        """
        if not self.build_dir:
            return []
        cache = os.path.join(self.build_dir, "CMakeCache.txt")
        if not os.path.isfile(cache):
            return []
        parsed = _parse_build_cache(cache)
        if parsed is None:
            return []
        flags, coverage = parsed
        cxx_flags = flags.get("CMAKE_CXX_FLAGS", "")
        c_flags = flags.get("CMAKE_C_FLAGS", "")
        # 覆盖率构建的 --coverage 由顶层 CMake 直接拼进（非 cache）CXX 旗标，
        # 下游消费者不会自动继承；安装的静态库带 gcov 插桩，若下游不用
        # --coverage 链接会缺 __gcov_* 符号（all-gates 实证）。按 cache 开关补上。
        if coverage and "--coverage" not in cxx_flags:
            cxx_flags = (cxx_flags + " --coverage").strip()
        # Windows/MSVC 适配（task-48）：外层矩阵用 -DCMAKE_CXX_FLAGS=/O1//O2
        # 显式覆盖 CMake 默认 /EHsc；语义见 _with_msvc_required_flags。
        cxx_flags = _with_msvc_required_flags(self.cxx, cxx_flags)
        args = []
        if cxx_flags:
            args.append("-DCMAKE_CXX_FLAGS=" + cxx_flags)
        if c_flags:
            args.append("-DCMAKE_C_FLAGS=" + c_flags)
        return args

    # -- cmake helpers ---------------------------------------------------
    def cmake(self):
        return find_cmake()

    def cmake_version(self):
        return _cmake_version(self.cmake())

    def run_cmd(self, cmd, cwd=None, timeout=900):
        return _run(cmd, timeout=timeout, cwd=cwd)

    # -- 1) 构建目录（无则临时 configure + 构建库目标） ------------------
    def cmake_configure(self, cmake, src_dir, build_dir, extra_args):
        # 新老 cmake 的 -S/-B 兼容统一在 gate.proc.cmake_configure。
        return _cmake_configure(cmake, src_dir, build_dir, extra_args)

    def prepare_build(self):
        if self.build_dir and os.path.isfile(
                os.path.join(self.build_dir, "cmake_install.cmake")):
            return True, ""
        if not self.do_build:
            return False, "未提供构建目录且禁止临时构建"
        cmake = self.cmake()
        if not cmake:
            return False, "环境缺 cmake"
        tmp = os.path.join(self._tmp, "build")
        os.makedirs(tmp)
        self._tmp_build = tmp
        cmd, cwd = self.cmake_configure(
            cmake, self.src, tmp,
            ["-DCXX14_BUILD_TESTS=OFF", "-DCXX14_ENABLE_INSTALL=ON",
             "-DCMAKE_BUILD_TYPE=Release"])
        rc, out = self.run_cmd(cmd, cwd=cwd)
        if rc != 0:
            return False, "临时 configure 失败（rc=%d）：%s" % (rc, out[-600:])
        build_cmd = [cmake, "--build", tmp, "--target", "cxx14_smart_ptr"]
        if self.cmake_version() >= (3, 12):
            build_cmd += ["-j", "4"]
        rc, out = self.run_cmd(build_cmd)
        if rc != 0:
            return False, "临时构建库目标失败（rc=%d）：%s" % (rc, out[-600:])
        self.build_dir = tmp
        return True, ""

    # -- 2) install ------------------------------------------------------
    def do_install(self, prefix):
        install_script = os.path.join(self.build_dir, "cmake_install.cmake")
        if not os.path.isfile(install_script):
            return False, "构建目录缺 cmake_install.cmake（未配置 install 规则）"
        cmake = self.cmake()
        cmd = [cmake, "-DCMAKE_INSTALL_PREFIX=" + prefix, "-P", install_script]
        rc, out = self.run_cmd(cmd, cwd=self.build_dir)
        if rc != 0:
            return False, "install 失败（rc=%d）：%s" % (rc, out[-800:])
        return True, ""

    # -- 3) 安装树校验 ---------------------------------------------------
    def find_one(self, prefix, pattern):
        matches = glob.glob(os.path.join(prefix, pattern), recursive=True)
        return matches[0] if matches else ""

    def verify_install_tree(self, prefix):
        """安装树端到端校验：头文件树/静态库/CMake 包/许可/派生头声明。"""
        inc = os.path.join(prefix, "include", "cxx14", "cxx14.hpp")
        self.check(os.path.isfile(inc), "安装树缺 include/cxx14/cxx14.hpp")
        # 安装树 include/ 下只允许头文件（源码分发元数据不得进安装树）。
        self.verify_include_headers_only(prefix)
        lib = (self.find_one(prefix, "**/libcxx14_smart_ptr.a") or
               self.find_one(prefix, "**/cxx14_smart_ptr.lib") or
               self.find_one(prefix, "**/*cxx14_smart_ptr*.lib"))
        self.check(bool(lib), "安装树缺 cxx14 静态库（libcxx14_smart_ptr.a/.lib）")
        self._verify_cmake_package(prefix)
        self._verify_licenses(prefix)
        self._verify_derived_headers(prefix)

    def _verify_cmake_package(self, prefix):
        """校验导出目标/包配置/版本兼容文件，并与 version.hpp 的版本对账。"""
        cfg_dir = ""
        target_files = glob.glob(os.path.join(
            prefix, "**", "cxx14Targets.cmake"), recursive=True)
        self.check(bool(target_files), "安装树缺 cxx14Targets.cmake")
        if target_files:
            cfg_dir = os.path.dirname(target_files[0])
            targets_text = _read(target_files[0])
            self.check("cxx14::cxx14" in targets_text,
                       "导出目标缺 cxx14::cxx14")
            self.check("cxx14::algorithm" in targets_text,
                       "导出目标缺模块目标 cxx14::algorithm")
        config = os.path.join(cfg_dir, "cxx14-config.cmake") if cfg_dir else ""
        version_file = (os.path.join(cfg_dir, "cxx14-config-version.cmake")
                        if cfg_dir else "")
        self.check(bool(config) and os.path.isfile(config),
                   "安装树缺 cxx14-config.cmake")
        self.check(bool(version_file) and os.path.isfile(version_file),
                   "安装树缺 cxx14-config-version.cmake")
        if version_file:
            vt = _read(version_file)
            self.check("PACKAGE_VERSION" in vt and self.version in vt,
                       "版本文件未写入 version.hpp 的版本号 %s" % self.version)
        if config:
            ct = _read(config)
            self.check("cxx14Targets.cmake" in ct,
                       "cxx14-config.cmake 未 include 导出目标文件")

    def _verify_licenses(self, prefix):
        """安装树必须分发 COPYING3/COPYING.RUNTIME/LICENSE，且 RUNTIME 是 RLE。"""
        lic_dir = self.find_one(prefix, "**/cxx14/COPYING3")
        lic_dir = os.path.dirname(lic_dir) if lic_dir else ""
        for name in ("COPYING3", "COPYING.RUNTIME", "LICENSE"):
            self.check(bool(lic_dir) and os.path.isfile(os.path.join(lic_dir,
                                                                   name)),
                       "安装树缺许可文件：%s（再分发丢 GPLv3+RLE）" % name)
        if lic_dir:
            rle = _read(os.path.join(lic_dir, "COPYING.RUNTIME"))
            self.check("GCC RUNTIME LIBRARY EXCEPTION" in rle,
                       "安装的 COPYING.RUNTIME 不是 RLE 文本")

    def _verify_derived_headers(self, prefix):
        """安装后的派生头文件必须保留许可声明（防 install 规则裁剪头文件）。"""
        for rel in DERIVED_PROBE_FILES:
            path = os.path.join(prefix, rel)
            text = _read(path)
            self.check(bool(text), "安装树缺派生头文件：%s" % rel)
            if text:
                for mark in ("Free Software Foundation",
                             "GNU General Public License",
                             "GCC Runtime Library Exception", "COPYING3",
                             "COPYING.RUNTIME"):
                    self.check(mark in text,
                               "安装后的派生头文件丢失许可声明（%s）：%s"
                               % (mark, rel))

    # -- 3b) 安装树 include/ 只允许头文件（P1-3 防回归） -----------------
    def verify_include_headers_only(self, prefix):
        """安装树 include/ 下只允许 .hpp（兼容 .h）；任何其它文件 → FAIL。

        源码树 include/ 内嵌 19 个 CMakeLists.txt 与 2 个 README.md 是**有意的
        源码分发形态**（CMake < 3.13 的 install(TARGETS) 必须与目标定义同目录），
        它们必须被 cmake/cxx14_install.cmake 的 PATTERN ... EXCLUDE 排除，不能
        污染安装树/打包器资产。README.md / CMakeLists.txt / 其它扩展名都按违规
        列出路径；同时要求至少有一个头文件，避免"空安装树也 PASS"。
        """
        inc_root = os.path.join(prefix, "include")
        if not self.check(os.path.isdir(inc_root),
                          "安装树缺 include/ 目录：%s" % inc_root):
            return
        headers = 0
        bad = []
        for dirpath, dirnames, filenames in os.walk(inc_root):
            dirnames.sort()
            for name in sorted(filenames):
                path = os.path.join(dirpath, name)
                rel = os.path.relpath(path, prefix).replace(os.sep, "/")
                if name.lower().endswith(ALLOWED_INSTALL_HEADER_EXTS):
                    headers += 1
                else:
                    bad.append(rel)
        self.check(headers > 0,
                   "安装树 include/ 下没有任何头文件（install 规则漏装？）")
        if bad:
            shown = "，".join(bad[:20])
            if len(bad) > 20:
                shown += "（仅列前 20 个）"
            self.check(False,
                       "安装树 include/ 含 %d 个非头文件（只允许 .hpp/.h）：%s"
                       "——install(DIRECTORY ... PATTERN \"CMakeLists.txt\"/"
                       "\"README.md\" EXCLUDE) 漏排除；契约见 "
                       "docs/source-distribution.md" % (len(bad), shown))

    # -- 4) 下游消费者：find_package + 编译 + 运行 ----------------------
    def _configure_downstream(self, cmake, con_dir, prefix, extra_args):
        """下游工程公共步骤：建 build 目录 + configure（安装包 prefix、继承
        构建架构旗标）；返回 (build, rc, out)。"""
        build = os.path.join(con_dir, "build")
        os.makedirs(build)
        cmd, cwd = self.cmake_configure(
            cmake, con_dir, build,
            ["-DCMAKE_PREFIX_PATH=" + prefix] + list(extra_args)
            + list(self.inherited_flags))
        return build, self.run_cmd(cmd, cwd=cwd)

    def run_consumer(self, prefix):
        cmake = self.cmake()
        con_dir = os.path.join(self._tmp, "consumer")
        os.makedirs(con_dir)
        _write(os.path.join(con_dir, "CMakeLists.txt"),
               CONSUMER_CMAKE.replace("@VERSION@", self.version))
        _write(os.path.join(con_dir, "main.cpp"), CONSUMER_MAIN)
        build, (rc, out) = self._configure_downstream(
            cmake, con_dir, prefix,
            ["-DCMAKE_CXX_COMPILER=" + self.cxx, "-DCMAKE_BUILD_TYPE=Release"])
        if not self.check(rc == 0, "下游 find_package(cxx14 %s) 失败（rc=%d）：%s"
                          % (self.version, rc, out[-700:])):
            return
        rc, out = self.run_cmd([cmake, "--build", build], cwd=build)
        if not self.check(rc == 0, "下游链接/编译失败（rc=%d）：%s"
                          % (rc, out[-700:])):
            return
        # Windows/MSVC 适配（task-55）：产物名带 .exe；多配置生成器（VS/Ninja
        # Multi-Config）把产物放在 <build>/<Config>/ 下（win11 实测 ctest 假红：
        # 找不到无后缀的 cxx14_consumer）。按优先级探测候选路径。
        _base = os.path.join(build, "cxx14_consumer")
        _cands = [_base + ".exe", _base]
        for _cfg in ("Debug", "Release", "RelWithDebInfo", "MinSizeRel"):
            _cands.append(os.path.join(build, _cfg, "cxx14_consumer.exe"))
            _cands.append(os.path.join(build, _cfg, "cxx14_consumer"))
        exe = next((c for c in _cands if os.path.isfile(c)), _cands[0])
        self.check(os.path.isfile(exe), "下游可执行文件未生成：%s" % exe)
        if not os.path.isfile(exe):
            return
        rc, out = self.run_cmd([exe], cwd=build, timeout=120)
        self.check(rc == 0, "下游运行失败（rc=%d）：%s" % (rc, out[-400:]))
        self.check(("cxx14-content-version=%s" % self.version) in out,
                   "下游读到的编译期版本号与 version.hpp 不一致（输出：%s）"
                   % out.strip()[:200])
        self.check("cxx14-module-string=" in out,
                   "下游未取到 smart_ptr_module_version()（输出：%s）"
                   % out.strip()[:200])

    def run_version_mismatch(self, prefix):
        """find_package(cxx14 999.0) 必须失败（版本文件不得说谎）。"""
        cmake = self.cmake()
        con_dir = os.path.join(self._tmp, "version_mismatch")
        os.makedirs(con_dir)
        _write(os.path.join(con_dir, "CMakeLists.txt"), VERSION_MISMATCH_CMAKE)
        build = os.path.join(con_dir, "build")
        os.makedirs(build)
        cmd, cwd = self.cmake_configure(
            cmake, con_dir, build,
            ["-DCMAKE_PREFIX_PATH=" + prefix] + list(self.inherited_flags))
        rc, out = self.run_cmd(cmd, cwd=cwd)
        self.check(rc != 0,
                   "find_package(cxx14 999.0) 竟然成功（版本兼容文件说谎）")
        self.check(("version" in out.lower() or "999" in out),
                   "版本不匹配失败原因不是版本检查：%s" % out[-300:])

    # -- 主体 ------------------------------------------------------------
    def run(self):
        ok, err = self.prepare_build()
        if not ok:
            self.add("环境错误：" + err)
            return self.finish(env_error=True)
        prefix = os.path.join(self._tmp, "prefix")
        ok, err = self.do_install(prefix)
        if not ok:
            self.add(err)
            return self.finish()
        self.verify_install_tree(prefix)
        if self.do_build:
            self.run_consumer(prefix)
            self.run_version_mismatch(prefix)
        return self.finish()

    def finish(self, env_error=False):
        return self.report(
            "install_export_guard（install 树/包配置/许可/"
            "下游 find_package+编译+运行/版本兼容）",
            _GATE_MODE,
            "cxx14 %s 安装包 + find_package(cxx14) 下游真编译/真运行"
            % self.version,
            env_error=env_error)

    def cleanup(self):
        shutil.rmtree(self._tmp, ignore_errors=True)


_GATE_MODE = True


# ---------------------------------------------------------------------------
# selftest：合成安装前缀，验证「安装树校验」能真实判 FAIL / PASS
# （不做真实构建；下游消费者由 --build-dir 的真实 CTest 用例覆盖）
# ---------------------------------------------------------------------------
GOOD_TARGETS = ("# cxx14Targets.cmake\n"
                "add_library(cxx14::cxx14 STATIC IMPORTED)\n"
                "add_library(cxx14::algorithm INTERFACE IMPORTED)\n")
GOOD_CONFIG = "# cxx14-config.cmake\ninclude(\"${CMAKE_CURRENT_LIST_DIR}/cxx14Targets.cmake\")\n"
GOOD_VERSION = ("set(PACKAGE_VERSION \"8.1.0\")\n"
                "if(PACKAGE_VERSION VERSION_LESS PACKAGE_FIND_VERSION)\n"
                "  set(PACKAGE_VERSION_COMPATIBLE FALSE)\n"
                "endif()\n")
DERIVED_TEXT = ("// Copyright (C) 2007-2016 Free Software Foundation, Inc.\n"
                "// GNU General Public License\n"
                "// GCC Runtime Library Exception\n"
                "// COPYING3 / COPYING.RUNTIME\n")


def make_prefix(base, name, *, drop_module_target=False, drop_license=False,
                strip_derived=False, drop_version_file=False,
                stray_non_header=False):
    prefix = os.path.join(base, name)
    _write(os.path.join(prefix, "include", "cxx14", "cxx14.hpp"), "// x\n")
    _write(os.path.join(prefix, "include", "cxx14", "smart_ptr",
                        "unique_ptr.hpp"),
           DERIVED_TEXT if not strip_derived else "// stripped\n")
    for rel in DERIVED_PROBE_FILES[1:]:
        _write(os.path.join(prefix, rel), DERIVED_TEXT)
    if stray_non_header:
        # 模拟 install 规则漏排除：源码分发元数据混入安装树 include/。
        _write(os.path.join(prefix, "include", "cxx14", "README.md"),
               "# 源码分发元数据，不应进安装树\n")
        _write(os.path.join(prefix, "include", "cxx14", "detail", "platform",
                            "CMakeLists.txt"), "# 不应进安装树\n")
    _write(os.path.join(prefix, "lib", "libcxx14_smart_ptr.a"), "")
    cfg = os.path.join(prefix, "lib", "cmake", "cxx14")
    targets = GOOD_TARGETS
    if drop_module_target:
        targets = GOOD_TARGETS.replace(
            "add_library(cxx14::algorithm INTERFACE IMPORTED)\n", "")
    _write(os.path.join(cfg, "cxx14Targets.cmake"), targets)
    _write(os.path.join(cfg, "cxx14-config.cmake"), GOOD_CONFIG)
    if not drop_version_file:
        _write(os.path.join(cfg, "cxx14-config-version.cmake"),
               GOOD_VERSION)
    lic = os.path.join(prefix, "share", "cxx14")
    if not drop_license:
        _write(os.path.join(lic, "COPYING3"), "GNU GENERAL PUBLIC LICENSE\n")
        _write(os.path.join(lic, "COPYING.RUNTIME"),
               "GCC RUNTIME LIBRARY EXCEPTION\n")
        _write(os.path.join(lic, "LICENSE"), "# license\n")
    return prefix


def run_selftest():
    base = tempfile.mkdtemp(prefix="cxx14_install_export_selftest_")
    # 合成最小仓库骨架（Guard 需要 include/cxx14/version.hpp）
    repo = os.path.join(base, "repo")
    _write(os.path.join(repo, "src", "include", "cxx14", "version.hpp"),
           "#define CXX14_VERSION_MAJOR 8\n"
           "#define CXX14_VERSION_MINOR 1\n"
           "#define CXX14_VERSION_PATCH 0\n")
    prefix_base = os.path.join(base, "prefixes")
    os.makedirs(prefix_base)
    failures = []

    def expect(prefix, want_fail, label):
        g = Guard(repo, do_build=False)
        g.verify_install_tree(prefix)
        v = g.violations
        if want_fail and not v:
            failures.append("安装树「%s」未被判 FAIL（假绿）" % label)
        if not want_fail and v:
            failures.append("合规安装树「%s」被误判 FAIL：%s" % (label, v[:3]))

    try:
        expect(make_prefix(prefix_base, "good"), False, "完整安装树")
        expect(make_prefix(prefix_base, "no_module_target",
                           drop_module_target=True), True,
               "导出目标缺模块目标")
        expect(make_prefix(prefix_base, "no_license", drop_license=True), True,
               "缺许可文件")
        expect(make_prefix(prefix_base, "stripped", strip_derived=True), True,
               "安装后派生头丢许可声明")
        expect(make_prefix(prefix_base, "no_version", drop_version_file=True), True,
               "缺版本兼容文件")
        expect(make_prefix(prefix_base, "stray_non_header",
                           stray_non_header=True), True,
               "include/ 混入 README.md/CMakeLists.txt 等非头文件")
    finally:
        shutil.rmtree(base, ignore_errors=True)

    if failures:
        print("SELFTEST FAIL")
        for item in failures:
            print("  - %s" % item)
        return 1
    print("SELFTEST PASS（6/6：完整树 PASS；缺模块目标/缺许可/头文件剥声明/"
          "缺版本文件/include 混入非头文件 均真实 FAIL）")
    return 0


def main():
    def make_guard(repo, args):
        global _GATE_MODE
        _GATE_MODE = bool(args.gate)
        return Guard(repo, args.build_dir, args.cxx,
                     do_build=not args.no_build)

    return guard_main(
        "install/export 包端到端门禁（find_package(cxx14) 下游真编译）",
        make_guard, run_selftest,
        lambda parser: parser.add_argument(
            "--no-build", action="store_true",
            help="只校验安装树（不做下游构建；调试用）"))


if __name__ == "__main__":
    sys.exit(main())
