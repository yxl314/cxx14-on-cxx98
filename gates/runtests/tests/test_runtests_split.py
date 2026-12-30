"""拆解重构（PMD-COMPLEXITY 达标）与 clang 同族 C 钉定的专项单测。

为什么单独成文件：本批的纪律是「现有 142+25 项单测零修改通过」，所以
拆出的新函数一律在这里补钉，不去动既有测试文件的一个字。

覆盖两块
    1. 从 do_build / do_test / main / build_combo / apply_test_results 里
       拆出来的每个函数各有一条最小行为钉（拆分的唯一前提是行为不变）。
    2. `--cxx clang*` 自动补 `-DCMAKE_C_COMPILER=<同目录同族 clang>`：
       自动注入形态 / 透传 last-wins 覆盖 / 非 clang 族不注入。
"""

from __future__ import absolute_import

import os

from conftest import make_combo, make_tc

from runtests import builder, cli, combos, report, runner, toolchain
from runtests.runner import CaseResult
from runtests.toolchain import GNU, MSVC, Toolchain
from runtests import state as state_mod


def parse(argv):
    """走真实 argparse 装配（含各子命令的默认值），比手搓 Namespace 更真。"""
    return cli.build_parser().parse_args(argv)


def row(combo=None, ok=True, scheduled=0, fails=0, reg=0):
    row_obj = report.ComboRow(combo or make_combo(), "/b")
    row_obj.build_ok = ok
    row_obj.scheduled = scheduled
    row_obj.fails = fails
    row_obj.reg = reg
    return row_obj


# ---------------------------------------------------------------- builder --

def test_show_plan_prints_the_command_that_will_actually_run(tmp_path):
    lines = []
    builder.show_plan("/b/c", ["cmake", "/src"], ["cmake", "--build", "."],
                      "env.sh", "unix", lines.append)
    text = "\n".join(lines)
    assert "bash -c" in text and "env.sh" in text        # 整串 shell 链
    assert "[cfg   ] cd /b/c" in text
    assert lines[-1].endswith(os.path.join("/b/c", state_mod.STATE_FILE))
    assert len(lines) == 3


def test_show_plan_without_pre_hook_is_plain_cmake():
    lines = []
    builder.show_plan("/b/c", ["cmake", "/src"], ["cmake", "--build", "."],
                      None, "unix", lines.append)
    text = "\n".join(lines)
    assert "bash -c" not in text and "cmake /src" in text
    assert len(lines) == 3


def test_ensure_dirs_creates_missing_and_tolerates_existing(tmp_path):
    target = str(tmp_path / "a" / "b")
    builder.ensure_dirs(target, str(tmp_path))           # 已存在不炸
    assert os.path.isdir(target)


def test_run_stages_skips_build_when_configure_fails(tmp_path, monkeypatch):
    calls = []

    def fake(cmd, cwd, log, pre_hook=None, plat=None):
        calls.append(cmd)
        return 7, 1.5

    monkeypatch.setattr(builder, "run_logged", fake)
    res = builder.BuildResult(make_combo(), str(tmp_path), make_tc())
    res.log_cfg, res.log_build = "c.log", "b.log"
    builder.run_stages(res, ["cfg"], ["bld"], None, "unix")
    assert calls == [["cfg"]] and res.rc_cfg == 7 and res.rc_build is None
    assert res.seconds == 1.5
    assert any("未进入 build" in n for n in res.notes)


def test_run_stages_runs_both_and_notes_build_failure(monkeypatch):
    monkeypatch.setattr(builder, "run_logged",
                        lambda cmd, cwd, log, pre_hook=None, plat=None:
                        (0 if cmd == ["cfg"] else 3, 2.0))
    res = builder.BuildResult(make_combo(), "/b", make_tc())
    res.log_cfg, res.log_build = "c.log", "b.log"
    builder.run_stages(res, ["cfg"], ["bld"], "hook", "win")
    assert res.rc_cfg == 0 and res.rc_build == 3 and res.seconds == 4.0
    assert any("build 失败" in n for n in res.notes)


