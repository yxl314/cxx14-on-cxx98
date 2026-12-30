"""v26 批单测：clang×MSVC-ABI 的 CRT 三件套 + 点名复跑的驱动复原。

拆两个新面各成一组，全部只读事实、不碰真编译器：

A. CRT 三件套（w11 一手 build=1 四格的根修）
   判定面 = 「plat 是 win」× 「驱动 basename 属 clang 族且家族是 GNU」，
   两个事实之外不许有猜测；GNU 原生面（linux/mac 的 clang、任何机器的
   g++）必须逐字节不变。
B. 驱动复原（w11 注记：cfg 行显示裸别名）
   目录名只带短别名，`--combos` 点名复跑要能从该格 state 的 cxx_path
   把原始驱动复原回来，且四个不该复原的边界都不许复原。
"""

from __future__ import absolute_import

import os

from conftest import cli_args, make_combo, make_tc

from runtests import builder, cli, combos, state as state_mod, toolchain
from runtests.toolchain import (GNU, MSVC, MSVC_CRT_FLAGS, Toolchain,
                                driver_name, flags_release,
                                flags_release_crt, flags_release_san,
                                msvc_crt_flags)

# w11 当时的手工绕行透传串（一手取证）= 内置后的期望形态
W11_WORKAROUND = "-O%d -DNDEBUG -D_DLL -D_MT -Xclang --dependent-lib=msvcrt"


def release(combo, tc, plat, san=()):
    """走 builder 的真实拼串路径取 FLAGS_RELEASE（不自己拼，防口径漂移）。"""
    if san:
        combo = combos.Combo(combo.cxx, combo.bits, combo.opt, san)
    args = builder.cmake_args_for(combo, tc, plat=plat)
    hits = [a for a in args if a.startswith("-DCMAKE_CXX_FLAGS_RELEASE=")]
    return hits[0][len("-DCMAKE_CXX_FLAGS_RELEASE="):]


CLANG = lambda exe="clang++": Toolchain("clang++", exe, GNU, 64)


# ───────────────────────────── A. CRT 三件套 ──────────────────────────────

def test_win_clang_gets_full_crt_trio_matching_w11_workaround():
    # 逐字节对齐 w11 的手工绕行串（2/1/0 三档各验一次）
    for opt in (0, 1, 2, 3):
        got = release(combos.Combo("clang++", 64, opt), CLANG(), "win")
        assert got == W11_WORKAROUND % opt, (opt, got)


def test_linux_clang_release_untouched():
    assert release(combos.Combo("clang++", 64, 2), CLANG(), "unix") \
        == "-O2 -DNDEBUG"


def test_win_clang_cl_keeps_msvc_branch():
    # clang-cl 归 MSVC 家族分支，那边自带 /MD，不能再叠 GNU 形态的三件套
    tc = Toolchain("clang-cl", "cl", MSVC, 64)
    assert release(combos.Combo("clang-cl", 64, 2), tc, "win") \
        == "/MD /O2 /DNDEBUG"


def test_win_gcc_mingw_untouched():
    assert release(combos.Combo("g++", 64, 3), Toolchain("g++", "g++", GNU,
                                                         64), "win") \
        == "-O3 -DNDEBUG"


def test_win_clang_path_driver_and_case_variants_all_hit():
    for exe in ("/opt/llvm/bin/clang++", "C:/LLVM/bin/clang++.EXE",
                "C:\\LLVM\\bin\\clang++", "CLANG++.exe"):
        assert release(combos.Combo("clang++", 64, 2), CLANG(exe), "win") \
            == W11_WORKAROUND % 2, exe


def test_win_clang_san_order_is_opt_crt_then_sanitizer():
    got = release(combos.Combo("clang", 64, 1), Toolchain("clang", "clang",
                                                          GNU, 64),
                  "win", san=("asan",))
    assert got == ("%s -fsanitize=address -fno-omit-frame-pointer -g"
                   % (W11_WORKAROUND % 1)), got


def test_passthrough_still_wins_over_builtin_crt_string():
    # 内置值在前、透传在后 = cmake last-wins（用户可整串改写）
    args = builder.cmake_args_for(combos.Combo("clang++", 64, 2), CLANG(),
                                  plat="win",
                                  extra=["-DCMAKE_CXX_FLAGS_RELEASE=-O1"])
    hits = [a for a in args if "CXX_FLAGS_RELEASE" in a]
    assert len(hits) == 2 and hits[0] != hits[1]
    assert hits[1] == "-DCMAKE_CXX_FLAGS_RELEASE=-O1"
    assert "msvcrt" in hits[0]


def test_crt_judgement_table():
    cases = ((GNU, "clang++", "win", MSVC_CRT_FLAGS),
             (GNU, "clang", "win", MSVC_CRT_FLAGS),
             (GNU, "clang++", "unix", ""),
             (GNU, "g++", "win", ""),
             (GNU, "gcc", "win", ""),
             (MSVC, "clang-cl", "win", ""),
             (MSVC, "cl", "win", ""),
             (GNU, "", "win", ""))
    for family, exe, plat, want in cases:
        assert msvc_crt_flags(family, exe, plat) == want, (family, exe, plat)


