"""--san 通道专项单测：旗标拼接、linker 注入、命名后缀、MSVC 拒绝、state、env 注入。

覆盖 lead 任务书列出的六个口径点（+ cli 面），全部打桩不碰真编译器。
"""

from __future__ import absolute_import

import os

from conftest import RecordingExecutor, make_combo, make_tc

from runtests import builder, cli, combos, runner, toolchain
from runtests import state as state_mod
from runtests.toolchain import GNU, MSVC


# ---- 旗标拼接（toolchain 单一来源） ----

def test_parse_san_normalises_order_case_and_dups():
    assert toolchain.parse_san("") == ((), None)
    assert toolchain.parse_san(None) == ((), None)
    assert toolchain.parse_san("asan") == (("asan",), None)
    # 书写顺序不漂移：恒按 SAN_ORDER 规范化（旗标串/目录可跨调用对账）
    assert toolchain.parse_san("ubsan,asan") == (("asan", "ubsan"), None)
    assert toolchain.parse_san(" ASAN , asan ") == (("asan",), None)


def test_parse_san_rejects_bad_values():
    got, err = toolchain.parse_san("lsan")
    assert got is None and "不在允许集合" in err
    got2, err2 = toolchain.parse_san("asan,tsan")
    assert got2 is None and "tsan" in err2
    got3, err3 = toolchain.parse_san(",")
    assert got3 is None and "空" in err3


def test_san_flag_strings_follow_subset():
    assert toolchain.san_compile_flags(("asan", "ubsan")) == \
        "-fsanitize=address,undefined -fno-omit-frame-pointer -g"
    assert toolchain.san_compile_flags(("ubsan",)) == \
        "-fsanitize=undefined -fno-omit-frame-pointer -g"
    assert toolchain.san_compile_flags(()) == ""
    # linker 注入 = 同一条 -fsanitize 串（asan 漏 linker 是经典坑）
    assert toolchain.san_linker_flags(("asan", "ubsan")) == \
        "-fsanitize=address,undefined"
    assert toolchain.san_linker_flags(("asan",)) == "-fsanitize=address"
    assert toolchain.san_linker_flags(()) == ""


def test_flags_release_san_appends_after_base_flags():
    assert toolchain.flags_release_san(GNU, 2, ("asan", "ubsan")) == (
        "-O2 -DNDEBUG -fsanitize=address,undefined "
        "-fno-omit-frame-pointer -g")
    assert toolchain.flags_release_san(GNU, 1, ("ubsan",)) == (
        "-O1 -DNDEBUG -fsanitize=undefined -fno-omit-frame-pointer -g")
    # 无 san = 原行为逐字节不变（普通格不许被顺手改动）
    assert toolchain.flags_release_san(GNU, 0) == "-O0 -DNDEBUG"
    assert toolchain.flags_release_san(GNU, 3, ()) == "-O3 -DNDEBUG"


def test_flags_release_san_msvc_is_rejected():
    import pytest
    with pytest.raises(ValueError) as einfo:
        toolchain.flags_release_san(MSVC, 2, ("asan",))
    text = str(einfo.value)
    assert "MSVC" in text and "--san" in text        # 中文错误、承诺面话术
    assert toolchain.flags_release_san(MSVC, 2) == "/MD /O2 /DNDEBUG"


# ---- 命名后缀与反解析（san 格目录必须与普通格分开） ----

def test_combo_name_san_suffix_only_when_on():
    assert combos.combo_name("g++", 64, 2) == "g++-64-O2"
    assert combos.combo_name("g++", 64, 2, ("asan",)) == "g++-64-O2-san"
    assert combos.combo_name("g++", 64, 2, ("asan", "ubsan")) == \
        "g++-64-O2-san"
    assert combos.Combo("g++", 64, 2, san=["ubsan"]).as_dict()["san"] == \
        ["ubsan"]


def test_parse_combo_names_san_roundtrip_and_placeholder():
    got, err = combos.parse_combo_names("clang++-64-O2-san")
    assert err is None and got[0].name == "clang++-64-O2-san"
    # 名字只带开关位：子集按全集占位（真值在 state.json），目录名可往返
    assert got[0].san == toolchain.SAN_ORDER
    bad, err2 = combos.parse_combo_names("g++-64-O2-sanx")
    assert bad is None and "不合规" in err2


def test_parse_combo_names_explicit_san_relocates_plain_name():
    got, err = combos.parse_combo_names("g++-64-O2", san=("asan",))
    assert err is None and got[0].name == "g++-64-O2-san"
    assert got[0].san == ("asan",)


