"""builder 单测：cmake 参数面（旗标单一来源）、日志、产物预检、state 落盘。"""

from __future__ import absolute_import

import os

from conftest import make_combo, make_tc

from runtests import builder
from runtests import state as state_mod


def test_cmake_args_single_source_opt_flags():
    args = builder.cmake_args_for(make_combo(opt=3), make_tc())
    text = " ".join(args)
    # 只经 FLAGS_RELEASE 下发优化档，且不带 NDEBUG 之外的重复优化
    assert "-DCMAKE_BUILD_TYPE=Release" in args
    assert "-DCMAKE_CXX_FLAGS_RELEASE=-O3 -DNDEBUG" in args
    # 红线：**绝不**出现后置拼接式 -DCMAKE_CXX_FLAGS=-O<N>（会被配置旗标覆盖）
    assert "-DCMAKE_CXX_FLAGS=-O" not in text


def test_cmake_args_maps_infra_option_real_name():
    args = builder.cmake_args_for(make_combo(), make_tc(), infra="ON")
    assert "-DCXX14_ENABLE_INFRA_TESTS=ON" in args


def test_cmake_args_32bit_emits_dual_flags():
    args = builder.cmake_args_for(make_combo(bits=32), make_tc())
    assert "-DCMAKE_C_FLAGS=-m32" in args
    assert "-DCMAKE_CXX_FLAGS=-m32" in args
    assert "-DCMAKE_EXE_LINKER_FLAGS=-m32" in args


def test_cmake_args_extra_passthrough_is_last():
    args = builder.cmake_args_for(make_combo(), make_tc(),
                                  extra=["-DCMAKE_AR=/usr/bin/llvm-ar"])
    assert args[-1] == "-DCMAKE_AR=/usr/bin/llvm-ar"


def test_configure_command_uses_in_dir_style_for_old_cmake():
    cmd = builder.configure_command("cmake", "/src", ["-DX=1"])
    # cmake 2.8.12 兼容：cwd=构建目录 + `cmake <src>`，禁用 -S/-B
    assert cmd == ["cmake", "/src", "-DX=1"]
    assert "-S" not in cmd and "-B" not in cmd


def test_infra_value_auto_threshold():
    assert builder.infra_value("auto", (3, 4)) == "OFF"
    assert builder.infra_value("auto", (3, 5)) == "ON"
    assert builder.infra_value("on", (2, 8)) == "ON"
    assert builder.infra_value("off", (4, 0)) == "OFF"


def test_infra_value_rejects_unknown():
    import pytest
    with pytest.raises(ValueError):
        builder.infra_value("maybe", (3, 5))


def test_run_logged_writes_output_and_returns_rc(tmp_path):
    log = str(tmp_path / "x.log")
    rc, sec = builder.run_logged(["python3", "-c",
                                  "print('hello-from-sub')"], str(tmp_path),
                                 log)
    assert rc == 0 and sec >= 0
    text = open(log).read()
    assert "hello-from-sub" in text


def test_run_logged_records_missing_executable_as_127(tmp_path):
    log = str(tmp_path / "x.log")
    rc, _sec = builder.run_logged(["/no/such/prog"], str(tmp_path), log)
    assert rc == 127
    assert "无法执行" in open(log).read()


def test_run_logged_with_pre_hook_chains_same_shell(tmp_path, monkeypatch):
    log = str(tmp_path / "x.log")
    seen = {}

    def fake_capture(cmd, cwd=None, timeout=None, env=None):
        seen["cmd"] = list(cmd)
        seen["cwd"] = cwd
        return 0, "ok"

    from runtests import rtproc
    monkeypatch.setattr(rtproc, "capture", fake_capture)
    rc, _sec = builder.run_logged(["cmake", ".."], str(tmp_path), log,
                                  pre_hook="env.sh", plat="unix")
    assert rc == 0
    # pre-hook 与 cmake 编进同一次 shell 调用（vcvars 类钩子的硬要求）
    assert seen["cmd"][0] == "bash" and "env.sh" in seen["cmd"][2]
    assert "cmake" in seen["cmd"][2] and seen["cwd"] == str(tmp_path)


def test_count_warnings_is_case_sensitive(tmp_path):
    log = tmp_path / "b.log"
    log.write_text("warning: a\nWarning: b\nWARNING: c\nwarnings: d\n")
    # 大小写敏感子串口径：warning / warnings 命中，Warning/WARNING 不计
    assert builder.count_warnings(str(log)) == 2


def test_count_warnings_missing_file_is_zero():
    assert builder.count_warnings("/no/such/log") == 0


def test_precheck_artifacts_uses_ctest_listing(monkeypatch):
    monkeypatch.setattr(builder, "list_cases",
                        lambda bld, filters=None: (["a", "b"], 0, ""))
    ok, names = builder.precheck_artifacts("/bld")
    assert ok and names == ["a", "b"]


def test_precheck_artifacts_empty_listing_is_not_ok(monkeypatch):
    # 关键防线：ctest -N 列不出用例 → 不许进入 ctest（避免 Not Run 假象）
    monkeypatch.setattr(builder, "list_cases",
                        lambda bld, filters=None: ([], 0, ""))
    ok, _names = builder.precheck_artifacts("/bld")
    assert ok is False


def test_precheck_artifacts_nonzero_rc_is_not_ok(monkeypatch):
    monkeypatch.setattr(builder, "list_cases",
                        lambda bld, filters=None: (["a"], 8, ""))
    ok, _names = builder.precheck_artifacts("/bld")
    assert ok is False


