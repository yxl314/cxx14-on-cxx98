"""`python3 gates/runtests <子命令>` 的命令行装配与流程编排。

子命令
    build  按组合 × 位数 × 优化档编译（combo 间串行，combo 内 -jN）
    test   对已构建的 combo 跑 ctest（默认 case 级全局并发）
    run    build + test 一体
    list   列出 build_dir 下各 combo 的 state
    clean  删除 build_dir（必须 --yes）

`-- <透传>`：第一个独立 `--` 之后的参数原样追加到 cmake configure 参数
末尾，不解析、不校验。

`--san`：build/test/run 通用的 sanitizer 通道，取值 asan/ubsan 逗号子集。
非空时追加编译与 linker 旗标，combo 名加 `-san` 后缀，精确子集写入
state.json；MSVC/cl 直接拒绝。运行环境注入见 runner 模块头。

`--combos` 点名复跑时按该格 state 的 `cxx_path` 复原原始驱动
（recover_driver）；参数展开路径以本次 --cxx 为准。

退出码：0 全绿；1 有失败格（fail-soft，失败格不中断其它格）；2 用法/环境错误。
"""


import argparse
import os
import shutil
import sys
from collections import namedtuple

from . import builder
from . import combos as combos_mod
from . import report as report_mod
from . import runner
from . import state as state_mod
from . import toolchain

EXIT_OK = 0
EXIT_FAIL = 1
EXIT_USAGE = 2

_HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_ROOT = os.path.dirname(os.path.dirname(_HERE))


def say(text):
    sys.stdout.write("%s\n" % text)
    sys.stdout.flush()


def default_jobs():
    """默认总核预算 = CPU 核数。"""
    try:
        import multiprocessing
        return max(1, multiprocessing.cpu_count())
    except (ImportError, NotImplementedError):     # pragma: no cover
        return 1


def split_passthrough(argv):
    """把 argv 切成 (给 argparse 的部分, `--` 之后的透传部分)。

    自己切而不用 argparse 的 REMAINDER：argparse 会把独立的 `--` 吃掉。
    """
    argv = list(argv)
    if "--" in argv:
        idx = argv.index("--")
        return argv[:idx], argv[idx + 1:]
    return argv, []


def _add_build_args(parser):
    parser.add_argument("--cxx", default="g++",
                        help="编译器别名/路径，逗号多值：g++/gcc/clang++/"
                             "clang/cl/cl32（cl=x64 MSVC，cl32=x86 MSVC；"
                             "也接受绝对路径，用于 wrapper 场景）")
    parser.add_argument("--bits", default="64",
                        help="指针位数，逗号或区间：32,64 / 64（默认 64）")
    parser.add_argument("--opt", default="2",
                        help="优化档，逗号或区间：0,1,2,3 / 0-3（默认 2）")
    parser.add_argument("--combos", default="",
                        help="直接点名组合（逗号分隔 <cc>-<bits>-O<opt>，"
                             "如 g++-64-O2,clang++-64-O3）；给了它就忽略 "
                             "--cxx/--bits/--opt")
    parser.add_argument("-j", "--jobs", type=int, default=None,
                        help="**总核数预算**（默认=CPU 核数）：combos 之间"
                             "串行，combo 内构建工具用满 N；test 阶段为 "
                             "(combo,case) 全局任务池宽度")
    parser.add_argument("--generator", default="",
                        help="显式 CMake 生成器（默认自动：PATH 有 ninja→"
                             "Ninja，否则 Unix Makefiles / Windows 视 --cxx "
                             "选 NMake 或 MSYS）")
    parser.add_argument("--pre-hook", default="",
                        help="每格 configure/build 前执行的环境钩子脚本"
                             "（vcvars/zcvs、devtoolset 等）。与 cmake 必须"
                             "同进程环境，故整串经一次 shell 调用："
                             "win=cmd /c 'call <hook> && cmake ...'，"
                             "unix=bash -c '. <hook> && cmake ...'")
    parser.add_argument("--infra", default="auto", choices=("auto", "on",
                                                            "off"),
                        help="映射 -DCXX14_ENABLE_INFRA_TESTS：auto=cmake"
                             "<3.5 关，否则开（默认 auto）")
    parser.add_argument("--root", default=DEFAULT_ROOT,
                        help="源根（默认=本包上两级，即仓库根）")
    parser.add_argument("--build-dir", default="",
                        help="构建根（默认 <root>/bld-rt；每格子目录 "
                             "<build_dir>/<combo>）")
    parser.add_argument("--logs", default="",
                        help="日志根（默认 <build_dir>/logs-rt）")
    return parser