def test_resolve_combos_san_cell_is_a_separate_combo():
    got, err = combos.resolve_combos(cxx="g++,clang++", bits="64", opt="2",
                                     san=("asan", "ubsan"))
    assert err is None
    assert [c.name for c in got] == ["g++-64-O2-san", "clang++-64-O2-san"]
    plain, _e = combos.resolve_combos(cxx="g++", bits="64", opt="2")
    san_cell = got[0]
    # 同 cc/bits/opt：san 格 ≠ 普通格（相等判同目录 = 假绿/假红之源）
    assert san_cell != plain[0] and plain[0] != san_cell
    assert san_cell.name != plain[0].name


# ---- configure 参数面：linker 同步注入 ----

def test_cmake_args_san_cell_injects_compile_and_linker():
    args = builder.cmake_args_for(make_combo(san=("asan", "ubsan")),
                                  make_tc())
    release = [a for a in args
               if a.startswith("-DCMAKE_CXX_FLAGS_RELEASE=")][0]
    assert release == ("-DCMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG "
                       "-fsanitize=address,undefined "
                       "-fno-omit-frame-pointer -g")
    assert "-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined" in args


def test_cmake_args_san_32bit_merges_single_linker_define():
    """-m32 与 -fsanitize 必须合并成一个 -DCMAKE_EXE_LINKER_FLAGS：
    重复同名 -D 后者覆盖前者，-m32 会静默丢（编译过链接炸的变体坑）。"""
    args = builder.cmake_args_for(make_combo(bits=32, san=("asan", "ubsan")),
                                  make_tc())
    linker = [a for a in args if a.startswith("-DCMAKE_EXE_LINKER_FLAGS=")]
    assert linker == ["-DCMAKE_EXE_LINKER_FLAGS=-m32 "
                      "-fsanitize=address,undefined"]
    assert "-DCMAKE_C_FLAGS=-m32" in args


# ---- state.json：san 字段（白名单登记 + make_state 记录） ----

def test_state_roundtrips_san_field(tmp_path):
    state_mod.write_state(str(tmp_path), {
        "combo": "g++-64-O2-san", "cxx": "g++", "bits": 64, "opt": 2,
        "san": ["asan", "ubsan"], "generator": "Ninja", "src_id": "abc",
        "built_utc": "2026-01-01T00:00:00Z", "rc": {"cfg": 0, "build": 0}})
    assert state_mod.read_state(str(tmp_path))["san"] == ["asan", "ubsan"]


def test_make_state_records_san_subset_and_flags(tmp_path, monkeypatch):
    monkeypatch.setattr(state_mod, "source_id", lambda root: "sid")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    combo = make_combo(opt=1, san=("asan", "ubsan"))
    res = builder.BuildResult(combo, str(tmp_path), make_tc())
    st = builder.make_state(combo, make_tc(), "cmake", "Ninja", "ON", [],
                            res, str(tmp_path))
    assert st["san"] == ["asan", "ubsan"]
    assert "-fsanitize=address,undefined" in st["flags_release"]


# ---- runner：sanitizer env 注入（仅 san 格、仅 linux） ----

def test_san_env_linux_injects_and_keeps_existing_values():
    got = runner.san_env(("asan",),
                         env={"ASAN_OPTIONS": "suppressions=a.txt"},
                         plat="linux")
    assert got["UBSAN_OPTIONS"] == "print_stacktrace=1"
    # 用户外部已设的同名变量保留（可加 suppressions 之类）
    assert got["ASAN_OPTIONS"] == "suppressions=a.txt"


def test_san_env_off_or_non_linux_inherits():
    assert runner.san_env((), plat="linux") is None
    assert runner.san_env(("asan",), plat="win32") is None
    assert runner.san_env(("asan",), plat="darwin") is None


def test_make_task_carries_env_only_for_san_cells(monkeypatch):
    monkeypatch.setattr(runner.sys, "platform", "linux")
    san_task = runner.make_task(make_combo(san=("asan", "ubsan")),
                                "/b", "/l", "t1", [])
    assert san_task["env"]["ASAN_OPTIONS"] == "detect_leaks=1"
    assert san_task["env"]["UBSAN_OPTIONS"] == "print_stacktrace=1"
    plain_task = runner.make_task(make_combo(), "/b", "/l", "t1", [])
    assert plain_task["env"] is None


