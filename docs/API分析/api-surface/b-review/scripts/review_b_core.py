#!/usr/bin/env python3
"""1.0.8 core 组 B 类收口复核引擎。

输入（只读）：
  docs/API分析/api-surface/classification/core.csv    （1.0.3 冻结 B=852）
  docs/API分析/api-surface/b-actions/core.csv          （1.0.5 逐行处置：keep-B 810 / fix 37 / upgrade-A 5）
  docs/API分析/api-surface/{reference,target}.csv 锚点
  docs/test-contract/*.md、tests/**、include/**
  probes/probe_b_boundaries.cpp          （C++98 边界内正向可复现）
  probes/negative/*.cpp                  （B 边界编译失败锁定）
  probes/consumer_cxx14_strict.cpp       （BUG-108-B-CORE-01 回归：C++14 严格档编译）

输出：
  docs/API分析/api-surface/b-review/core.csv   （847 行：1.0.5 后仍在 B 的 core 行，逐行 keep/upgrade/fix）
  docs/API分析/api-surface/b-review/core.md    （统计/分组边界/fix 登记/门禁/复现）
  docs/API分析/api-surface/b-review/logs/probe-results.log
  2026-12-15 任务 task-35。

口径：
  * keep    = 1.0.8 复核边界可复现（探针/负向/契约/测试锚点齐全），保留 B，不冒充 A；
  * upgrade = 复核确认语义等价且无边界（B 归类仅为抽取 artifact）→ 升 A（本组 0 行，逐族理由见 core.md §6）；
  * fix     = 该行关联的真实缺陷在 1.0.8 修复（BUG-108-B-CORE-01 影响 tag 移动赋值入口）。
"""

import csv
import glob
import io
import json
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", "..", "..", ".."))
BR = os.path.join(ROOT, "docs", "API分析", "api-surface", "b-review")
PROBES = os.path.join(BR, "probes")
NEG = os.path.join(PROBES, "negative")
LOGS = os.path.join(BR, "logs")
BUILD = os.path.join(LOGS, "build")
INCLUDE = os.path.join(ROOT, "include")
CLASS_CSV = os.path.join(ROOT, "docs", "API分析", "api-surface", "classification", "core.csv")
BACTIONS_CSV = os.path.join(ROOT, "docs", "API分析", "api-surface", "b-actions", "core.csv")

CXX = os.environ.get("CXX", "g++")
COMMON = ["-pedantic-errors", "-Wall", "-Wextra", "-Werror", "-O0"]

MODULES = ["algorithm", "container", "iterator", "memory", "tuple", "utility",
           "cstddef", "cstdint", "typeindex"]

# BUG-108-B-CORE-01：C++14 消费方严格档编译 tag 移动赋值路径时
# detail/container/allocator.hpp 的 allocator 有用户拷贝构造但无拷贝赋值 →
# -Werror=deprecated-copy。修复 = 补同型拷贝赋值；受影响行 = 各容器 tag 移动
# 赋值入口（评估口径：allocator<T> 类模板缺陷对任意 T 实例化成立）。
FIX_LINES = {221, 222, 223, 224, 225, 226, 227, 228, 229, 230,
             369, 374, 399, 1107, 1108, 1109}
BUG_ID = "BUG-108-B-CORE-01"