def test_check_artifacts_only_when_both_stages_zero(monkeypatch):
    hits = []
    monkeypatch.setattr(builder, "precheck_artifacts",
                        lambda bld: (hits.append(bld) or (True, ["t1"])))
    res = builder.BuildResult(make_combo(), "/b", make_tc())
    res.rc_cfg, res.rc_build = 0, None                   # build 没跑
    builder.check_artifacts(res, "/b")
    assert hits == [] and res.artifacts_ok is False
    res.rc_build = 0
    builder.check_artifacts(res, "/b")
    assert hits == ["/b"] and res.artifacts_ok is True and res.cases == ["t1"]


def test_check_artifacts_notes_empty_listing(monkeypatch):
    monkeypatch.setattr(builder, "precheck_artifacts",
                        lambda bld: (False, []))
    res = builder.BuildResult(make_combo(), "/b", make_tc())
    res.rc_cfg = res.rc_build = 0
    builder.check_artifacts(res, "/b")
    assert any("产物预检未通过" in n for n in res.notes)


# -------------------------------------------------- toolchain / clang 同族 C --

def test_clang_family_pins_same_family_c_driver():
    assert toolchain.c_compiler_for(Toolchain("clang++", "clang++",
                                              GNU, 64)) == "clang"
    assert toolchain.c_compiler_for(Toolchain("clang", "clang", GNU, 64)) \
        == "clang"


def test_clang_family_pin_keeps_the_directory_of_the_named_driver():
    tc = Toolchain("clang++", "/opt/llvm/bin/clang++", GNU, 64)
    assert toolchain.c_compiler_for(tc) == "/opt/llvm/bin/clang"
    # clang-cl 的 C/C++ 共用驱动（按后缀分派）；.exe 与大小写都要认
    # v29 修正期望：带 .EXE 的驱动旁边就是 .EXE（w11 cfg 红一手——旧期望
    # 的裸名在 win 上不存在，正是被钉死的 bug 本身）。
    cl = Toolchain("clang-cl", "/LLVM/bin/clang-cl.EXE", MSVC, 64)
    assert toolchain.c_compiler_for(cl) == os.path.join("/LLVM/bin",
                                                        "clang-cl.EXE")


def test_clang_c_pin_carries_exe_suffix_on_windows_paths():
    # v29（w11 一手）：C:/Program Files/LLVM/bin/clang++.exe 的旁邻是
    # clang.exe——裸名 clang 在 win 上不存在，CMake 拒配。
    tc = Toolchain("clang++", "C:/Program Files/LLVM/bin/clang++.exe",
                   GNU, 64)
    assert toolchain.c_compiler_for(tc) == os.path.join(
        "C:/Program Files/LLVM/bin", "clang.exe")
    up = Toolchain("clang++", "C:/LLVM/BIN/CLANG++.EXE", GNU, 64)
    assert toolchain.c_compiler_for(up).endswith("clang.EXE")
    # 不随的情形：posix 原生名保持旧行为逐字节不变；.cmd 包装器名不属
    # clang 族（driver_name 只去 .exe），按 v25 既有语义不钉 C。
    posix = Toolchain("clang++", "/usr/bin/clang++", GNU, 64)
    assert toolchain.c_compiler_for(posix) == "/usr/bin/clang"
    wrap = Toolchain("clang++", "/opt/wrap/clang++.cmd", GNU, 64)
    assert toolchain.c_compiler_for(wrap) is None


def test_non_clang_families_get_no_c_pin():
    for exe, family in (("g++", GNU), ("gcc", GNU), ("cl", MSVC),
                        ("/opt/wr/g++-12", GNU), ("", GNU)):
        assert toolchain.c_compiler_for(Toolchain(exe, exe, family, 64)) \
            is None, exe


def _release(args):
    hits = [a for a in args if a.startswith("-DCMAKE_C_COMPILER=")]
    return hits