def _add_san_arg(parser):
    """--san：build/test/run 共用。"""
    parser.add_argument("--san", default="",
                        help="sanitizer 通道，逗号子集：asan,ubsan（默认"
                             "空=关闭）。FLAGS_RELEASE 追加 -fsanitize=…"
                             " -fno-omit-frame-pointer -g，并同步注入 "
                             "-DCMAKE_EXE_LINKER_FLAGS=同一条 -fsanitize "
                             "串；combo 名加 -san 后缀（sanitizer 产物与"
                             "普通格目录分开），子集记入 state.json。"
                             "MSVC/cl 不支持（直接拒绝退出码 2）。test "
                             "侧 `--combos g++-64-O2 --san asan,ubsan` "
                             "定位 san 格")
    return parser


def _add_test_args(parser):
    parser.add_argument("--all", action="store_true",
                        help="对 build_dir 下所有带有效 state 的 combo 跑测试")
    parser.add_argument("--schedule", default="case",
                        choices=("case", "lane"),
                        help="并发调度：case=所有 (combo,case) 进同一个 N"
                             "-worker 池（默认，多组合真混跑，总并发=N）；"
                             "lane=每 combo 一条 ctest -j ceil(N/lane数)"
                             "串行带（保守）")
    parser.add_argument("--ctest-args", default="",
                        help="透传给 ctest 的参数（如 \"-R unique_ptr\"）。"
                             "过滤语义=与单用例正则取交集：先 ctest -N 预筛"
                             "清单，再逐个用例精确跑")
    parser.add_argument("--strict-state", action="store_true",
                        help="state 源标识不一致时判红阻断（默认只警告）")
    return parser


def _add_report_args(parser):
    parser.add_argument("--json", default="",
                        help="把结构化汇总（combos × rc × 日志路径）写到该"
                             "路径")
    parser.add_argument("--dry-run", action="store_true",
                        help="只打印展开的组合与完整命令行，不做任何执行/"
                             "写盘")
    return parser


def build_parser():
    parser = argparse.ArgumentParser(
        prog="runtests",
        description="跨平台测试矩阵构建/运行驱动器（编译器 × 位数 × 优化档，"
                    "一性别名一格命令，日志与 state 自动记账）")
    sub = parser.add_subparsers(dest="cmd")

    p_build = sub.add_parser("build", help="按参数编译各组合")
    _add_build_args(p_build)
    _add_san_arg(p_build)
    p_build.add_argument("--fresh", action="store_true",
                         help="先删该 combo 的构建目录再重建（默认复用）")
    _add_report_args(p_build)

    p_test = sub.add_parser("test", help="对已构建组合跑 ctest（case 级并发）")
    p_test.add_argument("--combos", default="",
                        help="要测的 combo 名（逗号分隔，如 g++-64-O2）；"
                             "或用 --all 扫 build_dir")
    p_test.add_argument("--root", default=DEFAULT_ROOT, help="源根")
    p_test.add_argument("--build-dir", default="", help="构建根（默认 "
                        "<root>/bld-rt）")
    p_test.add_argument("--logs", default="",
                        help="日志根（默认 <build_dir>/logs-rt）")
    p_test.add_argument("-j", "--jobs", type=int, default=None,
                        help="**总核数预算**（默认=CPU 核数）")
    _add_test_args(p_test)
    _add_san_arg(p_test)
    _add_report_args(p_test)

    p_run = sub.add_parser("run", help="build + test 一体（参数并集）")
    _add_build_args(p_run)
    _add_san_arg(p_run)
    p_run.add_argument("--fresh", action="store_true",
                       help="先删该 combo 的构建目录再重建")
    _add_test_args(p_run)
    _add_report_args(p_run)

    p_list = sub.add_parser("list", help="列 build_dir 下各 combo 的 state")
    p_list.add_argument("--root", default=DEFAULT_ROOT, help="源根")
    p_list.add_argument("--build-dir", default="", help="构建根（默认 "
                        "<root>/bld-rt）")

    p_clean = sub.add_parser("clean", help="删 build_dir（防误删：必须 --yes）")
    p_clean.add_argument("--root", default=DEFAULT_ROOT, help="源根")
    p_clean.add_argument("--build-dir", default="", help="构建根（默认 "
                        "<root>/bld-rt）")
    p_clean.add_argument("--yes", action="store_true",
                         help="确认删除（不给就拒绝，退出码 2）")
    return parser


