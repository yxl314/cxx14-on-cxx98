"""toolchain 单测：别名解析、位数/优化旗标单一来源、生成器与 shell 链。"""

from __future__ import absolute_import

import sys

from runtests import toolchain
from runtests.toolchain import GNU, MSVC, Toolchain


def test_resolve_cxx_aliases_map_to_drivers():
    for alias, exe in (("g++", "g++"), ("gcc", "gcc"),
                       ("clang++", "clang++"), ("clang", "clang")):
        tc, err = toolchain.resolve_cxx(alias, 64)
        assert err is None and tc.exe == exe and tc.family == GNU


def test_resolve_cxx_cl_is_msvc_x64():
    tc, err = toolchain.resolve_cxx("cl", 64)
    assert err is None and tc.family == MSVC and tc.exe == "cl"


def test_resolve_cxx_cl32_is_msvc_x86():
    tc, err = toolchain.resolve_cxx("cl32", 32)
    assert err is None and tc.family == MSVC and tc.bits == 32


def test_resolve_cxx_rejects_bits_conflict_with_alias():
    tc, err = toolchain.resolve_cxx("cl32", 64)
    assert tc is None and "冲突" in err


def test_resolve_cxx_accepts_absolute_path_for_wrappers():
    tc, err = toolchain.resolve_cxx(sys.executable, 64)
    assert err is None and tc.exe == sys.executable


def test_resolve_cxx_rejects_unknown_bare_name():
    tc, err = toolchain.resolve_cxx("icc-not-here", 64)
    assert tc is None and "未知编译器别名" in err


def test_resolve_cxx_rejects_missing_path():
    tc, err = toolchain.resolve_cxx("/no/such/cxx", 64)
    assert tc is None and "不存在" in err


def test_opt_flag_gnu_family_is_dash_uppercase_n():
    assert [toolchain.opt_flag(GNU, n) for n in range(4)] == \
        ["-O0", "-O1", "-O2", "-O3"]


def test_opt_flag_msvc_maps_without_inventing_switches():
    # MSVC 没有 /O0 与 /O3：0→/Od、1→/O1、2/3→/O2（不得拼出 /O3）
    assert [toolchain.opt_flag(MSVC, n) for n in range(4)] == \
        ["/Od", "/O1", "/O2", "/O2"]


def test_flags_release_unix_single_source():
    assert toolchain.flags_release(GNU, 2) == "-O2 -DNDEBUG"


def test_flags_release_msvc_keeps_crt_flag():
    text = toolchain.flags_release(MSVC, 3)
    # 覆盖 *_FLAGS_RELEASE 必须自带 CRT 运行时旗标（四机验证报告教训）
    assert "/MD" in text and "/O2" in text and "/DNDEBUG" in text


def test_bits_defines_32bit_sets_three_flags():
    got = toolchain.bits_defines(GNU, 32)
    assert got == {"CMAKE_C_FLAGS": "-m32", "CMAKE_CXX_FLAGS": "-m32",
                   "CMAKE_EXE_LINKER_FLAGS": "-m32"}


def test_bits_defines_64bit_is_empty():
    assert toolchain.bits_defines(GNU, 64) == {}


def test_bits_defines_msvc_does_not_emit_m32():
    assert toolchain.bits_defines(MSVC, 32) == {}


def test_pick_generator_prefers_ninja():
    assert toolchain.pick_generator(GNU, plat="unix", ninja=True) == "Ninja"


def test_pick_generator_unix_without_ninja_is_makefiles():
    assert toolchain.pick_generator(GNU, plat="unix", ninja=False) == \
        "Unix Makefiles"


def test_pick_generator_win_msvc_without_ninja_is_nmake():
    assert toolchain.pick_generator(MSVC, plat="win", ninja=False) == \
        "NMake Makefiles"


def test_parallel_args_ninja_uses_j():
    assert toolchain.parallel_args("Ninja", 4) == ["-j4"]


def test_parallel_args_makefiles_pass_through_double_dash():
    assert toolchain.parallel_args("Unix Makefiles", 3) == ["--", "-j3"]


def test_parallel_args_msbuild_uses_slash_m():
    assert toolchain.parallel_args("Visual Studio 17 2022", 6) == \
        ["--", "/m:6"]