def test_cmake_args_injects_c_pin_for_clang(tmp_path):
    tc = Toolchain("clang++", "/opt/llvm/bin/clang++", GNU, 64)
    args = builder.cmake_args_for(make_combo(cxx="clang++"), tc)
    assert "-DCMAKE_C_COMPILER=/opt/llvm/bin/clang" in args


def test_cmake_args_passthrough_overrides_builtin_pin(tmp_path):
    # last-wins：内置值必须排在透传之前，用户显式指定才能赢
    tc = Toolchain("clang++", "clang++", GNU, 64)
    args = builder.cmake_args_for(make_combo(cxx="clang++"), tc, extra=[
        "-DCMAKE_C_COMPILER=/opt/msvc/cl.exe"])
    hits = _release(args)
    assert len(hits) == 2
    assert hits[0] == "-DCMAKE_C_COMPILER=clang"          # 内置在前
    assert hits[1] == "-DCMAKE_C_COMPILER=/opt/msvc/cl.exe"   # 透传在后
    assert args.index(hits[1]) > args.index(hits[0])


def test_cmake_args_has_no_c_pin_for_gcc_and_msvc(tmp_path):
    for tc in (make_tc(alias="g++", exe="g++"),
               Toolchain("cl", "cl", MSVC, 64)):
        assert _release(builder.cmake_args_for(make_combo(cxx=tc.alias),
                                               tc)) == []


# ----------------------------------------------------------------- report --

def test_fold_cases_accumulates_counts_and_logs():
    combo = make_combo()
    rep = report.Report()
    rep.add_row(row(combo))
    by_name = dict((r.name, r) for r in rep.rows)
    seen = rep._fold_cases(by_name, [
        CaseResult(combo.name, "t1", 0, 1.5, "/l/1.log"),
        CaseResult(combo.name, "t2", 8, 0.5, "/l/2.log"),
        CaseResult("ghost", "t3", 0, 1, "/l/3.log")])          # 无此格 → 忽略
    got = rep.rows[0]
    assert seen == {combo.name}
    assert (got.scheduled, got.passed, got.fails, got.sec) == (2, 1, 1, 2.0)
    assert got.logs["ctest"] == "/l/1.log"              # 首条日志留底


def test_fold_plans_sets_registered_and_marks_empty_combo():
    combo = make_combo()
    rep = report.Report()
    rep.add_row(row(combo))
    by_name = dict((r.name, r) for r in rep.rows)
    rep._fold_plans(by_name, {combo.name: {"registered": 504, "scheduled": 0},
                              "ghost": {"registered": 1, "scheduled": 0}},
                   set())
    assert rep.rows[0].reg == 504
    assert any("无用例可跑" in n for n in rep.rows[0].notes)


def test_seal_test_rc_falls_back_to_scheduled_without_plan():
    rep = report.Report()
    rep.add_row(row(make_combo(), scheduled=3, fails=0, reg=0))
    rep._seal_test_rc()
    assert rep.rows[0].reg == 3 and rep.rows[0].rc_ctest == 0


def test_seal_test_rc_marks_red_when_any_fail():
    rep = report.Report()
    rep.add_row(row(make_combo(cxx="clang++"), scheduled=2, fails=1, reg=9))
    rep._seal_test_rc()
    assert rep.rows[0].rc_ctest == 1 and rep.rows[0].reg == 9


# -------------------------------------------------------------------- cli --

def test_plan_toolchains_resolves_all_combos(tmp_path):
    combos_list = [make_combo("g++"), make_combo("clang++")]
    toolchains, err = cli.plan_toolchains(combos_list, (), None)
    assert not err and sorted(toolchains) == ["clang++-64-O2", "g++-64-O2"]


def test_plan_toolchains_passes_resolve_error_text(tmp_path):
    toolchains, err = cli.plan_toolchains([make_combo("nvc++")], (), None)
    assert toolchains is None and "未知编译器别名" in err


def test_plan_toolchains_rejects_san_on_msvc(tmp_path):
    toolchains, err = cli.plan_toolchains([make_combo("cl")], ("asan",),
                                          "vcvars.bat")
    assert toolchains is None and "MSVC/cl 不支持 --san" in err