def test_build_combo_dry_run_touches_nothing(tmp_path):
    bld = str(tmp_path / "bld-rt" / "g++-64-O2")
    logs = str(tmp_path / "logs-rt")
    lines = []
    res = builder.build_combo(make_combo(), str(tmp_path), bld, logs, "cmake",
                              make_tc(), generator="Ninja", dry=True,
                              say=lines.append)
    assert res.rc_cfg is None and res.rc_build is None
    assert not os.path.exists(bld)
    text = "\n".join(lines)
    assert "cmake" in text and "-DCMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG" \
        in text


def test_build_combo_fresh_removes_old_dir(tmp_path, monkeypatch):
    """--fresh：先删旧的 combo 目录再重建（复用旧产物的脏状态不留）。"""
    bld = tmp_path / "bld" / "g++-64-O2"
    bld.mkdir(parents=True)
    (bld / "stale.txt").write_text("old")
    monkeypatch.setattr(builder, "run_logged", lambda *a, **k: (0, 1))
    monkeypatch.setattr(builder, "precheck_artifacts",
                        lambda path: (True, ["t1"]))
    monkeypatch.setattr(state_mod, "source_id", lambda root: "g1")
    builder.build_combo(make_combo(), str(tmp_path), str(bld),
                        str(tmp_path / "logs"), "cmake", make_tc(),
                        generator="Ninja", fresh=True)
    assert not (bld / "stale.txt").exists()
    assert bld.exists()                       # 目录重建、state 重写
    assert (bld / state_mod.STATE_FILE).exists()


def test_build_combo_dry_run_shows_pre_hook_chain(tmp_path, monkeypatch):
    """dry-run 打印的必须是真正会执行的那条（带 hook 时是整串 shell）。"""
    lines = []
    builder.build_combo(make_combo(), str(tmp_path),
                        str(tmp_path / "b"), str(tmp_path / "l"), "cmake",
                        make_tc(), generator="Ninja", pre_hook="env.sh",
                        dry=True, say=lines.append, plat="unix")
    text = "\n".join(lines)
    assert "bash -c" in text and "env.sh" in text


def test_build_combo_records_failure_and_writes_state(tmp_path, monkeypatch):
    bld = str(tmp_path / "bld")
    logs = str(tmp_path / "logs")
    monkeypatch.setattr(builder, "run_logged",
                        lambda *a, **k: (2, 3))       # configure 失败
    monkeypatch.setattr(builder, "precheck_artifacts",
                        lambda path: (False, []))
    monkeypatch.setattr(state_mod, "source_id", lambda root: "g1234")
    res = builder.build_combo(make_combo(), str(tmp_path), bld, logs, "cmake",
                              make_tc(), generator="Ninja")
    assert res.rc_cfg == 2 and res.rc_build is None
    assert res.failed and not res.artifacts_ok
    st = state_mod.read_state(bld)
    assert st["rc"]["cfg"] == 2 and st["src_id"] == "g1234"


def test_build_combo_success_path_runs_build_then_precheck(tmp_path,
                                                           monkeypatch):
    calls = []
    bld = str(tmp_path / "bld")
    logs = str(tmp_path / "logs")
    monkeypatch.setattr(builder, "run_logged",
                        lambda cmd, cwd, log, **k: (calls.append(cmd),
                                                    (0, 1))[1])
    monkeypatch.setattr(builder, "precheck_artifacts",
                        lambda path: (True, ["t1", "t2"]))
    monkeypatch.setattr(state_mod, "source_id", lambda root: "g1")
    res = builder.build_combo(make_combo(), str(tmp_path), bld, logs, "cmake",
                              make_tc(), generator="Ninja", jobs=3)
    assert res.ok and res.rc_cfg == 0 and res.rc_build == 0
    assert len(calls) == 2                      # configure + build
    assert "t1" in res.cases


def test_log_path_naming_is_combo_prefixed(tmp_path):
    path = builder.log_path(str(tmp_path), make_combo(cxx="clang++", opt=1),
                            builder.BUILD_LOG)
    assert os.path.basename(path) == "clang++-64-O1.build.log"


def test_cmake_args_msvc_keeps_release_crt_flags():
    from runtests.toolchain import MSVC, Toolchain
    tc = Toolchain("cl", "cl", MSVC, 64)
    args = builder.cmake_args_for(make_combo(opt=2), tc)
    release = [a for a in args
               if a.startswith("-DCMAKE_CXX_FLAGS_RELEASE=")][0]
    assert "/MD" in release and "/O2" in release


def test_build_combo_old_cmake_build_tail_is_dashdash_j(tmp_path,
                                                        monkeypatch):
    """cmake_ver=(3,5) 必须一路接到 `cmake --build . -- -jN`（u16 教训的
    接线证据：cli 启动行已探到版本，build_combo 不许自行吞掉）。"""
    calls = []

    def fake_run_logged(cmd, cwd, log, **kw):
        calls.append(list(cmd))
        return 0, 1

    monkeypatch.setattr(builder, "run_logged", fake_run_logged)
    monkeypatch.setattr(builder, "precheck_artifacts",
                        lambda path: (True, ["t1"]))
    monkeypatch.setattr(state_mod, "source_id", lambda root: "g1")
    res = builder.build_combo(make_combo(), str(tmp_path),
                              str(tmp_path / "bld"), str(tmp_path / "logs"),
                              "cmake", make_tc(), generator="Ninja", jobs=2,
                              cmake_ver=(3, 5, 1))
    assert res.ok
    assert calls[1] == ["cmake", "--build", ".", "--", "-j2"]
    # 现代面同参数直拼
    calls[:] = []
    builder.build_combo(make_combo(), str(tmp_path), str(tmp_path / "bld2"),
                        str(tmp_path / "logs"), "cmake", make_tc(),
                        generator="Ninja", jobs=2, cmake_ver=(3, 22))
    assert calls[1] == ["cmake", "--build", ".", "-j2"]
