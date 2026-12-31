"""ctest 驱动：case 级全局并发调度，兼容旧版 ctest。

并发模型
    每个 (combo, case) 是独立任务，统一放入 jobs-worker 池，总并发等于
    jobs；任务按 combo 轮转交错提交，短用例下也能填满核心并让多个 combo
    交错执行。

兼容与判定
  * ctest < 3.20 无 `--test-dir`，一律 `cwd=构建目录` 执行。
  * 以子进程 rc 判定：0 为 PASS，其余为 FAIL（含超时/无法执行）。
  * 单用例正则 `^<case>$`（ERE 元字符用方括号转义）。

--ctest-args
    选择类参数（-R/-E/-L/-LE）先交给 `ctest -N` 预筛，再对保留的用例逐个
    精确运行；其余参数原样透传给每个单用例任务。

--san 运行环境
    仅 san 格、仅 Linux 注入 UBSAN_OPTIONS=print_stacktrace=1 与
    ASAN_OPTIONS=detect_leaks=1；用户外部已设置的同名变量保留不覆盖。
"""


import os
import sys
import threading
import time

from concurrent.futures import ThreadPoolExecutor

from . import builder
from . import rtproc

CTEST_LOG = "ctest"

# 影响 ctest 用例选择的参数（其余参数原样透传给每个单用例任务）
_FILTER_OPTS = ("-R", "-E", "-L", "-LE")
_FILTER_FLAGS = ("--tests-regex", "--exclude-regex",
                 "--label-regex", "--label-exclude")


class CaseResult:
    """一个 (combo, case) 任务的执行结果。"""

    __slots__ = ("combo", "case", "rc", "seconds", "log", "output")

    def __init__(self, combo, case, rc, seconds, log, output=""):
        self.combo = combo
        self.case = case
        self.rc = rc
        self.seconds = seconds
        self.log = log
        self.output = output

    @property
    def ok(self):
        return self.rc == 0


def ere_escape(text):
    """POSIX ERE 元字符转义（ctest -R 用 ERE，反斜杠转义不可靠，用方括号）。"""
    out = []
    for ch in text:
        out.append("[%s]" % ch if ch in r"\^$.|?*+()[]" else ch)
    return "".join(out)


def case_pattern(case):
    """单用例精确匹配正则。"""
    return "^%s$" % ere_escape(case)


def san_env(san, env=None, plat=None):
    """san 格的子进程环境注入；返回 None = 继承当前环境。

    只看 san 是否非空，Linux 上同时注入 ASAN_OPTIONS 与 UBSAN_OPTIONS；
    env 缺省以 os.environ 为底，已存在的同名变量不覆盖。
    """
    if not tuple(san or ()):
        return None
    plat = sys.platform if plat is None else plat
    if not str(plat).startswith("linux"):
        return None
    out = dict(os.environ if env is None else env)
    out.setdefault("ASAN_OPTIONS", "detect_leaks=1")
    out.setdefault("UBSAN_OPTIONS", "print_stacktrace=1")
    return out


def split_ctest_args(text):
    """`--ctest-args` 串 → (选择类参数列表, 其余透传参数列表)。

    选择类（-R/-E/-L/-LE 及其值）用于 `ctest -N` 预筛；其余（如
    --output-on-failure、--repeat-until-fail）追加到每个单用例任务。
    """
    import shlex
    try:
        tokens = shlex.split(text or "")
    except ValueError:
        tokens = (text or "").split()
    chosen, extra, i = [], [], 0
    while i < len(tokens):
        tok = tokens[i]
        key, _, inline = tok.partition("=")
        if key in _FILTER_OPTS or key in _FILTER_FLAGS:
            chosen.append(tok)
            if not inline and i + 1 < len(tokens):
                chosen.append(tokens[i + 1])
                i += 1
        else:
            extra.append(tok)
        i += 1
    return chosen, extra