def test_driver_name_normalises_separators_case_and_exe():
    assert driver_name("C:\\LLVM\\bin\\CLANG++.EXE") == "clang++"
    assert driver_name("/usr/bin/clang") == "clang"
    assert driver_name("clang++") == "clang++"
    assert driver_name("") == ""


def test_flags_release_base_function_zero_drift_for_gnu_and_msvc():
    # 单一来源的基函数不认平台：三件套只在带 exe/plat 的入口上出现
    assert flags_release(GNU, 2) == "-O2 -DNDEBUG"
    assert flags_release(MSVC, 2) == "/MD /O2 /DNDEBUG"
    assert flags_release_crt(GNU, 2) == "-O2 -DNDEBUG"
    assert flags_release_crt(GNU, 2, "clang++", "unix") == "-O2 -DNDEBUG"
    assert flags_release_san(GNU, 2, ("asan",)) == (
        "-O2 -DNDEBUG -fsanitize=address -fno-omit-frame-pointer -g")


def test_state_records_the_string_actually_sent(monkeypatch):
    # 账本与命令行必须同源：make_state 也吃 plat
    _stub_probes(monkeypatch)
    combo, tc = combos.Combo("clang++", 64, 2), CLANG()
    res = builder.BuildResult(combo, "/b", tc)
    got = builder.make_state(combo, tc, "cmake", "Ninja", "ON", [], res, "/r",
                             plat="win")
    assert got["flags_release"] == W11_WORKAROUND % 2
    same = builder.make_state(combo, tc, "cmake", "Ninja", "ON", [], res, "/r",
                              plat="unix")
    assert same["flags_release"] == "-O2 -DNDEBUG"


def _stub_probes(monkeypatch):
    """把 make_state 里的三个外部探针按住（版本探测/源标识都不该真跑）。"""
    monkeypatch.setattr(state_mod, "source_id", lambda root: "g1")
    monkeypatch.setattr(state_mod, "utc_stamp", lambda: "2026-12-30T00:00:00Z")
    monkeypatch.setattr(toolchain, "compiler_version_line", lambda exe: "ver")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (4, 2))


def test_build_combo_threads_plat_into_configured_flags(tmp_path, monkeypatch):
    seen = {}

    def fake(cmd, cwd, log, pre_hook=None, plat=None):
        seen.setdefault("cfg_cmd", list(cmd))       # 只看 configure 那一次
        seen.setdefault("plats", []).append(plat)
        return 0, 1.0

    monkeypatch.setattr(builder, "run_logged", fake)
    monkeypatch.setattr(builder, "precheck_artifacts",
                        lambda bld: (True, ["t1"]))
    monkeypatch.setattr(state_mod, "source_id", lambda root: "g1")
    monkeypatch.setattr(toolchain, "compiler_version_line", lambda exe: "v")
    builder.build_combo(combos.Combo("clang++", 64, 2), "/src",
                        str(tmp_path / "b"), str(tmp_path / "l"), "cmake",
                        CLANG(), generator="Ninja", plat="win")
    assert seen["plats"] == ["win", "win"]
    assert [a for a in seen["cfg_cmd"] if "CXX_FLAGS_RELEASE" in a] == [
        "-DCMAKE_CXX_FLAGS_RELEASE=%s" % (W11_WORKAROUND % 2)]
    assert state_mod.read_state(str(tmp_path / "b"))["flags_release"] == \
        W11_WORKAROUND % 2


# ─────────────────────────── B. 点名复跑驱动复原 ───────────────────────────

def write_grid(tmp_path, name, cxx_path):
    grid = tmp_path / name
    grid.mkdir(parents=True, exist_ok=True)
    state_mod.write_state(str(grid), {
        "combo": name, "cxx": cxx_path, "cxx_path": cxx_path, "bits": 64,
        "opt": 2, "rc": {"cfg": 0, "build": 0}})
    return str(grid)


def make_real_driver(tmp_path, name="g++"):
    """造一支真实存在的驱动文件（复原要求 isfile 为真）。"""
    bindir = tmp_path / "bin"
    bindir.mkdir(parents=True, exist_ok=True)
    driver = bindir / name
    driver.write_text("#!/bin/sh\n")
    os.chmod(str(driver), 0o755)
    return str(driver)


def test_recover_driver_uses_state_path_and_leaves_note(tmp_path):
    driver = make_real_driver(tmp_path)
    grid = write_grid(tmp_path, "g++-64-O2", driver)
    tc0 = make_tc(alias="g++", exe="g++")
    tc = cli.recover_driver(make_combo("g++"), tc0, grid)
    assert tc.exe == driver and tc.family == GNU and tc.bits == 64
    assert tc.notes == ["驱动按 state 复原 g++ → %s" % driver]
    assert tc0.exe == "g++" and tc0.notes == []      # 原对象不改（纯函数）