def resolve_paths(args):
    """补齐 root/build_dir/logs 三件套（绝对化）。"""
    root = os.path.abspath(args.root)
    bld = os.path.abspath(args.build_dir or os.path.join(root, "bld-rt"))
    # list/clean 子命令没有 --logs 参数：缺失时用默认值即可
    logs = os.path.abspath(getattr(args, "logs", "")
                           or os.path.join(bld, "logs-rt"))
    return root, bld, logs


def combo_dir(bld_root, combo):
    """单个 combo 的构建目录（combo 名即目录名）。

    combo 名通常已由 combos.combo_name 收敛；这里再防一次分隔符与前导点，
    避免目录落到构建根之外（clean 会整树删除）。
    """
    name = combo.name
    seps = [os.sep] + ([os.altsep] if os.altsep else [])
    if name in ("", ".", "..") or any(sep in name for sep in seps):
        safe = combos_mod.alias_for_spec(name)
        say("  ! combo 名 %r 含目录分隔符，已收敛为 %r" % (name, safe))
        name = safe
    return os.path.join(bld_root, name)


def discover_combos(bld_root):
    """扫 build_dir 下带 .rt-state.json 的子目录 → [Combo]（按名排序）。"""
    found = []
    if not os.path.isdir(bld_root):
        return found
    for name in sorted(os.listdir(bld_root)):
        if state_mod.read_state(os.path.join(bld_root, name)) is None:
            continue
        parsed, err = combos_mod.parse_combo_names(name)
        if parsed:
            found.append(parsed[0])
    return found


def check_states(pairs, want_src_id, strict, rep):
    """test 前的 state 校验：不一致默认警告；--strict-state 才判红。

    判红通过将行标为 blocked（跳过其用例），不中途退出，保证矩阵一次
    跑完并给出全貌。
    """
    by_name = dict((row.name, row) for row in rep.rows)
    bad = []
    for combo, bld in pairs:
        state, notes = state_mod.check_state(bld, want_src_id)
        for note in notes:
            say("  ! %s: %s" % (combo.name, note))
        if notes and strict:
            bad.append(combo.name)
            row = by_name.get(combo.name)
            if row is not None:
                row.blocked = True
                row.notes.append("state 校验失败（--strict-state 阻断）")
    return bad


BuildPlan = namedtuple("BuildPlan",
                       "root bld_root logs combos san cmake cmake_ver "
                       "infra plat jobs toolchains")


def recover_driver(combo, tc, bld):
    """点名复跑时按该格 state 的 `cxx_path` 复原原始驱动；返回 Toolchain。

    构建目录名只含短别名，`--combos` 点名复跑若只按别名解析会退化为裸
    命令名。当 state 记录的驱动路径存在，且其短别名与当前 combo 一致时，
    改用该路径并附加说明；参数展开路径（--cxx/--bits/--opt）不调用此函数。
    """
    state = state_mod.read_state(bld)
    if not state:
        return tc
    recorded = str(state.get("cxx_path") or "")
    if not recorded or recorded == tc.exe or not os.path.isfile(recorded):
        return tc
    if (combos_mod.alias_for_spec(recorded)
            != combos_mod.alias_for_spec(combo.cxx)):
        return tc
    note = "驱动按 state 复原 %s → %s" % (tc.exe, recorded)
    return toolchain.Toolchain(tc.alias, recorded, tc.family, tc.bits,
                               notes=tc.notes + [note])