def test_plan_toolchains_warns_about_missing_vcvars(capsys):
    toolchains, err = cli.plan_toolchains([make_combo("cl")], (), None)
    assert not err and len(toolchains) == 1
    assert "vcvars" in capsys.readouterr().out
    # 给了 pre-hook 就不该再唠叨
    cli.plan_toolchains([make_combo("cl")], (), "vcvarsall.bat x64")
    assert "vcvars 需要" not in capsys.readouterr().out


def test_build_plan_collects_every_decision(monkeypatch, tmp_path):
    monkeypatch.setattr(builder, "find_cmake", lambda: "cmake")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    args = parse(["build", "--cxx", "g++", "--opt", "2", "--infra", "off",
                  "--builddir", str(tmp_path / "b"), "--root", str(tmp_path)])
    plan, code = cli.build_plan(args)
    assert code is None
    assert plan.cmake == "cmake" and plan.cmake_ver == (3, 22)
    assert plan.infra == "OFF" and plan.jobs >= 1
    assert plan.logs == os.path.join(str(tmp_path / "b"), "logs-rt")
    assert plan.toolchains["g++-64-O2"].exe == "g++"
    assert [c.name for c in plan.combos] == ["g++-64-O2"]


def test_build_plan_reports_usage_errors(monkeypatch, tmp_path, capsys):
    monkeypatch.setattr(builder, "find_cmake", lambda: "cmake")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    bad = [["build", "--san", "bogus"], ["build", "--opt", "9"],
           ["build", "--cxx", "nope"],
           ["build", "--root", str(tmp_path / "不存在")]]
    for argv in bad:
        plan, code = cli.build_plan(parse(argv + ["--builddir",
                                                  str(tmp_path / "b")]))
        assert plan is None and code == 2, argv
    assert "参数错误" in capsys.readouterr().out


def test_build_plan_reports_missing_cmake(monkeypatch, tmp_path, capsys):
    monkeypatch.setattr(builder, "find_cmake", lambda: None)
    plan, code = cli.build_plan(parse(["build", "--cxx", "g++", "--root",
                                       str(tmp_path)]))
    assert plan is None and code == 2
    assert "找不到 cmake" in capsys.readouterr().out


def test_announce_build_two_lines(monkeypatch, tmp_path, capsys):
    monkeypatch.setattr(builder, "find_cmake", lambda: "cmake")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    plan, _code = cli.build_plan(parse(["build", "--cxx", "g++", "--opt", "2",
                                        "--root", str(tmp_path)]))
    cli.announce_build(plan)
    out = capsys.readouterr().out
    assert "cmake=cmake (3.22)" in out and "san=off" in out
    assert "展开组合 1 格：g++-64-O2" in out


def test_report_build_row_prints_rc_and_notes(capsys):
    res = builder.BuildResult(make_combo(), "/b", make_tc())
    res.rc_cfg, res.rc_build = 0, None
    res.notes.append("dry-run")
    got = report.ComboRow(make_combo(), "/b")
    got.warn = 3
    cli.report_build_row(res, got)
    out = capsys.readouterr().out
    assert "cfg=0 build=SKIP" in out and "warn=3" in out
    assert "· dry-run" in out


def test_build_one_dry_returns_no_row(monkeypatch, tmp_path, capsys):
    monkeypatch.setattr(builder, "find_cmake", lambda: "cmake")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    args = parse(["build", "--cxx", "g++", "--opt", "2", "--dry-run",
                  "--root", str(tmp_path), "--builddir", str(tmp_path / "b")])
    plan, _code = cli.build_plan(args)
    rep = report.Report(logs=plan.logs)
    res, got = cli.build_one(args, ["-DX=1"], plan, plan.combos[0], rep)
    assert got is None and rep.rows == [] and res.rc_cfg is None
    assert "-DX=1" in capsys.readouterr().out