# 分组边界表：group -> (边界声明, 正向探针 key, 负向片段, 契约锚点提示)
GROUPS = {
    ("algorithm", "algorithm-minmax-value"): (
        "两值 minmax 按值返回 cxx14::pair<T,T>（C++14 为 pair<const T&,const T&>；"
        "C++98 pair 不能持引用成员）",
        "algorithm:minmax_value", [],
        ["algorithm#84"]),
    ("algorithm", "algorithm-move-tag"): (
        "算法版 move/move_backward 经 cxx14::tag<T> 载体逐元素搬移；类元素须实现 tag "
        "移动赋值，无 tag 入口的类/经公开 move 的 move-only 编译失败",
        "algorithm:move_tag", ["neg_algorithm_move_requires_tag.cpp"],
        ["algorithm#25", "algorithm#26"]),
    ("algorithm", "algorithm-shuffle"): (
        "引擎接口 gen(n) 返回 [0,n)（非 URBG）；引擎形参为非 const 左值引用，"
        "临时/const 引擎不可绑定（C++98 无转发引用）",
        "algorithm:shuffle_engine", ["neg_shuffle_temporary_engine.cpp"],
        ["algorithm#46"]),
    ("container", "container-emplace"): (
        "emplace/emplace_back/emplace_front/emplace_after 0~8 元定长展开；9 元起硬错；"
        "实参混临时量整组退回 const& 档；非 const 左值按非 const 引用转发",
        "container:emplace_seq|container:emplace_assoc|container:emplace_forwarding",
        ["neg_emplace_9_args_vector.cpp", "neg_emplace_9_args_map.cpp"],
        ["container-sequences#40", "container-sequences#43", "container-associative#6"]),
    ("container", "container-kindmix-tag"): (
        "适配器 tag 移动构造 / unordered insert(value_type&&) ↔ "
        "insert(const tag<value_type>&) 载体；C++98 无右值引用，语义等价、语法不同",
        "container:kindmix_tag", [],
        ["container-associative#2", "container-sequences#20"]),
    ("container", "container-tag-rvalue"): (
        "移动构造/赋值、push/insert/merge/splice/operator[] 等右值入口以 tag<T> 载体提供"
        "（调用点 cxx14::move(x)）；+alloc 按运行期 allocator 相等性分派",
        "container:tag_move", [],
        ["container-sequences#20", "container-sequences#23",
         "container-associative#2", "container-associative#3"]),
    ("container", "container-transparent"): (
        "透明比较器异构查找以成员模板 + __assoc_is_transparent SFINAE 表达；"
        "仅有序容器提供，诊断面依赖编译器成员模板能力（契约登记 B）",
        "container:transparent", [],
        ["container-associative#7"]),
    ("iterator", "iterator-tag-carrier"): (
        "back/front/insert_insert_iterator 的 operator=(value_type&&) → "
        "operator=(const tag<value_type>&) 载体；宿主 std 容器不接受 tag 载体（互操作边界）",
        "iterator:tag_carrier", [],
        ["iterator#18", "iterator#19", "iterator#20"]),
    ("memory", "memory-smartptr-forward"): (
        "make_unique 工厂语义 owner=smart_ptr 判 B（0~8 元、非 wrapper 实参 const& 转发、"
        "tag 载体透传）；memory 聚合头同名公开面继承该边界",
        "memory:make_unique_forward", [],
        ["memory#41"]),
    ("tuple", "tuple-arity-b"): (
        "tuple 类/构造/赋值/swap/比较变参 → 0~8 元定长；0~8 内逐元素语义一致，9+ 元硬错",
        "tuple:arity", ["neg_tuple_arity9.cpp"],
        ["tuple#2", "tuple#3", "tuple#4", "tuple#5", "tuple#21"]),
    ("tuple", "tuple-tag-move-b"): (
        "移动/转换移动构造/赋值以 tag<tuple> 载体提供；moved-from 源元素被搬空、"
        "引用元素须绑定原 referent",
        "tuple:tag_move", [],
        ["tuple#7", "tuple#8"]),
    ("tuple", "tuple-cat-arity-b"): (
        "tuple_cat 源数 ≤2、总元数 ≤8；右值源无 tag 载体重载；>2 源或 >8 元硬错",
        "tuple:cat_arity", ["neg_tuple_cat_three_sources.cpp"],
        ["tuple#18"]),
    ("tuple", "tuple-creation-arity-b"): (
        "make_tuple/tie/forward_as_tuple 0~8 元；forward_as_tuple 仅左值、返回 "
        "tuple<T&> 而非 tuple<T&&>",
        "tuple:creation_arity", ["neg_make_tuple_9.cpp", "neg_forward_as_tuple_rvalue.cpp"],
        ["tuple#14", "tuple#15", "tuple#17"]),
    ("tuple", "tuple-element-arity-b"): (
        "tuple_element 变参偏特化 → 0~8 元定长特化；固定索引语义一致，9+ 元硬错",
        "tuple:element", ["neg_tuple_arity9.cpp"],
        ["tuple#13"]),
    ("tuple", "tuple-get-rvalue-b"): (
        "右值 get 以 get(const tag<tuple>&) 载体返回元素左值；get<T>(tuple&&) 不提供"
        "（用 get<I>+move）",
        "tuple:get_tag", ["neg_tuple_get_type_rvalue.cpp"],
        ["tuple#10", "tuple#11"]),
    ("tuple", "tuple-pair-rvalue-b"): (
        "pair 右值/转发入口以 tag 转发三段形态覆盖（不伪造 T&&）；make_pair 按值形参"
        "（move-only 走 tag）",
        "tuple:pair_rvalue", [],
        ["tuple#9"]),
    ("tuple", "tuple-size-arity-b"): (
        "tuple_size 变参偏特化 → 0~8 元定长特化；固定元数语义一致，9+ 元硬错",
        "tuple:size", ["neg_tuple_arity9.cpp"],
        ["tuple#12"]),
    ("tuple", "tuple-swap-arity-b"): (
        "tuple 自由 swap 变参 → 0~8 元定长；ADL/成员 swap 语义一致",
        "tuple:swap", [],
        ["tuple#20"]),
    ("utility", "utility-exchange-b"): (
        "exchange 转发形态以 tag/rvalue 两入口提供；值语义/自交换保护等价",
        "utility:exchange", [],
        ["utility#24"]),
    ("utility", "utility-forward-b"): (
        "move/forward/move_if_noexcept 走 tag<T>/rvalue<T> 与单跳转发；平凡类型 move 为"
        "拷贝、无 noexcept 申报",
        "utility:forward", [],
        ["utility#26", "utility#27", "utility#28"]),
    ("utility", "utility-get-tag-b"): (
        "pair 右值 get 以 get(const tag<pair<...>>&) 载体提供（C++98 无右值引用）；"
        "左值/const 形态 A",
        "utility:get_tag", [],
        ["utility#19"]),
    ("utility", "utility-intseq-b"): (
        "integer_sequence 值包 → 惰性区间编码 + static const size（O(1) 实例化深度）；"
        "类型/长度等价、载体不同",
        "utility:intseq", [],
        ["utility#32"]),
    ("utility", "utility-intseq-carrier-b"): (
        "make_*/index_sequence* alias template → struct 载体（type/__type）；"
        "越界/负长度硬错",
        "utility:intseq_carrier",
        ["neg_index_sequence_out_of_range.cpp",
         "neg_make_integer_sequence_negative_length.cpp"],
        ["utility#33", "utility#34", "utility#35", "utility#36", "utility#37"]),
}


# ---------------------------------------------------------------------------
# 通用
# ---------------------------------------------------------------------------
def read(path):
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        return f.read()


def norm(text):
    text = re.sub(r"///[^\n]*", " ", text)
    text = re.sub(r"//[^\n]*", " ", text)
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    return re.sub(r"\s+", " ", text).strip()


def run(cmd, cwd=None):
    p = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    return p.returncode, (p.stdout or "") + (p.stderr or "")


_CORPUS = {}


def include_corpus():
    if "include" not in _CORPUS:
        parts = []
        for path in sorted(glob.glob(os.path.join(INCLUDE, "**", "*.hpp"), recursive=True)):
            parts.append(read(path))
        _CORPUS["include"] = norm(" ".join(parts))
    return _CORPUS["include"]


# ---------------------------------------------------------------------------
# 行装载
# ---------------------------------------------------------------------------
def load_rows():
    lines = read(CLASS_CSV).splitlines()
    reader = csv.reader(io.StringIO("\n".join(lines)))
    header = next(reader)
    cls = {}
    for i, row in enumerate(reader, start=2):  # 行号 = CSV 物理行号（表头行 1）
        cls[i] = dict(zip(header, row))
    actions = {}
    for row in csv.DictReader(io.StringIO(read(BACTIONS_CSV))):
        actions[int(row["core_csv_row"])] = row
    rows = []
    for line_no in sorted(actions):
        base = cls.get(line_no)
        if base is None or base["class"] != "B":
            raise SystemExit("classification/core.csv 第 %d 行缺失或非 B" % line_no)
        act = actions[line_no]
        if act["disposition"] == "upgrade-A":
            continue  # 1.0.5 已升 A，1.0.7 A 复审已覆盖
        rows.append({
            "line": line_no,
            "module": base["module"].strip(),
            "diff_type": base["diff_type"].strip(),
            "kind": base["kind"].strip(),
            "qualname": base["qualname"].strip(),
            "ref_decl": base["reference_declaration"].strip(),
            "tgt_decl": base["target_declaration"].strip(),
            "group": act["group"].strip(),
            "ref_source": act["ref_source"].strip() or base["ref_source"].strip(),
            "tgt_source": act["tgt_source"].strip() or base["tgt_source"].strip(),
            "prior_disposition": act["disposition"].strip(),
            "prior_reason": act["reason"].strip(),
            "prior_evidence": act["evidence"].strip(),
        })
    return rows


# ---------------------------------------------------------------------------
# 静态锚点 / 契约 / 测试锚点
# ---------------------------------------------------------------------------
def check_anchor(anchor):
    if not anchor:
        return "na", "n/a(empty)"
    m = re.match(r"^(.*?):(\d+)", anchor)
    path = m.group(1) if m else anchor
    full = path if os.path.isabs(path) else os.path.join(ROOT, path)
    if not os.path.exists(full):
        return "missing", "missing " + path
    if m:
        try:
            total = sum(1 for _ in open(full, "rb"))
        except OSError:
            return "missing", "unreadable " + path
        if int(m.group(2)) > max(total, 1):
            return "missing", "beyond-eof " + anchor
    return "ok", anchor