def plan_toolchains(combos, san, pre_hook, bld_root=None, from_names=False):
    """逐 combo 解析工具链；返回 ({combo 名: Toolchain}, 错误消息或 None)。

    参数级/环境级错误（别名冲突、路径不存在、san×cl 不支持、cmake 缺失）
    在开跑前以退出码 2 返回；MSVC 缺 pre-hook 只警告，因为用户可能已在
    Developer 命令行环境中运行。

    bld_root 与 from_names 同时给出（--combos 点名）时才做 state 驱动复原。
    """
    toolchains = {}
    for combo in combos:
        tc, err = toolchain.resolve_cxx(combo.cxx, combo.bits)
        if err:
            return None, err
        if san and tc.is_msvc:
            # cl 的 sanitizer 不在承诺面：参数级拒绝，不进矩阵
            return None, toolchain.san_msvc_error(combo.name)
        if bld_root and from_names:
            tc = recover_driver(combo, tc, combo_dir(bld_root, combo))
        toolchains[combo.name] = tc
        if tc.is_msvc and not pre_hook:
            say("  ! %s: MSVC 需要 vcvars 环境，建议 --pre-hook "
                "\"vcvarsall.bat x64|x86\"（否则大概率 configure 失败）"
                % combo.name)
    return toolchains, None


def build_plan(args):
    """算齐 build 的全部前置决定项；返回 (BuildPlan 或 None, 码或 None)。

    参数级/环境级判定集中在此；进入执行阶段后即按 fail-soft 跑完整张矩阵。
    """
    root, bld_root, logs = resolve_paths(args)
    san, san_err = toolchain.parse_san(getattr(args, "san", ""))
    if san_err:
        say("[runtests] 参数错误：%s" % san_err)
        return None, EXIT_USAGE
    combos, err = combos_mod.resolve_combos(
        cxx=getattr(args, "cxx", None), bits=getattr(args, "bits", None),
        opt=getattr(args, "opt", None), names=args.combos or None, san=san)
    if err:
        say("[runtests] 参数错误：%s" % err)
        return None, EXIT_USAGE
    if not os.path.isdir(root):
        say("[runtests] 参数错误：源根不存在：%s" % root)
        return None, EXIT_USAGE
    cmake = builder.find_cmake()
    if not cmake:
        say("[runtests] 环境错误：找不到 cmake（可用环境变量 CMAKE 指定）")
        return None, EXIT_USAGE
    cmake_ver = builder.cmake_version(cmake)
    try:
        infra = builder.infra_value(args.infra, cmake_ver)
    except ValueError as exc:
        say("[runtests] 参数错误：%s" % exc)
        return None, EXIT_USAGE
    toolchains, tc_err = plan_toolchains(combos, san, args.pre_hook, bld_root,
                                         bool(args.combos))
    if tc_err:
        say("[runtests] 参数错误：%s" % tc_err)
        return None, EXIT_USAGE
    plan = BuildPlan(root=root, bld_root=bld_root, logs=logs, combos=combos,
                     san=san, cmake=cmake, cmake_ver=cmake_ver, infra=infra,
                     plat=toolchain.platform_name(),
                     jobs=args.jobs or default_jobs(), toolchains=toolchains)
    return plan, None


def announce_build(plan):
    """矩阵摘要两行：执行环境一行，本次展开的格子清单一行。"""
    say("runtests build：cmake=%s (%d.%d) infra=%s san=%s jobs=%d(总核预算"
        ") 平台=%s 源根=%s"
        % (plan.cmake, plan.cmake_ver[0], plan.cmake_ver[1], plan.infra,
           ",".join(plan.san) or "off", plan.jobs, plan.plat, plan.root))
    say("展开组合 %d 格：%s"
        % (len(plan.combos), ", ".join(c.name for c in plan.combos)))