def test_build_one_registers_row_and_uses_generator(tmp_path, monkeypatch):
    seen = {}

    def fake_build(combo, root, bld, logs, cmake, tc, **kw):
        seen.update({"bld": bld, "gen": kw["generator"],
                     "jobs": kw["jobs"], "extra": kw["extra"]})
        res = builder.BuildResult(combo, bld, tc)
        res.rc_cfg = res.rc_build = 0
        res.artifacts_ok = True
        return res

    monkeypatch.setattr(builder, "build_combo", fake_build)
    monkeypatch.setattr(builder, "find_cmake", lambda: "cmake")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    args = parse(["build", "--cxx", "g++", "--opt", "2", "--generator",
                  "Ninja", "--root", str(tmp_path), "--builddir",
                  str(tmp_path / "b")])
    plan, _code = cli.build_plan(args)
    rep = report.Report(logs=plan.logs)
    res, got = cli.build_one(args, [], plan, plan.combos[0], rep)
    assert got is rep.rows[0] and got.build_ok
    assert seen["gen"] == "Ninja"
    assert seen["bld"] == os.path.join(str(tmp_path / "b"), "g++-64-O2")


def test_select_test_pairs_by_names_and_san(tmp_path):
    args = parse(["test", "--combos", "g++-64-O2", "--san", "asan",
                  "--builddir", str(tmp_path)])
    pairs, code = cli.select_test_pairs(args, str(tmp_path))
    assert code is None and len(pairs) == 1
    name, bld = pairs[0]
    assert name.name.endswith("-san") and bld.endswith(name.name)


def test_select_test_pairs_rejects_bad_selection(tmp_path, capsys):
    pairs, code = cli.select_test_pairs(parse(["test", "--builddir",
                                               str(tmp_path)]), str(tmp_path))
    assert pairs is None and code == 2
    pairs, code = cli.select_test_pairs(parse(["test", "--combos", "g++-64-O2",
                                               "--san", "nope"]),
                                        str(tmp_path))
    assert pairs is None and code == 2
    pairs, code = cli.select_test_pairs(parse(["test", "--all", "--builddir",
                                               str(tmp_path)]), str(tmp_path))
    assert pairs is None and code == 2
    assert "没有带 state 的 combo" in capsys.readouterr().out


def test_select_test_pairs_all_uses_discovery(tmp_path, monkeypatch):
    monkeypatch.setattr(cli, "discover_combos", lambda root: [make_combo()])
    pairs, code = cli.select_test_pairs(parse(["test", "--all", "--builddir",
                                               str(tmp_path)]), str(tmp_path))
    assert code is None and [p[0].name for p in pairs] == ["g++-64-O2"]


def test_fill_row_from_state_reads_rc_warn_and_log(tmp_path):
    combo = make_combo()
    logs = str(tmp_path / "logs")
    os.makedirs(logs)
    log = builder.log_path(logs, combo, builder.BUILD_LOG)
    with open(log, "w") as handle:
        handle.write("warning: a\nwarning: b\n")
    got = report.ComboRow(combo, "/b")
    cli.fill_row_from_state(got, {"rc": {"cfg": 0, "build": 0}}, logs, combo)
    assert got.build_ok and got.warn == 2 and got.logs["build"] == log
    # 日志不在场：warn 保持 0，build_ok 由 rc 决定
    other = report.ComboRow(make_combo(cxx="clang++"), "/b")
    cli.fill_row_from_state(other, {"rc": {"cfg": 0, "build": 1}}, logs,
                            make_combo(cxx="clang++"))
    assert not other.build_ok and other.warn == 0


def test_rows_from_states_marks_missing_state_and_failed_build(tmp_path):
    good = make_combo("g++")
    missing = make_combo("clang++")
    good_dir = tmp_path / "g"
    good_dir.mkdir()
    state_mod.write_state(str(good_dir), {"combo": good.name, "cxx": "g++",
                                          "bits": 64, "opt": 2,
                                          "rc": {"cfg": 0, "build": 0}})
    rep = cli.rows_from_states([(good, str(tmp_path / "g")),
                                (missing, str(tmp_path / "m"))],
                               str(tmp_path / "logs"))
    by = dict((r.name, r) for r in rep.rows)
    assert by["g++-64-O2"].notes == [] and by["g++-64-O2"].build_ok
    assert any("无 state" in n for n in by["clang++-64-O2"].notes)
    assert any("BUILD-FAILED" in n for n in by["clang++-64-O2"].notes)