def test_parallel_args_nmake_is_serial():
    assert toolchain.parallel_args("NMake Makefiles", 8) == []


def test_build_command_multi_config_adds_release():
    cmd = toolchain.build_command("cmake", "Visual Studio 17 2022", 4, "b")
    assert "--config" in cmd and "Release" in cmd and "--" in cmd


def test_build_command_single_config_no_release_flag():
    cmd = toolchain.build_command("cmake", "Ninja", 2, "b")
    assert "--config" not in cmd and cmd[-1] == "-j2"


def test_shell_chain_windows_uses_call_and_cmd():
    cmd = toolchain.shell_chain("vcvarsall.bat x64", ["cmake", ".."],
                                plat="win")
    assert cmd[0] == "cmd" and cmd[1] == "/c"
    assert cmd[2].startswith("call vcvarsall.bat x64 && ")


def test_shell_chain_unix_sources_hook_in_same_shell():
    cmd = toolchain.shell_chain("./env.sh", ["cmake", "-DX=A B", ".."],
                                plat="unix")
    assert cmd[0] == "bash" and cmd[1] == "-c"
    body = cmd[2]
    assert body.startswith("set -e; . ./env.sh && ")
    # 含空格的 -D 值必须整体引用，否则 cmake 只收到半截
    assert "'-DX=A B'" in body


def test_display_cmd_quotes_spaces():
    text = toolchain.display_cmd(["cmake", "-DX=A B", ".."], plat="unix")
    assert "'-DX=A B'" in text


def test_shell_chain_msvc_hook_is_same_process_as_cmake():
    # 关键不变式：hook 与 cmake 必须落在同一条 shell 串里（否则 vcvars
    # 环境丢失，实测就是 w7/w11 上 cl 整批 configure 失败的根因）
    body = toolchain.shell_chain("h.bat", ["cmake", ".."], plat="win")[2]
    assert "&&" in body and body.index("h.bat") < body.index("cmake")


def test_have_tool_finds_existing_executable():
    assert toolchain.have_tool(sys.executable) is True


def test_have_tool_missing_name_is_false():
    assert toolchain.have_tool("definitely-not-a-tool-xyz") is False


def test_compiler_version_line_never_raises():
    text = toolchain.compiler_version_line("/no/such/compiler")
    assert text.startswith("<unknown")


def test_toolchain_is_msvc_flag():
    assert Toolchain("cl", "cl", MSVC, 64).is_msvc is True
    assert Toolchain("g++", "g++", GNU, 64).is_msvc is False


# ---- cmake 版本分流：--build 并行形态（u16×cmake3.5.1 实测教训） ----

def test_parallel_args_old_cmake_ninja_falls_back_to_dashdash_j():
    """cmake<3.8 不认 `--build -jN`（`Unknown argument -j2` 全格 build
    rc=1）：Ninja 退到原生透传尾段，与已验证的 Makefiles 分支同构。"""
    assert toolchain.parallel_args("Ninja", 2, (3, 5, 1)) == ["--", "-j2"]
    assert toolchain.parallel_args("Ninja", 4, (3, 7)) == ["--", "-j4"]
    assert toolchain.parallel_args("Unix Makefiles", 2, (3, 5)) == \
        ["--", "-j2"]
    # nmake 无并行不假并行；msbuild 保持 -- /m:N（与版本无关）
    assert toolchain.parallel_args("NMake Makefiles", 8, (3, 5)) == []
    assert toolchain.parallel_args("Visual Studio 17 2022", 6, (3, 5)) == \
        ["--", "/m:6"]


def test_parallel_args_modern_cmake_keeps_native_j():
    assert toolchain.parallel_args("Ninja", 2, (3, 8)) == ["-j2"]
    assert toolchain.parallel_args("Ninja", 4, (4, 2)) == ["-j4"]
    assert toolchain.parallel_args("Ninja", 4) == ["-j4"]   # 版本未知=现代面


def test_build_command_threads_cmake_ver_to_build_tail():
    assert toolchain.build_command("cmake", "Ninja", 2, "b", (3, 5, 1)) == \
        ["cmake", "--build", ".", "--", "-j2"]
    assert toolchain.build_command("cmake", "Ninja", 2, "b", (4, 2)) == \
        ["cmake", "--build", ".", "-j2"]