def report_build_row(res, row):
    """一格 build 的记账行：三个 rc、产物预检、warn 计数、耗时 + 备注。"""
    say("  rc cfg=%s build=%s 产物预检=%s warn=%d sec=%d"
        % (report_mod.rc_text(res.rc_cfg),
           report_mod.rc_text(res.rc_build),
           "ok" if res.artifacts_ok else "FAIL", row.warn,
           int(round(res.seconds))))
    for note in res.notes:
        say("  · %s" % note)


def build_one(args, extra, plan, combo, rep):
    """单格：选生成器 → builder.build_combo → 登记进 Report。

    dry-run 不登记也不出记账行（没有 rc 与日志可记），返回 (res, None)；
    命令行的展开由 builder.build_combo 的 say 回调负责。
    """
    bld = combo_dir(plan.bld_root, combo)
    generator = (args.generator
                 or toolchain.pick_generator(
                     plan.toolchains[combo.name].family, plan.plat))
    say("- %s  [%s]" % (combo.name, generator))
    for note in plan.toolchains[combo.name].notes:
        say("  · %s: %s" % (combo.name, note))
    res = builder.build_combo(
        combo, plan.root, bld, plan.logs, plan.cmake,
        plan.toolchains[combo.name], infra=plan.infra, generator=generator,
        extra=extra, pre_hook=args.pre_hook or None, jobs=plan.jobs,
        fresh=getattr(args, "fresh", False), dry=args.dry_run, say=say,
        plat=plan.plat, cmake_ver=plan.cmake_ver)
    if args.dry_run:
        return res, None
    return res, rep.add_build_result(res)


def do_build(args, extra):
    """build 阶段编排；返回 (Report, 退出码或 None)（None=继续跑 test）。"""
    plan, code = build_plan(args)
    if code is not None:
        return None, code
    rep = report_mod.Report(logs=plan.logs)
    announce_build(plan)
    for combo in plan.combos:
        res, row = build_one(args, extra, plan, combo, rep)
        if row is not None:
            report_build_row(res, row)
    if args.dry_run:
        if extra:
            say("透传 cmake 参数：%s" % " ".join(extra))
        say("（dry-run：未执行任何命令，未创建任何目录）")
        return rep, EXIT_OK
    return rep, None


def select_test_pairs(args, bld_root):
    """test 子命令的选格：--all 扫盘 / --combos 点名；返回 (pairs, 码或 None)。

    点名 + --san 时把 san 开关位套到每格以定位 `<combo>-san` 目录；--all
    扫出的目录名已带 -san 位，无需再给 --san。
    """
    san, san_err = toolchain.parse_san(getattr(args, "san", ""))
    if san_err:
        say("[runtests] 参数错误：%s" % san_err)
        return None, EXIT_USAGE
    if getattr(args, "all", False):
        selected = discover_combos(bld_root)
        if not selected:
            say("[runtests] %s 下没有带 state 的 combo（先 build 或给 "
                "--combos）" % bld_root)
            return None, EXIT_USAGE
    else:
        selected, err = combos_mod.parse_combo_names(args.combos or "",
                                                     san=san)
        if err:
            say("[runtests] 参数错误：test 需要 --combos A,B 或 --all"
                "（%s）" % err)
            return None, EXIT_USAGE
    return [(c, combo_dir(bld_root, c)) for c in selected], None


def fill_row_from_state(row, state, logs, combo):
    """把 state 中的 rc 与构建日志折进 ComboRow（test-only 复原）。"""
    rc = state.get("rc") or {}
    row.rc_cfg = rc.get("cfg")
    row.rc_build = rc.get("build")
    row.build_ok = (row.rc_cfg == 0 and row.rc_build == 0)
    build_log = builder.log_path(logs, combo, builder.BUILD_LOG)
    if os.path.isfile(build_log):
        row.logs["build"] = build_log
        row.warn = builder.count_warnings(build_log)


