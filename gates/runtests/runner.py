"""ctest 驱动：case 级全局核预算调度（多 combo 真混跑）+ 兼容老 ctest。

为什么是 case 级并发
    多组合矩阵里每个 ctest 用例都是独立小进程（单测 TU 几秒级）。若按
    「每 combo 一条 ctest -j」串行带跑，短用例下先跑的组合会把核用不满；
    把所有 (combo, case) 对子丢进同一个 N-worker 任务池，总并发正好
    等于 N 核，且不同组合天然交错执行（日志时间戳可交叉验证）。

兼容与判据
    * ctest < 3.20 无 `--test-dir`：一律用 `cwd=构建目录` 执行 `ctest ...`
      （ctest 从 2.x 起就支持在当前目录跑），全版本通吃。
    * 运行判据 = 子进程 rc（subprocess），不信 shell 解析期变量；
      rc==0 记 PASS，其余记 FAIL（含超时/无法执行）。
    * 单用例正则 = `^<case>$`（ERE 元字符按方括号转义，防用例名含 +/.）。

--ctest-args 交集语义
    用户过滤（如 `-R unique_ptr`）先作用于 `ctest -N` 清单——过滤交给
    ctest 自己的正则方言，再对留下来的每个用例跑 `^<case>$`；两步合起来
    等价于「用户 pattern ∩ 单用例」，且避免我们自研正则与 ctest 不一致。

--san 格的运行环境
    sanitizer 报要能归因才有价值：UBSAN_OPTIONS=print_stacktrace=1（否则
    UB 报只有一行没有栈）、ASAN_OPTIONS=detect_leaks=1（linux 上开
    LeakSanitizer，本库零泄漏承诺要求默认查）。仅对 san 格、仅 linux
    注入；用户外部已设的同名变量保留不覆盖（可加 suppressions 之类）。
"""

from __future__ import absolute_import

import os
import sys
import threading
import time

try:                                        # py3 内置；py2 需 futures 背port
    from concurrent.futures import ThreadPoolExecutor
except ImportError:                          # pragma: no cover
    ThreadPoolExecutor = None

from . import builder
from . import rtproc

CTEST_LOG = "ctest"

# 影响 ctest 用例选择的参数（其余参数原样透传给每个单用例任务）
_FILTER_OPTS = ("-R", "-E", "-L", "-LE")
_FILTER_FLAGS = ("--tests-regex", "--exclude-regex",
                 "--label-regex", "--label-exclude")


class CaseResult(object):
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
    """san 格的子进程环境注入；返回 None = 继承当前环境（不适用的场合）。

    口径见模块头「--san 格的运行环境」。判定只看「san 非空」：combo
    名携带的是开关位、精确子集以 state.json 为准，两个变量一并给足，
    不按子集细分（不过度设计）。env 缺省以 os.environ 为底。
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

    秒级不够用：短用例整格都在同一秒内跑完，秒级戳看不出两个组合的启动
    交错；毫秒级就能直接从两份 combo 日志读出 A/B 交替。
    """
    now = time.time() if now is None else now
    return "%s.%03dZ" % (time.strftime("%Y-%m-%dT%H:%M:%S",
                                       time.gmtime(now)),
                         int((now % 1) * 1000))


def _default_executor(cmd, cwd, log, lock, env=None):
    """真执行：启动/完成时刻 + 输出**追加**进该 combo 的 ctest 日志。

    判据只认 rc（不经 shell，避免 $? 被中间命令覆盖的老坑）。
    env=None 继承当前环境；san 格由 make_task/run_lanes 备好注入串
    （见 san_env）。
    块头=启动时刻、块尾=完成时刻：把两份 combo 日志的时刻放到一条时间线上，
    就能直接读出两个组合的启动/完成交错——这就是「全局 N-worker 真混跑」
    的落地证据，不必另开调度跟踪文件。
    并发追加由 lock 串行化，块与块之间不会互相啃掉半行。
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
        except (OSError, IOError):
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
    """把每个 combo 的任务队列**轮转**合并（A1,B1,A2,B2,…，长的尾巴接尾）。

    为什么不能按 combo 首尾相接提交：worker 池按提交顺序取任务，本库用例
    只有 20ms 量级，首尾相接会先把 A 组合几百个用例跑完才轮到 B——名义上
    「全局 N-worker」，实测退化成 lane 串行带（日志时间戳可复现），既失去
    混跑提效，也让「一格早红、另一格仍在跑」的观察窗口消失。轮转提交保证
    任意时刻在飞的用例覆盖多个组合。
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
    registered 是 MATRIX 行 `reg=` 的口径（六机账本：c7=350 / win11≈504）；
    带 --ctest-args 过滤时两者不同——过滤只影响跑哪些，不改账本数字，
    所以过滤态下多问一次不带过滤的 `ctest -N`（一次清单枚举，成本可忽略）。

    list_cases 可注入（单测打桩 ctest -N）。某 combo 列不出用例 → 记问题
    并跳过（该格由调用方按 BUILD-FAILED 处理，不给 Not Run 假象）。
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

    并发语义：全局 **总** 并发 = jobs（不是每 combo jobs）。无
    concurrent.futures（py2 未装 futures 背port）时退化为串行并说明，
    功能等价只是慢。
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

    if ThreadPoolExecutor is None or jobs <= 1 or len(tasks) <= 1:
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

    保守备选（老 ctest/输出交叉难读时用）。返回 CaseResult 列表（每 combo
    一条聚合结果，case 名记为 "<combo>(batch)"）。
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