def test_test_dry_run_expands_without_executing(tmp_path, monkeypatch, capsys):
    def fake_plan_tasks(pairs, logs, ctest_args=None, say=None):
        return ([{"cwd": "/b", "cmd": ["ctest", "-R", "^t%d$" % i]}
                 for i in range(7)], {}, [])

    monkeypatch.setattr(runner, "plan_tasks", fake_plan_tasks)
    args = parse(["test", "--combos", "g++-64-O2", "--dry-run"])
    cli.test_dry_run(args, [(make_combo(), "/b")], str(tmp_path), 4)
    out = capsys.readouterr().out
    assert "展开单用例任务 7 个" in out and "全局并发=4" in out
    assert "ctest -R ^t4$" in out and "未执行任何命令" in out


def test_tested_pairs_splits_by_build_ok():
    rep = report.Report()
    ok = row(make_combo("g++"), ok=True)
    bad = row(make_combo("clang++"), ok=False)
    rep.add_row(ok), rep.add_row(bad)
    pairs, skipped = cli.tested_pairs(rep)
    assert [p[0] for p in pairs] == [ok.combo]
    assert skipped == ["clang++-64-O2"]


def test_dry_run_pairs_expands_params_into_directories(tmp_path):
    args = parse(["run", "--cxx", "g++", "--bits", "64", "--opt", "2",
                  "--san", "asan"])
    pairs = cli.dry_run_pairs(args, str(tmp_path / "b"))
    assert len(pairs) == 1 and pairs[0][0].name == "g++-64-O2-san"
    assert pairs[0][1] == os.path.join(str(tmp_path / "b"), "g++-64-O2-san")


def test_dry_run_pairs_empty_combos_is_empty(tmp_path):
    args = parse(["run", "--cxx", "g++", "--opt", "2"])
    args.combos = "no-such-combo"
    assert cli.dry_run_pairs(args, str(tmp_path)) == []


def _fake_pipeline(monkeypatch, rep, build_code=None, test_code=None):
    """把 do_build / do_test / finish 三个外部环节换成记录器，只验编排。"""
    log = []

    def fake_build(args, extra):
        log.append(("build", extra))
        return rep, build_code

    def fake_test(args, rep_in, root, bld_root, logs, extra, pairs=None):
        log.append(("test", pairs))
        return rep_in, test_code

    def fake_finish(args, rep_in, dry=False):
        log.append(("finish", dry))
        return 0

    monkeypatch.setattr(cli, "do_build", fake_build)
    monkeypatch.setattr(cli, "do_test", fake_test)
    monkeypatch.setattr(cli, "finish", fake_finish)
    return log


def test_cmd_build_and_cmd_test_pass_codes_through(monkeypatch, tmp_path):
    rep = report.Report()
    log = _fake_pipeline(monkeypatch, rep, build_code=2)
    args = parse(["build", "--cxx", "g++", "--root", str(tmp_path)])
    assert cli.cmd_build(args, ["-DX=1"]) == 2
    assert log == [("build", ["-DX=1"])]                 # 出错即止，不收尾
    log = _fake_pipeline(monkeypatch, rep)
    assert cli.cmd_build(args, []) == 0
    assert log[-1] == ("finish", False)
    args = parse(["test", "--combos", "g++-64-O2", "--dry-run", "--root",
                  str(tmp_path)])
    log = _fake_pipeline(monkeypatch, rep)
    assert cli.cmd_test(args, []) == 0
    assert log == [("test", None), ("finish", True)]     # test-only：无 pairs
    log = _fake_pipeline(monkeypatch, rep, test_code=2)
    assert cli.cmd_test(args, []) == 2


