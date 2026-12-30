"""runner 单测：正则转义、参数拆分、任务展开、全局核预算并发（全打桩）。"""

from __future__ import absolute_import

import re
import threading
import time

from conftest import FakeListCases, RecordingExecutor, make_combo

from runtests import runner


def test_case_pattern_anchors_and_escapes_meta():
    assert runner.case_pattern("unit_bitset_test") == "^unit_bitset_test$"
    # 用例名含正则元字符时按方括号转义（ERE 里反斜杠转义不可靠）
    assert runner.case_pattern("a+b.c") == "^a[+]b[.]c$"


def test_split_ctest_args_separates_selectors():
    filters, extra = runner.split_ctest_args(
        '-R "unique_ptr" --output-on-failure -E slow')
    assert filters == ["-R", "unique_ptr", "-E", "slow"]
    assert extra == ["--output-on-failure"]


def test_split_ctest_args_keeps_benign_flags_as_extra():
    _filters, extra = runner.split_ctest_args("--timeout 60 --rerun-failed")
    assert extra == ["--timeout", "60", "--rerun-failed"]


def test_make_task_uses_cwd_instead_of_test_dir(tmp_path):
    combo = make_combo()
    task = runner.make_task(combo, str(tmp_path), str(tmp_path / "logs"),
                            "unit_bitset_test", [])
    # ctest < 3.20 无 --test-dir：一律 cwd 进构建目录，全版本通吃
    assert "--test-dir" not in task["cmd"]
    assert task["cwd"] == str(tmp_path)
    assert task["cmd"][:4] == ["ctest", "-R", "^unit_bitset_test$",
                               "--output-on-failure"]


def test_make_task_appends_extra_args(tmp_path):
    task = runner.make_task(make_combo(), "/b", "/l", "t", ["--timeout",
                                                            "60"])
    assert task["cmd"][-2:] == ["--timeout", "60"]


def test_plan_tasks_expands_case_level_pairs(tmp_path):
    combo_a, combo_b = make_combo(cxx="g++"), make_combo(cxx="clang++")
    listing = FakeListCases({"g++": ["t1", "t2"], "clang++": ["t3"]})
    tasks, plans, problems = runner.plan_tasks(
        [(combo_a, "/b/g++-64-O2"), (combo_b, "/b/clang++-64-O2")],
        str(tmp_path), list_cases=listing)
    assert len(tasks) == 3 and not problems
    assert plans == {"g++-64-O2": {"registered": 2, "scheduled": 2},
                     "clang++-64-O2": {"registered": 1, "scheduled": 1}}
    # 提交顺序跨 combo 轮转（否则短用例下池子会先吃光 A 组合 = 伪混跑）
    assert [t["combo"].name for t in tasks] == ["g++-64-O2", "clang++-64-O2",
                                                "g++-64-O2"]


def test_interleave_round_robins_across_combos():
    got = runner.interleave([["a1", "a2", "a3", "a4"], ["b1"], ["c1", "c2"]])
    assert got == ["a1", "b1", "c1", "a2", "c2", "a3", "a4"]


def test_interleave_handles_empty_and_single():
    assert runner.interleave([]) == []
    assert runner.interleave([[], ["x1"]]) == ["x1"]
    assert runner.interleave([["only"]]) == ["only"]


def test_plan_tasks_reports_empty_combo_as_build_failed(tmp_path):
    listing = FakeListCases({}, rc=8)
    tasks, _plans, problems = runner.plan_tasks(
        [(make_combo(), "/b/g++-64-O2")], str(tmp_path), list_cases=listing)
    assert tasks == []
    assert any("BUILD-FAILED" in p for p in problems)


def test_plan_tasks_registered_count_ignores_filters(tmp_path):
    """账本口径：--ctest-args 只改「跑哪些」，不改 reg= 的全量注册数。"""
    def listing(bld, filters=None):
        return (["t1"], 0, "") if filters else (["t1", "t2", "t3"], 0, "")

    tasks, plans, _p = runner.plan_tasks([(make_combo(), "/b/g++-64-O2")],
                                         str(tmp_path),
                                         ctest_args="-R t1",
                                         list_cases=listing)
    assert len(tasks) == 1
    assert plans["g++-64-O2"] == {"registered": 3, "scheduled": 1}



def test_plan_tasks_without_args_uses_single_listing(tmp_path):
    """无过滤时不重复问清单（一次 ctest -N 足够）。"""
    listing = FakeListCases({"g++": ["t1", "t2"]})
    runner.plan_tasks([(make_combo(), "/b/g++-64-O2")], str(tmp_path),
                      list_cases=listing)
    assert len(listing.calls) == 1


