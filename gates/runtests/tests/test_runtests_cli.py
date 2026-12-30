"""cli 单测：参数装配、`--` 透传、dry-run 全展开、state 校验与 list/clean。"""

from __future__ import absolute_import

import os

from conftest import FakeListCases, RecordingExecutor, make_combo

from runtests import builder, cli, runner, state as state_mod


def test_split_passthrough_cuts_at_first_double_dash():
    head, extra = cli.split_passthrough(
        ["build", "--cxx", "g++", "--", "-DCMAKE_AR=/usr/bin/llvm-ar"])
    assert head == ["build", "--cxx", "g++"]
    assert extra == ["-DCMAKE_AR=/usr/bin/llvm-ar"]


def test_split_passthrough_without_marker():
    head, extra = cli.split_passthrough(["build", "--cxx", "g++"])
    assert extra == [] and head[-1] == "g++"


def test_no_cmd_prints_usage_and_exits_2(capsys):
    assert cli.main([]) == 2
    assert "usage: runtests" in capsys.readouterr().out


def test_build_dry_run_prints_every_combo(tmp_path, capsys, monkeypatch):
    monkeypatch.setattr(builder, "find_cmake", lambda: "cmake")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    code = cli.main(["build", "--cxx", "g++,clang++", "--bits", "64",
                     "--opt", "1,2", "--dry-run", "--root", str(tmp_path),
                     "--builddir", str(tmp_path / "bld")])
    out = capsys.readouterr().out
    assert code == 0
    for name in ("g++-64-O1", "g++-64-O2", "clang++-64-O1", "clang++-64-O2"):
        assert name in out
    # 红线：dry-run 绝不落盘
    assert not os.path.exists(str(tmp_path / "bld"))


def test_build_dry_run_shows_single_source_release_flags(tmp_path, capsys,
                                                         monkeypatch):
    monkeypatch.setattr(builder, "find_cmake", lambda: "cmake")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    cli.main(["build", "--cxx", "g++", "--opt", "3", "--dry-run",
              "--root", str(tmp_path), "--builddir", str(tmp_path / "b")])
    out = capsys.readouterr().out
    # 打印出来的命令要能直接复制：整参数 shell 引用（POSIX 单引号）
    assert "'-DCMAKE_CXX_FLAGS_RELEASE=-O3 -DNDEBUG'" in out
    assert "-DCMAKE_CXX_FLAGS=-O" not in out


def test_build_dry_run_shows_passthrough_tail(tmp_path, capsys, monkeypatch):
    monkeypatch.setattr(builder, "find_cmake", lambda: "cmake")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    cli.main(["build", "--cxx", "g++", "--dry-run", "--root", str(tmp_path),
              "--builddir", str(tmp_path / "b"), "--",
              "-DCMAKE_AR=/usr/bin/llvm-ar"])
    out = capsys.readouterr().out
    assert "-DCMAKE_AR=/usr/bin/llvm-ar" in out


def test_build_bad_cxx_alias_is_usage_error(tmp_path, capsys, monkeypatch):
    monkeypatch.setattr(builder, "find_cmake", lambda: "cmake")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    code = cli.main(["build", "--cxx", "nvc++", "--dry-run", "--root",
                     str(tmp_path)])
    assert code == 2
    assert "未知编译器别名" in capsys.readouterr().out


def test_build_with_path_cxx_keeps_build_dir_inside_builddir(tmp_path,
                                                             capsys,
                                                             monkeypatch):
    # wrapper 场景：--cxx 给绝对路径时，构建目录必须仍落在 builddir 内
    import sys
    monkeypatch.setattr(builder, "find_cmake", lambda: "cmake")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    code = cli.main(["build", "--cxx", sys.executable, "--opt", "2",
                     "--dry-run", "--root", str(tmp_path), "--builddir",
                     str(tmp_path / "bld")])
    out = capsys.readouterr().out
    assert code == 0
    assert ("%s-64-O2" % os.path.basename(sys.executable)) in out
    assert str(tmp_path / "bld") in out


def test_build_msvc_alias_without_prehook_warns(tmp_path, capsys,
                                                monkeypatch):
    monkeypatch.setattr(builder, "find_cmake", lambda: "cmake")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    cli.main(["build", "--cxx", "cl", "--opt", "2", "--dry-run", "--root",
              str(tmp_path)])
    assert "vcvars" in capsys.readouterr().out


def test_clean_requires_yes(tmp_path, capsys):
    bld = tmp_path / "bld-rt"
    bld.mkdir()
    assert cli.main(["clean", "--root", str(tmp_path)]) == 2
    assert bld.exists()                       # 没给 --yes 绝不删
    assert cli.main(["clean", "--root", str(tmp_path), "--yes"]) == 0
    assert not bld.exists()