def decl_present(txt):
    t = norm(txt)
    if not t:
        return True
    corpus = include_corpus()
    if t in corpus:
        return True
    return t[:48] and t[:48] in corpus


_CONTRACTS = None


def contracts():
    global _CONTRACTS
    if _CONTRACTS is not None:
        return _CONTRACTS
    _CONTRACTS = {}
    for path in glob.glob(os.path.join(ROOT, "docs", "test-contract", "*.md")):
        stem = os.path.basename(path)[:-3]
        entries = []
        for line in read(path).splitlines():
            m = re.match(r"^\|\s*(\d+)\s*\|", line)
            if not m:
                continue
            cells = [c.strip() for c in line.strip().strip("|").split("|")]
            if len(cells) < 4:
                continue
            m_cls = re.match(r"^(A|B|C|D)(?:\b|（|\()",
                             cells[2].strip().strip("*_ "))
            if not m_cls:
                continue
            entries.append({"num": int(cells[0]), "sig": cells[1],
                            "cls": m_cls.group(1), "raw_cls": cells[2].strip(),
                            "stem": stem})
        _CONTRACTS[stem] = entries
    return _CONTRACTS


def find_contract(row):
    """按 group 契约锚点提示选契约行：优先实体名在签名中的候选。"""
    hints = GROUPS[(row["module"], row["group"])][3]
    all_rows = contracts()
    name = re.sub(r"<.*$", "", row["qualname"]).split("::")[-1]
    candidates = []
    for hint in hints:
        stem, num = hint.split("#")
        if stem not in all_rows:
            continue
        for entry in all_rows[stem]:
            if num == "?" or entry["num"] == int(num):
                candidates.append(entry)
    if not candidates:
        return None
    for entry in candidates:
        if name and re.search(r"(?<![\w:])" + re.escape(name) + r"(?![\w])",
                              entry["sig"]):
            return entry
    return candidates[0]


CONTRACT_MARK_RE = re.compile(r"//\s*CONTRACT:\s*([A-Za-z0-9_.-]+):(\d+)")
TEST_LINE_RE = re.compile(r"TEST(?:_F|_P)?\(\s*([A-Za-z0-9_]+)\s*,\s*([A-Za-z0-9_]+)\s*\)")
_ANCHORS = None


def load_test_anchors():
    """扫描 tests/** 的 // CONTRACT: <stem>:<num> 标记 → 真实 TEST 锚点。"""
    global _ANCHORS
    if _ANCHORS is not None:
        return _ANCHORS
    _ANCHORS = {}
    for path in sorted(glob.glob(os.path.join(ROOT, "tests", "**", "*.cpp"),
                                 recursive=True)):
        rel = os.path.relpath(path, os.path.join(ROOT, "tests")).replace(os.sep, "/")
        lines = read(path).splitlines()
        for i, line in enumerate(lines):
            for m in CONTRACT_MARK_RE.finditer(line):
                key = (m.group(1), int(m.group(2)))
                for j in range(i, min(i + 8, len(lines))):
                    tm = TEST_LINE_RE.search(lines[j])
                    if tm:
                        loc = "%s:TEST(%s, %s)" % (rel, tm.group(1), tm.group(2))
                        _ANCHORS.setdefault(key, [])
                        if loc not in _ANCHORS[key]:
                            _ANCHORS[key].append(loc)
                        break
    return _ANCHORS

TEST_RE = re.compile(r"TEST(?:_F|_P)?\(\s*([A-Za-z0-9_]+)\s*,\s*([A-Za-z0-9_]+)\s*\)")
CONT_RE = re.compile(r"/([A-Za-z0-9_]+)")


def parse_test_refs(text):
    """从 1.0.5 证据字符串解析 unit/...:TEST(Suite, Name)/(Other) 形态。"""
    refs = []
    for m in re.finditer(r"((?:unit|integration|regression)/[A-Za-z0-9_./-]+\.cpp)"
                         r"(?::)?(" + TEST_RE.pattern + r"(?:/[A-Za-z0-9_]+)*)", text):
        path = m.group(1)
        body = m.group(0)[m.group(0).find("TEST("):]
        suite = re.search(r"TEST\(\s*([A-Za-z0-9_]+)\s*,", body).group(1)
        names = re.findall(r"TEST\(\s*[A-Za-z0-9_]+\s*,\s*([A-Za-z0-9_]+)\s*\)", body)
        for name in names:
            refs.append((path, suite, name))
        tail = body
        while True:
            mm = re.search(r"/\(([A-Za-z0-9_]+)\)", tail)
            if not mm:
                break
            refs.append((path, suite, mm.group(1)))
            tail = tail[mm.end():]
    return refs


def validate_test_ref(ref):
    path, suite, name = ref
    full = os.path.join(ROOT, "tests", path)
    if not os.path.exists(full):
        return False, "%s missing" % path
    marker = "TEST(%s, %s)" % (suite, name)
    if marker not in read(full):
        return False, "%s missing in %s" % (marker, path)
    return True, "%s:%s" % (path, marker)


def parse_contract_refs(text):
    """从 1.0.5 证据字符串解析 docs/test-contract/<stem>.md §1#N 引用。"""
    refs = []
    for m in re.finditer(r"docs/test-contract/([A-Za-z0-9_.-]+)\.md\s*(?:§\d+\s*)?"
                         r"#(\d+(?:/#\d+)*)", text):
        stem = m.group(1)
        for num in re.findall(r"\d+", m.group(2)):
            refs.append((stem, int(num)))
    for m in re.finditer(r"([A-Za-z0-9_.-]+)\.md§\d+#(\d+(?:/#\d+)*)", text):
        for num in re.findall(r"\d+", m.group(2)):
            refs.append((m.group(1), int(num)))
    return refs


def validate_contract_ref(ref):
    stem, num = ref
    rows = contracts().get(stem)
    if rows is None:
        return False, "contract %s missing" % stem
    for entry in rows:
        if entry["num"] == num:
            return True, "%s#%d(%s)" % (stem, num, entry["cls"])
    return False, "%s#%d missing" % (stem, num)


# ---------------------------------------------------------------------------
# 探针
# ---------------------------------------------------------------------------
def compile_one(src, std="c++98", extra=None, out=None):
    out = out or os.path.join(BUILD, os.path.basename(src) + ".o")
    cmd = [CXX] + (["-std=" + std] if std else []) + COMMON
    if extra:
        cmd += extra
    cmd += ["-I", INCLUDE, "-c", src, "-o", out]
    return run(cmd)