def test_plan_tasks_passes_filters_to_listing(tmp_path):
    listing = FakeListCases({"g++": ["t1"]})
    _t, plans, _p = runner.plan_tasks([(make_combo(), "/b/g++-64-O2")],
                                      str(tmp_path),
                                      ctest_args="-R unique_ptr",
                                      list_cases=listing)
    # 第一次带过滤（决定跑哪些），第二次不带（决定账本 reg= 的全量注册数）
    assert listing.calls[0][1] == ["-R", "unique_ptr"]
    assert listing.calls[1][1] == []
    assert plans["g++-64-O2"] == {"registered": 1, "scheduled": 1}


def test_run_tasks_returns_one_result_per_task(tmp_path):
    combo = make_combo()
    tasks = [runner.make_task(combo, "/b", str(tmp_path), name, [])
             for name in ("t1", "t2", "t3")]
    ex = RecordingExecutor(fail_cases=("t2",))
    results = runner.run_tasks(tasks, jobs=2, executor=ex)
    assert len(results) == 3
    assert [r.rc for r in results] == [0, 8, 0]
    assert sum(1 for r in results if not r.ok) == 1


def test_run_tasks_respects_global_worker_budget(tmp_path):
    """并发证据：N=3 时同时在跑的任务数不得超过 3（全局预算非每 combo）。"""
    combo = make_combo()
    tasks = [runner.make_task(combo, "/b", str(tmp_path), "t%d" % i, [])
             for i in range(9)]
    state = {"now": 0, "max": 0}
    lock = threading.Lock()

    def counting_executor(cmd, cwd, log, lk, env=None):
        lock.acquire()
        state["now"] += 1
        state["max"] = max(state["max"], state["now"])
        lock.release()
        time.sleep(0.02)
        lock.acquire()
        state["now"] -= 1
        lock.release()
        return 0, ""

    results = runner.run_tasks(tasks, jobs=3, executor=counting_executor)
    assert len(results) == 9
    assert state["max"] <= 3
    if runner.ThreadPoolExecutor is not None:
        assert state["max"] > 1              # 真的并发了，不是串行


def test_run_tasks_single_job_is_serial(tmp_path):
    combo = make_combo()
    tasks = [runner.make_task(combo, "/b", str(tmp_path), "t%d" % i, [])
             for i in range(3)]
    ex = RecordingExecutor()
    runner.run_tasks(tasks, jobs=1, executor=ex)
    assert len(ex.calls) == 3


def test_default_executor_writes_log_block(tmp_path):
    # 真子进程路径用 echo 走一遍：证明判据来自 rc，且日志块可读回
    log = str(tmp_path / "x.ctest.log")
    rc, _text = runner._default_executor(["echo", "hi"], str(tmp_path), log,
                                         threading.Lock())
    assert rc == 0
    body = open(log).read()
    assert "hi" in body and "rc=0" in body


def test_stamp_has_milliseconds_and_zone():
    text = runner.stamp()
    # 毫秒级 + Z 尾：混跑交错证据的分辨率基础
    assert re.match(r"^\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d\.\d{3}Z$", text), text


def test_default_executor_logs_start_and_done(tmp_path):
    log = str(tmp_path / "y.ctest.log")
    runner._default_executor(["echo", "x"], str(tmp_path), log, None)
    body = open(log).read()
    started = re.search(r"^\$ \[([^\]]+)\]", body, re.MULTILINE).group(1)
    done = re.search(r"done=\[([^\]]+)\]", body).group(1)
    assert started.endswith("Z") and done.endswith("Z")
    assert started <= done


def test_lane_command_ceil_division():
    assert runner.lane_command(8, 3) == 3
    assert runner.lane_command(4, 4) == 1
    assert runner.lane_command(2, 8) == 1


def test_run_lanes_batches_per_combo(tmp_path):
    ex = RecordingExecutor()
    results = runner.run_lanes([(make_combo(cxx="g++"), "/b/g++-64-O2"),
                                (make_combo(cxx="clang++"),
                                 "/b/clang++-64-O2")],
                               str(tmp_path), jobs=4, executor=ex)
    assert len(results) == 2
    assert all("-j" in call["cmd"] for call in ex.calls)


def test_run_combos_end_to_end_with_stubs(tmp_path):
    combo_a = make_combo(cxx="g++")
    combo_b = make_combo(cxx="clang++")
    listing = FakeListCases({"g++": ["t1", "t2"], "clang++": ["t3"]})
    ex = RecordingExecutor(fail_cases=("t3",))
    results, plans, problems = runner.run_combos(
        [(combo_a, str(tmp_path / "g++-64-O2")),
         (combo_b, str(tmp_path / "clang++-64-O2"))],
        jobs=2, ctest_args=None, executor=ex, list_cases=listing,
        logs=str(tmp_path / "logs-rt"))
    assert len(results) == 3 and not problems
    assert plans["g++-64-O2"]["scheduled"] == 2
    assert sum(1 for r in results if not r.ok) == 1