def test_executors_receive_san_env_case_and_lane(tmp_path, monkeypatch):
    monkeypatch.setattr(runner.sys, "platform", "linux")
    san_combo = make_combo(san=("asan",))
    tasks = [runner.make_task(san_combo, "/b", str(tmp_path), "t1", [])]
    ex = RecordingExecutor()
    runner.run_tasks(tasks, jobs=1, executor=ex)
    assert ex.calls[0]["env"]["ASAN_OPTIONS"] == "detect_leaks=1"
    ex2 = RecordingExecutor()
    runner.run_lanes([(san_combo, "/b/g++-64-O2-san")], str(tmp_path),
                     jobs=2, executor=ex2)
    assert ex2.calls[0]["env"]["UBSAN_OPTIONS"] == "print_stacktrace=1"
    # 普通格全程 env=None（不许被顺手注入）
    ex3 = RecordingExecutor()
    runner.run_tasks([runner.make_task(make_combo(), "/b", str(tmp_path),
                                       "t2", [])], jobs=1, executor=ex3)
    assert ex3.calls[0]["env"] is None


# ---- cli 面：--san 参数、拒绝、目录定位、记账 ----

def _stub_cmake(monkeypatch):
    monkeypatch.setattr(builder, "find_cmake", lambda: "cmake")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))


def test_build_dry_run_san_cell_shows_everything(tmp_path, capsys,
                                                 monkeypatch):
    _stub_cmake(monkeypatch)
    code = cli.main(["build", "--cxx", "clang++", "--opt", "2", "--san",
                     "asan,ubsan", "--dry-run", "--root", str(tmp_path),
                     "--builddir", str(tmp_path / "bld")])
    out = capsys.readouterr().out
    assert code == 0
    assert "san=asan,ubsan" in out                    # 启动行标注 san 通道
    assert "clang++-64-O2-san" in out                 # 组合名带后缀
    assert os.path.join(str(tmp_path / "bld"),
                        "clang++-64-O2-san") in out   # 目录与普通格分开
    assert "-fsanitize=address,undefined" in out
    assert "-fno-omit-frame-pointer -g" in out
    assert "-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined" in out
    assert not os.path.exists(str(tmp_path / "bld"))  # dry-run 不落盘红线


def test_build_san_bad_value_and_msvc_are_usage_errors(tmp_path, capsys,
                                                        monkeypatch):
    _stub_cmake(monkeypatch)
    code = cli.main(["build", "--san", "lsan", "--dry-run", "--root",
                     str(tmp_path)])
    assert code == 2 and "不在允许集合" in capsys.readouterr().out
    code2 = cli.main(["build", "--cxx", "cl", "--san", "asan", "--dry-run",
                      "--root", str(tmp_path)])
    out2 = capsys.readouterr().out
    assert code2 == 2 and "不支持 --san" in out2      # cl 面拒绝 = 中文错误


def test_test_combos_with_san_locates_san_dir(tmp_path, capsys, monkeypatch):
    """test 侧 `--combos g++-64-O2 --san …` 与 build 侧同一拼接入口，定位
    g++-64-O2-san 目录（两阶段不许漂）。"""
    bld = tmp_path / "bld-rt" / "g++-64-O2-san"
    bld.mkdir(parents=True)
    state_mod.write_state(str(bld), {
        "combo": "g++-64-O2-san", "cxx": "g++", "bits": 64, "opt": 2,
        "san": ["asan", "ubsan"], "src_id": "sid-1",
        "built_utc": "2026-01-01T00:00:00Z", "rc": {"cfg": 0, "build": 0}})
    monkeypatch.setattr(state_mod, "source_id", lambda root: "sid-1")
    monkeypatch.setattr(builder, "list_cases",
                        lambda bld_, filters=None: (["t1"], 0, ""))
    code = cli.main(["test", "--combos", "g++-64-O2", "--san", "asan,ubsan",
                     "--dry-run", "--root", str(tmp_path), "--builddir",
                     str(tmp_path / "bld-rt")])
    out = capsys.readouterr().out
    assert code == 0
    assert os.path.join(str(tmp_path / "bld-rt"),
                        "g++-64-O2-san") in out
    assert "源标识不一致" not in out


def test_discover_and_list_handle_san_cells(tmp_path, capsys):
    bld = tmp_path / "bld-rt" / "clang++-64-O2-san"
    bld.mkdir(parents=True)
    state_mod.write_state(str(bld), {
        "combo": "clang++-64-O2-san", "cxx": "clang++", "bits": 64,
        "opt": 2, "san": ["asan", "ubsan"], "generator": "Ninja",
        "src_id": "sid-1", "built_utc": "2026-01-01T00:00:00Z",
        "rc": {"cfg": 0, "build": 0}})
    found = cli.discover_combos(str(tmp_path / "bld-rt"))
    assert [c.name for c in found] == ["clang++-64-O2-san"]
    assert cli.main(["list", "--root", str(tmp_path)]) == 0
    out = capsys.readouterr().out
    assert "asan,ubsan" in out and "clang++-64-O2-san" in out