def _seed_bld(tmp_path, combo=None, src_id="sid-1"):
    combo = combo or make_combo()
    bld = tmp_path / "bld-rt" / combo.name
    bld.mkdir(parents=True)
    state_mod.write_state(str(bld), {
        "combo": combo.name, "cxx": combo.cxx, "bits": combo.bits,
        "opt": combo.opt, "generator": "Ninja", "src_id": src_id,
        "cmake_version": "3.22",
        "compiler_version_line": "g++ (Ubuntu 15.2.0) 15.2.0",
        "flags_release": "-O2 -DNDEBUG", "extra_cmake_args": [],
        "built_utc": "2026-01-01T00:00:00Z", "rc": {"cfg": 0, "build": 0}})
    return bld


def test_list_prints_state_rows(tmp_path, capsys):
    _seed_bld(tmp_path)
    assert cli.main(["list", "--root", str(tmp_path)]) == 0
    out = capsys.readouterr().out
    assert "g++-64-O2" in out and "sid-1" in out and "Ninja" in out


def test_discover_combos_only_with_state(tmp_path):
    _seed_bld(tmp_path)
    (tmp_path / "bld-rt" / "logs-rt").mkdir()
    (tmp_path / "bld-rt" / "not-a-combo").mkdir()
    found = cli.discover_combos(str(tmp_path / "bld-rt"))
    assert [c.name for c in found] == ["g++-64-O2"]


def test_test_dry_run_lists_case_tasks(tmp_path, capsys, monkeypatch):
    _seed_bld(tmp_path)
    monkeypatch.setattr(state_mod, "source_id", lambda root: "sid-1")
    monkeypatch.setattr(builder, "list_cases",
                        lambda bld, filters=None: (["t1", "t2"], 0, ""))
    code = cli.main(["test", "--combos", "g++-64-O2", "--dry-run", "--root",
                     str(tmp_path), "--builddir", str(tmp_path / "bld-rt")])
    out = capsys.readouterr().out
    assert code == 0 and "展开单用例任务 2 个" in out
    assert "ctest -R ^t1$ --output-on-failure" in out


def test_test_state_mismatch_warns_by_default(tmp_path, capsys, monkeypatch):
    _seed_bld(tmp_path, src_id="old-rev")
    monkeypatch.setattr(state_mod, "source_id", lambda root: "new-rev")
    monkeypatch.setattr(builder, "list_cases",
                        lambda bld, filters=None: (["t1"], 0, ""))
    code = cli.main(["test", "--combos", "g++-64-O2", "--root",
                     str(tmp_path), "--builddir", str(tmp_path / "bld-rt"),
                     "-j1", "--logs", str(tmp_path / "logs")])
    out = capsys.readouterr().out
    assert "源标识不一致" in out              # 警告但不阻断
    assert code == 0                          # 用例仍然跑掉了（rc=0）


def test_test_strict_state_blocks_and_exits_1(tmp_path, capsys, monkeypatch):
    _seed_bld(tmp_path, src_id="old-rev")
    monkeypatch.setattr(state_mod, "source_id", lambda root: "new-rev")
    listing = FakeListCases({"g++": ["t1"]})
    monkeypatch.setattr(runner, "list_cases", listing, raising=False)
    monkeypatch.setattr(builder, "list_cases", listing)
    code = cli.main(["test", "--combos", "g++-64-O2", "--strict-state",
                     "--root", str(tmp_path), "--builddir",
                     str(tmp_path / "bld-rt"), "-j1", "--logs",
                     str(tmp_path / "logs")])
    assert code == 1
    assert "strict-state" in capsys.readouterr().out


def test_test_all_uses_discovered_combos(tmp_path, capsys, monkeypatch):
    _seed_bld(tmp_path)
    monkeypatch.setattr(state_mod, "source_id", lambda root: "sid-1")
    monkeypatch.setattr(builder, "list_cases",
                        lambda bld, filters=None: (["t1"], 0, ""))
    ex = RecordingExecutor()
    monkeypatch.setattr(runner, "_default_executor", ex)
    code = cli.main(["test", "--all", "--root", str(tmp_path), "--builddir",
                     str(tmp_path / "bld-rt"), "-j1", "--logs",
                     str(tmp_path / "logs")])
    assert code == 0
    out = capsys.readouterr().out
    assert "RUNTESTS-DONE: ALL GREEN" in out
    assert os.path.isfile(str(tmp_path / "logs" / "matrix.rt.log"))


def test_test_without_combos_is_usage_error(tmp_path, capsys):
    code = cli.main(["test", "--root", str(tmp_path)])
    assert code == 2
    assert "--combos" in capsys.readouterr().out