def rows_from_states(pairs, logs):
    """从各格 state 复原报告行（无 state 或构建失败都留 BUILD-FAILED 备注）。

    无 state 表示这格未 build 过；rc 不全 0 表示构建不可信。两种情况都不
    让 ctest 产生 Not Run 假象。
    """
    rep = report_mod.Report(logs=logs)
    for combo, bld in pairs:
        row = report_mod.ComboRow(combo, bld)
        state = state_mod.read_state(bld)
        if state:
            fill_row_from_state(row, state, logs, combo)
        else:
            row.notes.append("无 state（未 build 过？）")
        if not row.build_ok:
            row.notes.append("ctest 记 BUILD-FAILED（无成功构建产物）")
        rep.add_row(row)
    return rep


def test_dry_run(args, runnable, logs, jobs):
    """test 的 dry-run：把每个单用例任务的实际命令铺开给人看，一条不执行。"""
    tasks, _plans, _problems = runner.plan_tasks(
        runnable, logs, ctest_args=args.ctest_args or None, say=say)
    say("展开单用例任务 %d 个（schedule=%s，全局并发=%d）；样例前 5 条："
        % (len(tasks), args.schedule, jobs))
    for task in tasks[:5]:
        say("  cd %s && %s" % (task["cwd"], " ".join(task["cmd"])))
    say("（dry-run：未执行任何命令）")


def do_test(args, rep, root, bld_root, logs, extra, pairs=None):
    """test 阶段编排（rep 已有 build 行时在其上追加；test 子命令自建）。"""
    if pairs is None:
        pairs, code = select_test_pairs(args, bld_root)
        if code is not None:
            return rep, code
    if rep is None:
        rep = rows_from_states(pairs, logs)

    jobs = args.jobs or default_jobs()
    src_id = state_mod.source_id(root)
    say("runtests test：combos=%d jobs=%d(总核预算) schedule=%s 源标识=%s"
        % (len(pairs), jobs, args.schedule, src_id))
    bad_state = check_states(pairs, src_id, args.strict_state, rep)
    runnable = [(c, b) for (c, b) in pairs if c.name not in bad_state]
    if not runnable:
        say("  无可运行的 combo（state 校验全部阻断或无成功构建）")
        return rep, None              # 交给收尾：出表 + 按红格给退出码

    if args.dry_run:
        test_dry_run(args, runnable, logs, jobs)
        return rep, EXIT_OK

    results, plans, problems = runner.run_combos(
        runnable, jobs=jobs, schedule=args.schedule,
        ctest_args=args.ctest_args or None, say=say, logs=logs)
    rep.apply_test_results(results, plans)
    for problem in problems:
        rep.notes.append(problem)
    return rep, None


def finish(args, rep, dry=False):
    """统一收尾：MATRIX 日志 + 人读表 + json + 退出码。"""
    if rep is None:
        return EXIT_USAGE
    if dry:
        return EXIT_OK
    path = rep.write_matrix_log()
    say(rep.render_table())
    if path:
        say("MATRIX 日志：%s" % path)
    if args.json:
        say("JSON 汇总：%s" % rep.write_json(args.json))
    return rep.exit_code()


def cmd_list(args, extra=None):
    """`list` 子命令：列出 build_dir 下各格的 state。"""
    _root, bld_root, _logs = resolve_paths(args)
    found = discover_combos(bld_root)
    if not found:
        say("%s 下没有带 .rt-state.json 的 combo" % bld_root)
        return EXIT_OK
    say("%-22s %-12s %-4s %-3s %-12s %-18s %-20s %-11s %s"
        % ("combo", "src_id", "bits", "opt", "san", "generator", "built_utc",
           "rc(cfg/build)", "compiler"))
    for combo in found:
        bld = combo_dir(bld_root, combo)
        st = state_mod.read_state(bld) or {}
        rc = st.get("rc") or {}
        say("%-22s %-12s %-4s %-3s %-12s %-18s %-20s %-11s %s"
            % (combo.name, (st.get("src_id") or "?")[:12], st.get("bits"),
               st.get("opt"), ",".join(st.get("san") or []) or "-",
               (st.get("generator") or "?")[:16],
               st.get("built_utc"),
               "%s/%s" % (rc.get("cfg"), rc.get("build")),
               (st.get("compiler_version_line") or "?")))
    say("共 %d 格（构建根：%s）" % (len(found), bld_root))
    return EXIT_OK