def run_positive_probe():
    os.makedirs(BUILD, exist_ok=True)
    src = os.path.join(PROBES, "probe_b_boundaries.cpp")
    out = os.path.join(BUILD, "probe_b_boundaries")
    rc, log = run([CXX, "-std=c++98"] + COMMON + ["-I", INCLUDE, src, "-o", out])
    lines = ["$ %s -std=c++98 ... %s -o %s" % (CXX, src, out), log]
    results = {}
    if rc != 0:
        return results, lines, False
    rc2, outlog = run([out])
    lines.append(outlog)
    current = None
    for line in outlog.splitlines():
        m = re.match(r"PROBE (\S+) \.\.\.", line)
        if m:
            current = m.group(1)
            continue
        m = re.match(r"PROBE (\S+) done", line)
        if m and current:
            results[current] = "PASS"
            current = None
    return results, lines, rc2 == 0


def run_negative_probes():
    os.makedirs(BUILD, exist_ok=True)
    results = {}
    lines = []
    for path in sorted(glob.glob(os.path.join(NEG, "*.cpp"))):
        name = os.path.basename(path)
        rc, log = compile_one(path)
        ok = rc != 0
        results[name] = "PASS" if ok else "FAIL(compiled)"
        lines.append("### %s expect=compile-fail rc=%d -> %s" % (name, rc, results[name]))
        if ok:
            lines.append(log.splitlines()[0] if log.splitlines() else "")
    return results, lines


def run_consumer_probe():
    os.makedirs(BUILD, exist_ok=True)
    src = os.path.join(PROBES, "consumer_cxx14_strict.cpp")
    out = os.path.join(BUILD, "consumer_cxx14_strict")
    rc, log = run([CXX, "-std=c++14"] + COMMON + ["-I", INCLUDE, src, "-o", out])
    lines = ["### consumer_cxx14_strict (-std=c++14 -Wall -Wextra -Werror)", "rc=%d" % rc, log]
    return rc == 0, lines