def test_cmd_run_dry_feeds_reexpanded_pairs(monkeypatch, tmp_path):
    rep = report.Report()
    args = parse(["run", "--cxx", "g++", "--opt", "2", "--dry-run", "--root",
                  str(tmp_path), "--builddir", str(tmp_path / "b")])
    log = _fake_pipeline(monkeypatch, rep)
    assert cli.cmd_run(args, []) == 0
    pairs = log[1][1]
    assert [p[0].name for p in pairs] == ["g++-64-O2"]   # 参数重算出的格
    assert log[-1] == ("finish", True)


def test_cmd_run_skips_unbuilt_combos(monkeypatch, tmp_path, capsys):
    rep = report.Report()
    rep.add_row(row(make_combo("clang++"), ok=False))
    args = parse(["run", "--cxx", "clang++", "--opt", "2", "--root",
                  str(tmp_path)])
    log = _fake_pipeline(monkeypatch, rep)
    assert cli.cmd_run(args, []) == 0
    out = capsys.readouterr().out       # 一次读干：readouterr 会清空缓冲
    assert "构建未通过的格跳过 ctest：clang++-64-O2" in out
    assert "没有可测的格" in out
    assert ("test", None) not in log                     # 全红不进 ctest
    assert log[-1] == ("finish", False)


def test_cmd_run_passes_only_buildable_pairs(monkeypatch, tmp_path, capsys):
    rep = report.Report()
    ok = row(make_combo("g++"), ok=True)
    rep.add_row(ok), rep.add_row(row(make_combo("clang++"), ok=False))
    args = parse(["run", "--cxx", "g++", "--opt", "2", "--root",
                  str(tmp_path)])
    log = _fake_pipeline(monkeypatch, rep)
    assert cli.cmd_run(args, []) == 0
    assert [p[0] for p in log[1][1]] == [ok.combo]
    assert "跳过 ctest" in capsys.readouterr().out


def test_cmd_run_stops_when_build_fails_wholesale(monkeypatch, tmp_path):
    args = parse(["run", "--cxx", "g++", "--root", str(tmp_path)])
    log = _fake_pipeline(monkeypatch, report.Report(), build_code=2)
    assert cli.cmd_run(args, []) == 2
    assert len(log) == 1


def test_cmd_handlers_table_is_the_single_dispatch_point(monkeypatch,
                                                         tmp_path):
    assert set(cli.CMD_HANDLERS) == {"build", "test", "run", "list", "clean"}
    for handler in cli.CMD_HANDLERS.values():
        assert callable(handler)

    seen = []
    monkeypatch.setitem(cli.CMD_HANDLERS, "list",
                        lambda args, extra: seen.append(args.cmd) or 7)
    assert cli.main(["list", "--builddir", str(tmp_path)]) == 7
    assert seen == ["list"]


def test_cmd_list_and_clean_share_handler_signature(tmp_path, capsys):
    # 表驱动要求统一签名 handler(args, extra)：多传透传段也不能炸
    assert cli.cmd_list(parse(["list", "--builddir", str(tmp_path)]),
                        ["-DX=1"]) == 0
    assert cli.cmd_clean(parse(["clean", "--builddir", str(tmp_path)]),
                         ["-DX=1"]) == 2       # 无 --yes 仍须拒绝
    assert "拒绝删除" in capsys.readouterr().out


def test_combo_san_roundtrip_survives_split():
    # 拆分后 build/test 仍共用同一个拼接入口（-san 位不会两阶段漂）
    made = combos.resolve_combos(cxx="g++", bits=64, opt=2, san=("asan",))[0]
    parsed, err = combos.parse_combo_names(made[0].name)
    # combo 名只带 `-san` 开关位（精确子集在 state.json 的 san 字段），
    # 反解析回来必然是全子集：这里钉的是「目录名两阶段一致」，不是子集保真
    assert not err and parsed[0].name == made[0].name
    assert "asan" in parsed[0].san