def cmd_clean(args, extra=None):
    """`clean` 子命令：删除整个 build_dir（必须 --yes）。"""
    _root, bld_root, _logs = resolve_paths(args)
    if not args.yes:
        say("[runtests] 拒绝删除 %s：clean 必须显式加 --yes（防误删）"
            % bld_root)
        return EXIT_USAGE
    if not os.path.isdir(bld_root):
        say("%s 不存在，无需清理" % bld_root)
        return EXIT_OK
    shutil.rmtree(bld_root, ignore_errors=True)
    say("已删除 %s" % bld_root)
    return EXIT_OK


def cmd_build(args, extra):
    """`build` 处理器：只构建，出 rc 表与退出码。"""
    rep, code = do_build(args, extra)
    if code is not None:
        return code
    return finish(args, rep, dry=args.dry_run)


def cmd_test(args, extra):
    """`test` 处理器：只对已构建的格子跑 ctest（报告行从 state 复原）。"""
    root, bld_root, logs = resolve_paths(args)
    rep, code = do_test(args, None, root, bld_root, logs, extra)
    if code is not None:
        return code
    return finish(args, rep, dry=args.dry_run)


def tested_pairs(rep):
    """run 的 test 段输入 = 构建成功的格；返回 (pairs, 被跳过的格名)。"""
    return ([(row.combo, row.bld) for row in rep.rows if row.build_ok],
            [row.name for row in rep.rows if not row.build_ok])


def dry_run_pairs(args, bld_root):
    """run --dry-run 的 test 段输入：按同一套参数重新展开 combo 名。

    dry-run 不落盘，只能重新展开参数；参数级错误已由 do_build 检查过。
    """
    built, _err = combos_mod.resolve_combos(
        cxx=args.cxx, bits=args.bits, opt=args.opt,
        names=args.combos or None,
        san=toolchain.parse_san(getattr(args, "san", ""))[0])
    return [(c, combo_dir(bld_root, c)) for c in (built or [])]


def cmd_run(args, extra):
    """`run` 处理器：build + test 一体（构建未通过的格不进 ctest）。"""
    rep, code = do_build(args, extra)
    if code is not None:
        return code
    root, bld_root, logs = resolve_paths(args)
    if args.dry_run:
        rep, code = do_test(args, rep, root, bld_root, logs, extra,
                            pairs=dry_run_pairs(args, bld_root))
        if code is not None:
            return code
        return finish(args, rep, dry=True)
    pairs, skipped = tested_pairs(rep)
    if skipped:
        say("构建未通过的格跳过 ctest：%s" % ",".join(skipped))
    if not pairs:
        say("没有可测的格（全部构建失败）")
        return finish(args, rep)
    rep, code = do_test(args, rep, root, bld_root, logs, extra, pairs=pairs)
    if code is not None:
        return code
    return finish(args, rep)


# 子命令 → 处理器（统一签名 handler(args, extra)；extra = `--` 之后的透传段）
CMD_HANDLERS = {
    "build": cmd_build,
    "test": cmd_test,
    "run": cmd_run,
    "list": cmd_list,
    "clean": cmd_clean,
}


def main(argv=None):
    """入口：切分 `--` 透传 → 解析参数 → 按 CMD_HANDLERS 表分发给子命令处理器。"""
    argv = list(sys.argv[1:] if argv is None else argv)
    head, extra = split_passthrough(argv)
    parser = build_parser()
    args = parser.parse_args(head)
    if not args.cmd:
        parser.print_help()
        return EXIT_USAGE
    if extra:
        say("透传给 cmake 的尾段参数：%s" % " ".join(extra))
    handler = CMD_HANDLERS.get(args.cmd)
    if handler is None:
        say("[runtests] 未知子命令：%s" % args.cmd)   # pragma: no cover
        return EXIT_USAGE                            # pragma: no cover
    return handler(args, extra)