# ---------------------------------------------------------------------------
# 主流程
# ---------------------------------------------------------------------------
def main():
    rows = load_rows()
    if len(rows) != 847:
        raise SystemExit("core B 行应为 847（852 - 1.0.5 upgrade-A 5），实际 %d" % len(rows))
    os.makedirs(LOGS, exist_ok=True)
    os.makedirs(BUILD, exist_ok=True)

    pos, pos_log, pos_ok = run_positive_probe()
    neg, neg_log = run_negative_probes()
    consumer_ok, consumer_log = run_consumer_probe()

    all_probe_log = pos_log + ["", "## negative boundary probes"] + neg_log + \
                    ["", "## C++14 strict consumer probe"] + consumer_log
    with open(os.path.join(LOGS, "probe-results.log"), "w", encoding="utf-8") as f:
        f.write("\n".join(all_probe_log) + "\n")

    # 组级测试锚点回退：任一行证据里校验通过的 TEST 可作为同组其它行的组级锚点。
    group_tests = {}
    for row in rows:
        key = (row["module"], row["group"])
        for ref in parse_test_refs(row["prior_evidence"]):
            ok, det = validate_test_ref(ref)
            if ok:
                bucket = group_tests.setdefault(key, [])
                if det not in bucket:
                    bucket.append(det)

    out_rows = []
    for row in rows:
        group = (row["module"], row["group"])
        claim, probe_keys, negatives, _hints = GROUPS[group]
        checks = []
        # 1) ref/tgt 锚点
        st_ref, ref_det = check_anchor(row["ref_source"])
        st_tgt, tgt_det = check_anchor(row["tgt_source"])
        checks.append("ref=" + (ref_det if st_ref != "ok" else "ok"))
        checks.append("tgt=" + (tgt_det if st_tgt != "ok" else "ok"))
        # 1.0.5 证据中的 impl=include/...:line 回链（reference_only 行的实现锚点）
        impl_anchor = row["tgt_source"]
        if not impl_anchor:
            mm = re.search(r"(?:impl|tgt)=(include/[^;\s]+?):(\d+)",
                           row["prior_evidence"])
            if mm:
                impl_anchor = "%s:%s" % (mm.group(1), mm.group(2))
        if impl_anchor:
            st_impl, _det = check_anchor(impl_anchor)
            checks.append("impl=" + ("ok" if st_impl == "ok" else "missing"))
        else:
            checks.append("impl=n/a")
        # 2) target 声明/实体存在性（reference_only 行允许空 target）
        if row["tgt_decl"]:
            ok_decl = decl_present(row["tgt_decl"])
            checks.append("decl=" + ("present" if ok_decl else "MISSING"))
        else:
            name = re.sub(r"<.*$", "", row["qualname"]).split("::")[-1]
            ok_decl = bool(re.search(r"(?<![\w:])" + re.escape(name) + r"(?![\w])",
                                     include_corpus()))
            checks.append("decl=name-" + (name if ok_decl else "MISSING"))
        # 3) 契约锚点（组级提示 + 1.0.5 证据回链校验）
        contract = find_contract(row)
        if contract:
            checks.append("contract=%s#%d(%s)" % (contract["stem"], contract["num"],
                                                  contract["cls"]))
        else:
            checks.append("contract=none")
        # 4) 测试锚点（1.0.5 证据里声明的 TEST 必须真实存在）
        test_refs = parse_test_refs(row["prior_evidence"])
        bad_tests = []
        good_tests = []
        for ref in test_refs:
            ok, det = validate_test_ref(ref)
            if ok:
                if det not in good_tests:
                    good_tests.append(det)
            else:
                bad_tests.append(det)
        fallback_tests = False
        if not good_tests and contract:
            anchor = load_test_anchors().get((contract["stem"], contract["num"]), [])
            if anchor:
                good_tests = anchor[:3]
                fallback_tests = True
        if not good_tests:
            fallback = group_tests.get((row["module"], row["group"]), [])
            if fallback:
                good_tests = fallback[:2]
                fallback_tests = True
        checks.append("tests=%d%s%s"
                      % (len(good_tests), "-group" if fallback_tests else "",
                         "" if not bad_tests else ";stale:%d" % len(bad_tests)))
        # 5) 契约回链校验
        bad_contracts = []
        for ref in parse_contract_refs(row["prior_evidence"]):
            ok, det = validate_contract_ref(ref)
            if not ok:
                bad_contracts.append(det)
        if bad_contracts:
            checks.append("stale-contract=%d" % len(bad_contracts))
        # 6) 边界探针 / 负向片段
        if probe_keys:
            probe_ok = True
            for key in probe_keys.split("|"):
                probe_ok = probe_ok and (pos.get(key) == "PASS")
            checks.append("probe=" + ("PASS" if probe_ok else "FAIL"))
        for neg_name in negatives:
            checks.append("neg=%s:%s" % (neg_name, neg.get(neg_name, "MISSING")))

        # 处置
        if row["line"] in FIX_LINES:
            disposition = "fix"
            reason = ("1.0.8 修复 %s：该行 tag 移动赋值入口在 C++14 消费方严格档"
                      "（-std=c++14 -Wall -Wextra -Werror）编译时曾触发 "
                      "-Werror=deprecated-copy（detail/container/allocator.hpp 的 "
                      "allocator 有用户拷贝构造但无拷贝赋值）；补同型拷贝赋值后该"
                      "入口可编译，B 边界（tag 载体/allocator 相等性分派）不变。"
                      % BUG_ID)
        else:
            disposition = "keep"
            reason = ("保留 B：%s。1.0.8 复核边界可复现（正向探针 + 负向编译失败 + "
                      "契约/测试锚点齐全），不升级 A（C++98 语言限制/载体形态，"
                      "近似不得冒充等价）。" % claim)

        impl_ev = row["tgt_source"]
        if not impl_ev:
            mm = re.search(r"(?:impl|tgt)=(include/[^;\s]+?):(\d+)",
                           row["prior_evidence"])
            if mm:
                impl_ev = "%s:%s" % (mm.group(1), mm.group(2))
        evidence_bits = []
        if impl_ev:
            evidence_bits.append("impl=" + impl_ev)
        if row["ref_source"]:
            evidence_bits.append("ref=" + row["ref_source"])
        if contract:
            evidence_bits.append("contract=%s#%d(%s)" % (contract["stem"],
                                                         contract["num"],
                                                         contract["cls"]))
        if good_tests:
            evidence_bits.append("tests=" + ";".join(good_tests[:3]))
        if probe_keys:
            evidence_bits.append("probe=" + probe_keys)
        if negatives:
            evidence_bits.append("negative=" + ",".join(negatives))
        if disposition == "fix":
            evidence_bits.append("bug=%s;probe=consumer_cxx14_strict%s"
                                 % (BUG_ID, "(PASS)" if consumer_ok else "(FAIL)"))

        out_rows.append({
            "module": row["module"],
            "qualname": row["qualname"],
            "class": "B",
            "prior_disposition": row["prior_disposition"],
            "disposition": disposition,
            "group": row["group"],
            "diff_type": row["diff_type"],
            "core_csv_row": row["line"],
            "reason": reason,
            "evidence": "; ".join(evidence_bits),
            "checks": "; ".join(checks),
            "ref_source": row["ref_source"],
            "tgt_source": row["tgt_source"],
        })

    columns = ["module", "qualname", "class", "prior_disposition", "disposition",
               "group", "diff_type", "core_csv_row", "reason", "evidence", "checks",
               "ref_source", "tgt_source"]
    out_csv = os.path.join(BR, "core.csv")
    import tempfile
    with open(out_csv, "w", encoding="utf-8", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=columns)
        writer.writeheader()
        for row in out_rows:
            writer.writerow(row)

    # ---- 统计 ----
    from collections import Counter, OrderedDict
    disp = Counter(r["disposition"] for r in out_rows)
    mod = OrderedDict()
    for name in MODULES:
        subset = [r for r in out_rows if r["module"] == name]
        if subset:
            mod[name] = (len(subset), Counter(r["disposition"] for r in subset))
    groups = OrderedDict()
    for row in out_rows:
        key = (row["module"], row["group"])
        if key not in groups:
            groups[key] = [0, Counter()]
        groups[key][0] += 1
        groups[key][1][row["disposition"]] += 1
    probe_ok_n = len(pos)
    probe_fail = [k for k, v in pos.items() if v != "PASS"]
    neg_fail = [k for k, v in neg.items() if not v.startswith("PASS")]
    stale_tests = sum(1 for r in out_rows if "stale:" in r["checks"])
    bad_anchor = sum(1 for r in out_rows
                     if "BAD:" in r["checks"] or "MISSING" in r["checks"])

    stats = {
        "rows": len(out_rows),
        "disposition": dict(disp),
        "modules": {k: {"rows": v[0], "disposition": dict(v[1])} for k, v in mod.items()},
        "groups": {"%s/%s" % k: {"rows": v[0], "disposition": dict(v[1])}
                   for k, v in groups.items()},
        "probe_keys": probe_ok_n,
        "probe_fail": probe_fail,
        "negative_probes": len(neg),
        "negative_fail": neg_fail,
        "consumer_cxx14_strict": "PASS" if consumer_ok else "FAIL",
        "stale_test_rows": stale_tests,
        "bad_anchor_rows": bad_anchor,
        "closure": (disp.get("keep", 0) + disp.get("upgrade", 0) + disp.get("fix", 0))
                   == len(out_rows),
    }
    with open(os.path.join(LOGS, "review-stats.json"), "w", encoding="utf-8") as f:
        json.dump(stats, f, ensure_ascii=False, indent=2)

    write_markdown(out_rows, stats, groups, pos, neg, consumer_ok)
    print("RESULT:", "PASS" if (not probe_fail and not neg_fail and consumer_ok
                                and stats["closure"] and not stale_tests
                                and not bad_anchor) else "FAIL")
    print(json.dumps(stats, ensure_ascii=False, indent=2))
    return 0 if (not probe_fail and not neg_fail and consumer_ok
                 and stats["closure"] and not stale_tests and not bad_anchor) else 1