def test_recover_skips_when_no_state_or_missing_path_or_other_alias(tmp_path):
    grid = tmp_path / "g++-64-O2"
    grid.mkdir()
    tc0 = make_tc(alias="g++", exe="g++")
    assert cli.recover_driver(make_combo("g++"), tc0, str(grid)) is tc0
    # 路径不在了（换机器/卸载）→ 保持按别名解析
    write_grid(tmp_path, "g++-64-O2", str(tmp_path / "gone" / "g++"))
    assert cli.recover_driver(make_combo("g++"), tc0, str(grid)) is tc0
    # state 记的是别的编译器（目录被挪用过）→ 不复原
    other = make_real_driver(tmp_path, "clang++")
    write_grid(tmp_path, "g++-64-O2", other)
    grid2 = str(tmp_path / "g++-64-O2")
    assert cli.recover_driver(make_combo("g++"), tc0, grid2) is tc0
    # state 与本次解析本来就一致 → 无话可说
    write_grid(tmp_path, "g++-64-O2", "g++")
    assert cli.recover_driver(make_combo("g++"), tc0,
                              str(tmp_path / "g++-64-O2")) is tc0


def test_plan_toolchains_recovers_only_on_named_selection(tmp_path, capsys):
    driver = make_real_driver(tmp_path)
    write_grid(tmp_path, "g++-64-O2", driver)
    got, err = cli.plan_toolchains([make_combo("g++")], (), None,
                                   str(tmp_path), True)
    assert not err and got["g++-64-O2"].exe == driver
    # 参数展开那条路：spec 本来就在，不做复原
    got2, _err = cli.plan_toolchains([make_combo("g++")], (), None,
                                     str(tmp_path), False)
    assert got2["g++-64-O2"].exe == "g++"
    # 没给 bld_root 同样不复原（老调用形态）
    got3, _err = cli.plan_toolchains([make_combo("g++")], (), None)
    assert got3["g++-64-O2"].exe == "g++"


def test_build_plan_passes_selection_flag(monkeypatch, tmp_path):
    driver = make_real_driver(tmp_path)
    write_grid(tmp_path, "g++-64-O2", driver)
    monkeypatch.setattr(builder, "find_cmake", lambda: "cmake")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    plan, code = cli.build_plan(cli_args(["build", "--combos", "g++-64-O2",
                                       "--builddir", str(tmp_path)]))
    assert code is None and plan.toolchains["g++-64-O2"].exe == driver
    plan2, _c = cli.build_plan(cli_args(["build", "--cxx", "g++", "--opt", "2",
                                      "--builddir", str(tmp_path)]))
    assert plan2.toolchains["g++-64-O2"].exe == "g++"


def test_build_one_prints_driver_note_next_to_its_grid(monkeypatch, tmp_path,
                                                      capsys):
    driver = make_real_driver(tmp_path)
    write_grid(tmp_path, "g++-64-O2", driver)
    monkeypatch.setattr(builder, "find_cmake", lambda: "cmake")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    args = cli_args(["build", "--combos", "g++-64-O2", "--dry-run", "--root",
                  str(tmp_path), "--builddir", str(tmp_path)])
    plan, _code = cli.build_plan(args)
    rep = _report()
    _res, row = cli.build_one(args, [], plan, plan.combos[0], rep)
    out = capsys.readouterr().out
    lines = [ln for ln in out.splitlines() if ln.strip()]
    assert row is None
    # 说明必须紧跟自己那一格，且在 cfg 三行之前（先说人话再给命令）
    assert lines[0].startswith("- g++-64-O2  [")
    assert "驱动按 state 复原" in lines[1] and driver in lines[1]
    assert lines[2].strip().startswith("[cfg") and driver in lines[2]


def _report():
    from runtests import report
    return report.Report()


def test_cfg_line_shows_recovered_driver_end_to_end(monkeypatch, tmp_path,
                                                    capsys):
    # w11 报的现象：点名复跑 cfg 行退化成裸别名。整链跑一遍证明已修
    driver = make_real_driver(tmp_path)
    write_grid(tmp_path, "g++-64-O2", driver)
    monkeypatch.setattr(builder, "find_cmake", lambda: "cmake")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    assert cli.main(["build", "--combos", "g++-64-O2", "--dry-run", "--root",
                     str(tmp_path), "--builddir", str(tmp_path)]) == 0
    out = capsys.readouterr().out
    assert "-DCMAKE_CXX_COMPILER=%s" % driver in out
    assert "-DCMAKE_CXX_COMPILER=g++ " not in out


def test_named_selection_without_state_still_shows_alias(tmp_path, capsys,
                                                        monkeypatch):
    monkeypatch.setattr(builder, "find_cmake", lambda: "cmake")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    cli.main(["build", "--combos", "g++-64-O2", "--dry-run", "--root",
              str(tmp_path), "--builddir", str(tmp_path / "空")])
    out = capsys.readouterr().out
    assert "-DCMAKE_CXX_COMPILER=g++ " in out and "复原" not in out