def stamp(now=None):
    """毫秒级 UTC 时刻串（如 `2026-12-30T11:29:10.482Z`）。

    毫秒级戳可区分同一秒内启动的短用例，便于从 combo 日志观察任务交错。
    """
    now = time.time() if now is None else now
    return "%s.%03dZ" % (time.strftime("%Y-%m-%dT%H:%M:%S",
                                       time.gmtime(now)),
                         int((now % 1) * 1000))


def _default_executor(cmd, cwd, log, lock, env=None):
    """执行任务并把输出追加进该 combo 的 ctest 日志。

    日志块记录启动与完成时刻，以便核对多个 combo 的交错执行；判据只看
    子进程 rc。env=None 继承当前环境，san 格由 make_task 准备环境。
    并发追加通过 lock 串行化。
    """
    started = stamp()
    rc, text = rtproc.capture(cmd, cwd=cwd, timeout=rtproc.case_timeout(),
                              env=env)
    block = "$ [%s] %s\n%s\nrc=%d done=[%s]\n\n" % (
        started, " ".join(cmd), text, rc, stamp())
    _append_locked(log, block, lock)
    return rc, text


def _append_locked(log, block, lock):
    """把一段文本追加到日志（lock 为 None 时直接追加）。"""
    if not log:
        return
    data = block.encode("utf-8", "replace")
    if lock is not None:
        lock.acquire()
    try:
        try:
            handle = open(log, "ab")
        except OSError:
            return
        try:
            handle.write(data)
        finally:
            handle.close()
    finally:
        if lock is not None:
            lock.release()


def make_task(combo, bld, logs, case, extra_args):
    """一个单用例任务：cmd + cwd（cwd 代替 --test-dir，兼容 ctest < 3.20）。"""
    cmd = (["ctest", "-R", case_pattern(case), "--output-on-failure"]
           + list(extra_args))
    return {"combo": combo, "case": case, "cwd": bld, "cmd": cmd,
            "log": builder.log_path(logs, combo, CTEST_LOG),
            "env": san_env(combo.san)}


def interleave(buckets):
    """把每个 combo 的任务队列轮转合并（A1,B1,A2,B2,…，长的尾巴接尾）。

    按 combo 首尾相接提交会让 worker 池先跑完 A 再跑 B，退化成交替失效的
    串行带；轮转提交保证任意时刻在飞的任务覆盖多个 combo。
    """
    out, idx = [], 0
    while True:
        took = False
        for bucket in buckets:
            if idx < len(bucket):
                out.append(bucket[idx])
                took = True
        if not took:
            return out
        idx += 1


def plan_tasks(combos, logs, ctest_args=None, list_cases=None, say=None):
    """按 (combo, case) 展开任务清单；返回 (tasks, plans, problems)。

    plans[combo 名] = {"registered": 全量注册用例数, "scheduled": 本轮进池数}。
    registered 是 MATRIX 行 `reg=` 的口径；带 --ctest-args 过滤时额外调用
    一次不带过滤的 `ctest -N` 取得全量注册数。

    list_cases 可注入（测试用）。某 combo 列不出用例时记入 problems 并跳过，
    由调用方按 BUILD-FAILED 处理。
    """
    list_cases = list_cases or builder.list_cases
    tasks, plans, problems = [], {}, []
    split = split_ctest_args(ctest_args) if ctest_args else ([], [])
    filters, extra = split
    buckets = []
    for combo, bld in combos:
        # 有用户过滤时先让 ctest 自己做预筛（以它的正则方言为准），再对
        # 留下来的每个用例以 ^<case>$ 精确跑；两步合起来 = 交集语义。
        names, rc, _text = list_cases(bld, filters)
        scheduled = len(names)
        registered = scheduled
        if filters:
            all_names, _rc2, _t2 = list_cases(bld, None)
            registered = len(all_names)
        plans[combo.name] = {"registered": registered,
                             "scheduled": scheduled}
        if not names:
            problems.append("%s: ctest -N 无用例（rc=%d），按 BUILD-FAILED 记"
                            % (combo.name, rc))
            if say:
                say("  ! %s: ctest -N 列不出用例（rc=%d）" % (combo.name, rc))
            continue
        if say:
            say("  · %s: %d 个用例%s"
                % (combo.name, len(names),
                   "（已按 --ctest-args 预筛）" if filters else ""))
        buckets.append([make_task(combo, bld, logs, case, extra)
                        for case in names])
    tasks = interleave(buckets)
    return tasks, plans, problems