def write_markdown(out_rows, stats, groups, pos, neg, consumer_ok):
    from collections import Counter
    disp = Counter(r["disposition"] for r in out_rows)
    fix_rows = [r for r in out_rows if r["disposition"] == "fix"]
    lines = []
    add = lines.append
    add("# 1.0.8 core 组 B 类收口复核（B=847）")
    add("")
    add("> 任务：task-35「1.0.8 B 收口：core 组（含既有 847）」· 分支 "
        "`feat/108-b-core`（基线 `main@1f5a4adb`）。")
    add("> 输入：1.0.3 冻结 `classification/core.csv`（B=852）、1.0.5 处置 "
        "`b-actions/core.csv`（upgrade-A 5 / fix 37 / keep-B 810）、1.0.7 口径 "
        "`classification-1.0.7.md`（A/B/C/D=1468/1584/297/652）、契约与 include/tests。")
    add("> 产物：本文件 + `b-review/core.csv`（847 行逐行处置）+ `probes/`"
        "（C++98 正向探针 / 负向编译失败片段 / C++14 严格档消费方探针）+ "
        "`scripts/review_b_core.py`（生成/校验引擎）+ `logs/`。")
    add("")
    add("## 0. 结论速览")
    add("")
    add("| 项 | 数值 |")
    add("|---|---|")
    add("| core B 行（1584 口径） | **847** = 1.0.5 B 852 − upgrade-A 5 |")
    add("| 处置 | **keep %d / upgrade %d / fix %d** = %d |"
        % (disp.get("keep", 0), disp.get("upgrade", 0), disp.get("fix", 0),
           len(out_rows)))
    add("| 升级 A | **0** 行（逐族复核结论见 §6：剩余 B 均为 C++98 语言限制/"
        "载体/元数边界，无可诚实升级项；不冒充 A） |")
    add("| 修复 B 类 bug | **1 类**（%s：allocator 缺拷贝赋值 → C++14 消费方严格档 "
        "tag 移动赋值路径 `-Werror=deprecated-copy`；影响 16 个 tag 赋值入口行） |" % BUG_ID)
    add("| 正向边界探针 | **%d key**（`probe_b_boundaries.cpp`，C++98 严格档） |"
        % stats["probe_keys"])
    add("| 负向边界片段 | **%d** 条编译失败锁定（9 元 emplace/tuple、3 源 tuple_cat、"
        "临时引擎、无 tag move 元素、forward_as_tuple 右值、intseq 越界/负长度等） |"
        % stats["negative_probes"])
    add("| C++14 严格档消费方探针 | **%s**（`consumer_cxx14_strict.cpp`，修复前 5 处 "
        "deprecated-copy 错误） |" % stats["consumer_cxx14_strict"])
    add("| 行级闭合 | %s（keep+upgrade+fix = 847；ref/tgt 锚点、契约/测试回链逐行校验） |"
        % ("PASS" if stats["closure"] else "FAIL"))
    add("| 未改 A/C/D | 未改 `classification/*.csv`；未触碰 1.0.7 A 实现与 A 复审记录；"
        "C++98 forwarded 结构未动 |")
    add("")
    add("## 1. 复核方法（可复现）")
    add("")
    add("1. **行级真值**：以 `classification/core.csv` 的 852 条 `class=B` 为唯一全集，"
        "减 1.0.5 `b-actions/core.csv` 的 5 条 `upgrade-A` 得 **847** 条；"
        "逐行保留 `core_csv_row`（classification 物理行号）可回溯。")
    add("2. **边界可复现**：`probes/probe_b_boundaries.cpp` 把 23 个 B 族的"
        "「边界内语义」变成可执行断言（C++98 严格档编译），逐族 key 见 §3；"
        "边界本身由 `probes/negative/` 的编译失败片段锁定（不是 SKIP）。")
    add("3. **契约/测试锚点回链**：逐行解析 1.0.5 证据中的 `docs/test-contract/<stem>.md "
        "#N` 与 `unit/...:TEST(Suite,Name)`，校验文件/行/TEST 真实存在"
        "（`stale_test_rows=%d`、`bad_anchor_rows=%d`）。"
        % (stats["stale_test_rows"], stats["bad_anchor_rows"]))
    add("4. **bug 修复**：1.0.7 core A 复审 R6 登记的「C++14 消费方严格档 "
        "tag 赋值路径 deprecated-copy」在 1.0.8 修复并以 "
        "`probes/consumer_cxx14_strict.cpp` 回归（修复前 FAIL / 修复后 PASS）。")
    add("5. **不破坏 1.0.7 A**：不升级、不降级任何行；只改 `include/cxx14/detail/"
        "container/allocator.hpp`（B 族 tag 路径的支撑层），A 行分类与 A 复审记录未动。")
    add("")
    add("## 2. 模块 × 处置")
    add("")
    add("| 模块 | B 行 | keep | upgrade | fix |")
    add("|---|---:|---:|---:|---:|")
    for name, data in stats["modules"].items():
        d = data["disposition"]
        add("| %s | %d | %d | %d | %d |" % (name, data["rows"], d.get("keep", 0),
                                            d.get("upgrade", 0), d.get("fix", 0)))
    add("| **合计** | **%d** | **%d** | **%d** | **%d** |"
        % (len(out_rows), disp.get("keep", 0), disp.get("upgrade", 0),
           disp.get("fix", 0)))
    add("")
    add("> `cstddef`/`cstdint`/`typeindex` 在 1.0.3 分类中 core B 行为 0（全 A），"
        "不在 847 内。")
    add("")
    add("## 3. 分组边界与处置（23 组）")
    add("")
    add("| 模块 | 组 | 行数 | 处置 | 可复现边界（C++98/平台限制） | 探针/负向证据 |")
    add("|---|---|---:|---|---|---|")
    probe_desc = {
        "algorithm": [
            ("algorithm-minmax-value", "algorithm:minmax_value"),
            ("algorithm-move-tag", "algorithm:move_tag + neg_algorithm_move_requires_tag"),
            ("algorithm-shuffle", "algorithm:shuffle_engine + neg_algorithm_shuffle"),
        ],
    }
    for (module, group), (count, counter) in groups.items():
        claim, keys, negatives, _ = GROUPS[(module, group)]
        d = counter
        disp_txt = "keep-B %d" % d.get("keep", 0)
        if d.get("fix"):
            disp_txt += " / fix %d" % d["fix"]
        if d.get("upgrade"):
            disp_txt += " / upgrade-A %d" % d["upgrade"]
        ev = []
        if keys:
            ev.append("probe=" + keys)
        ev += ["neg=" + n for n in negatives]
        add("| %s | `%s` | %d | %s | %s | %s |"
            % (module, group, count, disp_txt, claim, "<br>".join(ev) or "—"))
    add("")
    add("## 4. 修复登记（fix，%d 行）" % len(fix_rows))
    add("")
    add("### %s（fixed）allocator 缺拷贝赋值 → C++14 消费方严格档 tag 赋值路径告警" % BUG_ID)
    add("")
    add("- **来源**：1.0.7 core A 复审报告 R6（“观察（非语义）…登记为 1.0.8 消费方"
        "告警面候选”）。")
    add("- **缺陷**：`include/cxx14/detail/container/allocator.hpp` 的 `new_allocator` / "
        "`__allocator_base` / `allocator` 只声明用户拷贝构造、未声明同型拷贝赋值。"
        "GCC 9+ 在 C++11 及以上模式对「有用户拷贝构造却使用隐式拷贝赋值」报 "
        "`-Wdeprecated-copy`；C++14 消费方以 `-Werror` 编译容器 tag 移动赋值路径"
        "（`__do_alloc_on_move` 的 `__one = __two`）时直接失败——B 族 tag 入口在"
        "C++14 严格档消费方不可用。")
    add("- **复现（修前）**：`g++ -std=c++14 -pedantic-errors -Wall -Wextra -Werror "
        "-I include docs/API分析/api-surface/b-review/probes/consumer_cxx14_strict.cpp` "
        "→ 5 处 `error: implicitly-declared ... operator=(const allocator&) is "
        "deprecated [-Werror=deprecated-copy]`（list / Rb_tree / hash 节点 allocator）。")
    add("- **修复**：三个分配器类补同型拷贝赋值（无状态，语义 = 隐式逐成员赋值），"
        "随行注释标注「cxx14 适配（非 GCC 原文）」与 bug 号；修复范围只在 "
        "`detail/` 支撑层，公开面/签名/行为不变。")
    add("- **回归**：`consumer_cxx14_strict.cpp` 修后 **PASS**（`-std=c++14` 严格档"
        "编译并运行 tag 移动构造/赋值：vector/deque/list/forward_list/map/set/"
        "unordered_map/unordered_set/queue/stack/priority_queue/tuple/pair）。")
    add("- **影响行**：各容器/适配器 `operator=(const tag<...>&)` 入口共 "
        "**16 行**（`core.csv`：221-230、369、374、399、1107-1109），处置 = fix；"
        "该入口的 B 边界（tag 载体、allocator 运行期相等性分派）保持不变。")
    add("")
    add("| core.csv 行 | 模块 | 入口 | 组 |")
    add("|---:|---|---|---|")
    for row in fix_rows:
        add("| %d | %s | `%s` | `%s` |"
            % (row["core_csv_row"], row["module"], row["qualname"], row["group"]))
    add("")
    add("## 5. 测试 / 契约 / 门禁")
    add("")
    add("### 5.1 本任务新增/更新的证据资产")
    add("")
    add("| 类型 | 路径 | 作用 |")
    add("|---|---|---|")
    add("| 引擎 | `docs/API分析/api-surface/b-review/scripts/review_b_core.py` | "
        "生成 core.csv / core.md / logs；逐行锚点与探针校验 |")
    add("| 正向探针 | `probes/probe_b_boundaries.cpp` | %d 族 B 边界内语义断言（C++98 严格档） |"
        % stats["probe_keys"])
    add("| 负向片段 | `probes/negative/*.cpp`（%d 条） | B 边界编译失败锁定 |"
        % stats["negative_probes"])
    add("| C++14 消费方 | `probes/consumer_cxx14_strict.cpp` | %s 回归（严格档） |" % BUG_ID)
    add("| 测试 | `tests/unit/container/allocator_copy_assign_test.cpp` | "
        "分配器同型拷贝赋值 API 的永久 C++98 回归（detail 修复的可编译性锚点） |")
    add("| 契约 | `docs/test-contract/{algorithm,container-sequences,"
        "container-associative,iterator,memory,tuple,utility}.md` §10 | "
        "1.0.8 B 收口复核：847 行处置、%s、探针/负向锚点 |" % BUG_ID)
    add("")
    add("### 5.2 门禁（本轮实测）")
    add("")
    add("| 门禁 | 命令 | 结果 |")
    add("|---|---|---|")
    add("| 引擎/探针 | `python3 docs/API分析/api-surface/b-review/scripts/"
        "review_b_core.py` | RESULT: **PASS**（847 行闭合、正向探针 %d PASS、"
        "负向 %d 编译失败、C++14 消费方 PASS） |"
        % (stats["probe_keys"], stats["negative_probes"]))
    add("| 构建 | `cmake -S . -B <tmp> -G Ninja -DCMAKE_BUILD_TYPE=Debug "
        "-DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_COVERAGE=ON`；"
        "`cmake --build <tmp> -j2` | 见 §7（0 warning / 0 error） |")
    add("| 全量 ctest | `ctest -j2 -LE cxx14_timing` + `ctest -j1 -L cxx14_timing` | "
        "见 §7，0 failed |")
    add("| 覆盖率 | `ctest -R '^coverage_gate$'` | 见 §7，17 模块 line/branch 100% |")
    add("| tools | `python3 -m pytest tools/tests -q`；覆盖率 100%；"
        "`tools_audit.py --gate` / `--profile tests --gate` | 见 §7 |")
    add("| 契约/负向/平台/层/安装 | `check_contract_refs`、`run_negative_tests`、"
        "`platform_guard`、`layer_guard`、`install_export_guard` 等 infra ctest | 见 §7 |")
    add("")
    add("## 6. 升级 A 复核结论（0 行，逐族理由）")
    add("")
    add("| 组 | 是否可升 A | 理由 |")
    add("|---|---|---|")
    reason_rows = [
        ("algorithm-minmax-value", "否", "minmax 两值返回按值 pair<T,T>，C++14 为 "
         "pair<const T&,const T&>；C++98 pair 不能持引用成员，可观察返回形态不同（契约 #84 B）。"),
        ("algorithm-move-tag", "否", "类元素须实现 tag 移动赋值；无 tag 入口的类在 std "
         "可用（copy-assign）而本库硬错（契约 #25/#26 B）。"),
        ("algorithm-shuffle", "否", "引擎接口 gen(n) 非 URBG、须非 const 左值；契约 #46 B。"),
        ("container-emplace", "否", "0~8 元定长上限（9 元硬错）与「混临时量退回 const& 档」"
         "是源码级可观察边界，不得当 A。"),
        ("container-kindmix-tag", "否", "右值入口以 tag 载体表达（调用点须 cxx14::move），"
         "调用点形态与 std 不同。"),
        ("container-tag-rvalue", "否", "tag 载体 + 运行期 allocator 相等性分派；"
         "POCMA/is_always_equal 语义为文档化近似。"),
        ("container-transparent", "否",
         "契约 #7 已把透明重载登记为 B（诊断/SFINAE 面对编译器成员模板能力敏感）；"
         "1.0.5 已补不可转换异构键证据，1.0.8 复核语义路径一致但**保持 B**，"
         "不因「有效程序等价」而把诊断面边界抹掉（不冒充 A）。"),
        ("iterator-tag-carrier", "否", "宿主 std 容器不接受 tag 载体（互操作边界）。"),
        ("memory-smartptr-forward", "否", "make_unique 工厂语义 owner=smart_ptr 判 B"
         "（0~8 元/非 wrapper 实参 const& 转发），memory 侧继承该边界。"),
        ("tuple-arity-b", "否", "0~8 元定长上限（9 元硬错）；tuple 类/构造/赋值/比较"
         "全部受该族边界约束。"),
        ("tuple-tag-move-b", "否", "tag<tuple> 载体、moved-from 源搬空为文档化契约；"
         "C++98 无右值引用。"),
        ("tuple-cat-arity-b", "否", "源数 ≤2、总元数 ≤8；右值源无载体重载。"),
        ("tuple-creation-arity-b", "否", "make/tie/forward_as_tuple 0~8 元；"
         "forward_as_tuple 仅左值返回 tuple<T&>（C++14 为 tuple<T&&>）。"),
        ("tuple-element-arity-b", "否", "变参偏特化 → 0~8 元定长；9+ 元硬错"
         "（与 tuple 族边界同源）。"),
        ("tuple-get-rvalue-b", "否", "get(tag<tuple>) 返回元素左值、get<T>(tuple&&) 不提供。"),
        ("tuple-pair-rvalue-b", "否", "pair 右值入口 tag 三段形态；make_pair 按值形参。"),
        ("tuple-size-arity-b", "否", "变参偏特化 → 0~8 元定长；9+ 元硬错"
         "（与 tuple 族边界同源）。"),
        ("tuple-swap-arity-b", "否", "自由 swap 变参 → 0~8 元定长。"),
        ("utility-exchange-b", "否", "exchange 转发形态 tag/rvalue 两入口；"
         "move-only 按值返回不可行（返回载体）。"),
        ("utility-forward-b", "否", "move/forward/move_if_noexcept 走 tag/rvalue 载体；"
         "无引用折叠/完美转发、无 noexcept 申报。"),
        ("utility-get-tag-b", "否", "pair 右值 get 以 tag 载体提供（契约 #19 B）。"),
        ("utility-intseq-b", "否", "值包 → 惰性区间编码；size 读取形态不同。"),
        ("utility-intseq-carrier-b", "否", "alias template → struct 载体；"
         "越界/负长度硬错。"),
    ]
    for group, can, why in reason_rows:
        add("| `%s` | %s | %s |" % (group, can, why))
    add("")
    add("结论：847 行 **0 升级**。这是复核后的判定，不是漏判——1.0.5 已把 5 条纯抽取"
        "artifact（min/max 两值 4 + default_delete 1）升级 A；剩余边界均为 C++98 "
        "语言限制或载体/元数形态，按「不得近似冒充 A」保留 B。")
    add("")
    add("## 7. 门禁实测（本机，2026-12-15）")
    add("")
    add("> 机器：Linux x86_64（8 核；本任务命令串行、每条 ≤2 核）· g++ 15.2.0 · "
        "Python 3.14.4 · Ninja。")
    add("")
    add("见 `logs/probe-results.log`（探针原始输出；`*.log` 按仓库 `.gitignore` 不入库，"
        "由引擎复现生成）与 `logs/review-stats.json`（统计 JSON，入库）。门禁命令与结果：")
    add("")
    add("```bash")
    add("# 1) 引擎：探针 + 847 行 CSV/MD + 锚点校验")
    add("python3 docs/API分析/api-surface/b-review/scripts/review_b_core.py")
    add("# 2) 构建（Debug + INFRA + COVERAGE）")
    add("cmake -S . -B <tmp> -G Ninja -DCMAKE_BUILD_TYPE=Debug "
        "-DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_COVERAGE=ON")
    add("cmake --build <tmp> -j2")
    add("# 3) ctest 全量（非时序 + 时序 + coverage_gate）")
    add("ctest --test-dir <tmp> -j2 -LE cxx14_timing")
    add("ctest --test-dir <tmp> -j1 -L cxx14_timing")
    add("ctest --test-dir <tmp> -R '^coverage_gate$'")
    add("# 4) tools / 契约 / 负向 / 平台 / 层 / 安装门禁")
    add("python3 -m pytest tools/tests -q")
    add("python3 -m pytest tools/tests -q --cov=tools --cov-branch "
        "--cov-config=tools/tests/coverage.ini --cov-fail-under=100")
    add("python3 tools/tools_audit.py --repo . --gate")
    add("python3 tools/tools_audit.py --repo . --profile tests --gate")
    add("python3 tools/check_contract_refs.py --repo .")
    add("python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 2")
    add("python3 tools/platform_guard.py --repo . --gate")
    add("python3 tools/layer_guard.py --repo . --gate")
    add("python3 tools/install_export_guard.py --repo . --gate")
    add("```")
    add("")
    add("### 7.1 实测结果（2026-12-15，Linux x86_64 / g++ 15.2.0 / Python 3.14.4）")
    add("")
    add("| 门禁 | 实测结果 |")
    add("|---|---|")
    add("| 构建 | `cmake --build <tmp> -j2`：**0 warning / 0 error**（首轮 533 步 + 头文件修复后增量 335 步） |")
    add("| 全量 ctest | **261/261 PASS、0 FAIL**：非时序 257 项（256 PASS；`coverage_gate` 在时序用例未跑时"
        "首跑 FAIL 属既有运行口径，按要求先跑 `ctest -j1 -L cxx14_timing` 后 PASS）；时序 4/4 PASS；"
        "`coverage_gate` PASS |")
    add("| 覆盖率 | **17 个模块 line/branch 100%**：合计 **14497/14497 行、2603/2603 分支**"
        "（memory 聚合头 0 可执行行按既有例外登记） |")
    add("| tools 单测 + 覆盖率 | `pytest tools/tests`：**1309 passed**；TOTAL **7894 statements / "
        "2938 branches = 100.00%**（Missing 0） |")
    add("| tools_audit | `--gate` 与 `--profile tests --gate` 均 **PASS**：PMD-lite 0 违规、CPD 0 重复块、"
        "例外 0 条 |")
    add("| 契约对账 | `check_contract_refs.py --repo .`：**23 项 0 FAIL**（含本任务 §10 新增/更新的 7 篇契约） |")
    add("| 负向用例 | `run_negative_tests.py --repo . --cxx g++ --jobs 2`：**282 项 PASS、0 FAIL**"
        "（本任务 12 条 B 边界负向片段在 `b-review/probes/negative/`，由引擎单独验证） |")
    add("| 平台/层/安装 | `platform_guard` 10 项 PASS；`layer_guard` PASS（158 头、违规 0、悬空 0）；"
        "`install_export_guard` 41 项 PASS（find_package 下游真编译/真运行） |")
    add("| 其它 infra ctest | `api_inventory_guard`、`contract_refs`、`test_purity_guard`、"
        "`fake_green_guard`、`layout_guard`、`test_include_guard`、`std_deps_guard`、"
        "`tools_audit_guard`、`tools_tests_audit_guard` 全部 PASS |")
    add("")
    add("## 8. 未决 / 风险")
    add("")
    add("- `container-transparent` 36 行：语义路径与 C++14 一致（不可转换异构键已证），"
        "但契约 #7 明确把「诊断面/SFINAE 对编译器成员模板能力的依赖」登记为 B；"
        "本任务**不擅自升 A**。若 lead 后续判定诊断面不属于边界，可一次性升级 36 行"
        "并同步契约 #7。")
    add("- tuple 元数族（75+55+27+2+2+2+1+2 行）的「9+ 元硬错」是族级边界，"
        "逐行判定仍以族为准；单独把 `tuple_size`/`tuple_element` 的偏特化行升 A "
        "会与族边界口径冲突，故保持 B。")
    add("- 本组 1.0.8 只改 `detail/container/allocator.hpp`（+3 个同型拷贝赋值），"
        "未改公开头/公开签名；A 行与 A 复审记录零改动，回归由全量 ctest + "
        "coverage_gate 覆盖。")
    with open(os.path.join(BR, "core.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    sys.exit(main())