def run_tasks(tasks, jobs=1, executor=None, say=None):
    """N-worker 全局任务池跑完所有 (combo,case)；返回 CaseResult 列表。

    并发语义：全局 **总** 并发 = jobs（不是每 combo jobs）；jobs<=1
    或单个任务时直接串行执行。
    """
    executor = executor or _default_executor
    # 每个 combo 一份 ctest 日志；并发追加同一文件时按日志加锁串行化。
    locks = dict((task["log"], threading.Lock()) for task in tasks)
    results = []

    def _one(task):
        lock = locks.get(task["log"])
        started = time.time()
        rc, text = executor(task["cmd"], task["cwd"], task["log"], lock,
                            env=task.get("env"))
        return CaseResult(task["combo"].name, task["case"], rc,
                          time.time() - started, task["log"], text)

    if jobs <= 1 or len(tasks) <= 1:
        for task in tasks:
            results.append(_one(task))
        return results

    with ThreadPoolExecutor(max_workers=max(1, int(jobs))) as pool:
        for res in pool.map(_one, tasks):
            results.append(res)
    return results


def lane_command(jobs, lanes):
    """lane 模式每带并行度：ceil(N / lane 数)（保守模式用，非默认）。"""
    lanes = max(1, int(lanes))
    jobs = max(1, int(jobs))
    return -(-jobs // lanes)


def run_lanes(combos, logs, jobs=1, ctest_args=None, executor=None, say=None):
    """lane 调度：每 combo 一条 `ctest -j ceil(N/lane数)`，带间串行。

    保守备选。返回 CaseResult 列表（每 combo 一条聚合结果，case 名记为 "<lane>"）。
    """
    executor = executor or _default_executor
    filters, extra = split_ctest_args(ctest_args)
    results = []
    width = lane_command(jobs, len(combos) or 1)
    for combo, bld in combos:
        log = builder.log_path(logs, combo, CTEST_LOG)
        # lane 模式不过滤清单：选择类参数直接交给这条 ctest 自己处理。
        cmd = (["ctest"] + list(filters) + ["-j", str(width),
                                            "--output-on-failure"]
               + list(extra))
        started = time.time()
        rc, text = executor(cmd, bld, log, None, env=san_env(combo.san))
        results.append(CaseResult(combo.name, "<lane>", rc,
                                  time.time() - started, log, text))
        if say:
            say("  lane %s: rc=%d (-j%d)" % (combo.name, rc, width))
    return results


def run_combos(combos, jobs=1, schedule="case", ctest_args=None,
               executor=None, list_cases=None, say=None, logs=None):
    """test 子命令的调度入口；返回 (results, plans, problems)。

    combos: [(Combo, build_dir)]；schedule=case（默认，全局核预算混跑）
    或 lane（每 combo 一条带，带间串行）。
    """
    first_bld = combos[0][1] if combos else "."
    logs = logs or os.path.join(os.path.dirname(first_bld.rstrip("/\\")),
                                "logs-rt")
    if not os.path.isdir(logs):
        os.makedirs(logs)
    tasks, plans, problems = plan_tasks(
        combos, logs, ctest_args=ctest_args, list_cases=list_cases, say=say)
    if schedule == "lane":
        results = run_lanes(combos, logs, jobs=jobs,
                            ctest_args=ctest_args, executor=executor,
                            say=say)
    else:
        results = run_tasks(tasks, jobs=jobs, executor=executor, say=say)
    return results, plans, problems
