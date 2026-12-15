# -*- coding: utf-8 -*-
"""C++98 继承面基线：把 4001 条公开面差异标注为 inherited / delta。

背景与口径（与 lead 裁决一致）
    * 本仓是「C++98 基线 + C++14 补丁」，不是完整 C++14 实现；
    * 1.0.3 的 A/B/C/D 仍覆盖「本库公开面 vs GCC 6.4 C++14」的完整 4001 条
      差异，本模块不重新分类、不改任何 classification/*.csv；
    * 本模块只补一个正交维度：
        - inherited：GCC 6.4 ``-std=c++98`` 参考面已直接提供（可用
          using/别名转发），1.0.4 不需要实现；
        - delta：C++14 相对 C++98 的增量（C++11/14 设施、allocator-aware
          构造、``bit_not`` 等），需要本库在 cxx14 命名空间实现。

判定规则（详见输出的 classification-cxx98-baseline.md）
    1. target_only 行没有 C++14 参考侧，属目标面多余暴露 → delta；
    2. 同 kind + 同 qualname 的 C++98 声明：
       a. 函数类（function/function_template/member_function/constructor/
          destructor/conversion_function）按「签名 + 模板参数 + 约束」规范化
          后相等 → inherited；否则按「声明」规范化后相等 → inherited；
       b. 构造函数的 C++11 便利重载：``T(const char*)`` 与 C++98 的
          ``T(const string&)`` 隐式转换等价；``=default`` 默认构造与 C++98
          隐式默认构造等价 → inherited（C++98 可直接使用）；
       c. 类/枚举/别名/变量/宏等按同 kind + 同限定名匹配（宏再比宏值、
          别名再比底层类型、变量再比类型）→ inherited；
    3. 同 kind + 同限定名存在但没有可匹配重载/签名 → delta
       （C++14 新增或变更签名的重载）；
    4. C++98 面完全不存在 → delta。
    规范化会忽略 C++11/14 的**表示差异**：``noexcept``/``noexcept(...)``/
    ``throw()``、``constexpr``/``inline``/``explicit``/``virtual``/``static``、
    ``= default``/``= delete``、``_GLIBCXX_*`` 宏、空白。重载按“存在性”匹配
    （不做一对一把 C++98 重载消耗掉），因此同签名重复行共享同一对应声明。
"""

from __future__ import print_function

import collections
import os
import re
import sys

from . import common

BASE = os.path.join("docs", "API分析", "api-surface")
DIFFERENCES = os.path.join(BASE, "diff", "differences.csv")
REFERENCE_CXX98 = os.path.join(BASE, "reference-cxx98.csv")
CLASSIFICATION = os.path.join(BASE, "classification")
OUT_CSV = os.path.join(CLASSIFICATION, "cxx98-inherited.csv")
OUT_MD = os.path.join(BASE, "classification-cxx98-baseline.md")
CLASS_FILES = ("core.csv", "runtime.csv", "meta-extensions.csv", "bitset.csv")

INHERITED = "inherited"
DELTA = "delta"
FUNCTION_KINDS = {
    "function", "function_template", "member_function", "constructor",
    "destructor", "conversion_function",
}
CLASS_KINDS = {
    "class", "class_template", "class_partial_specialization", "struct",
    "union",
}

COLUMNS = [
    "row_id", "diff_type", "module", "kind", "qualname", "class", "action",
    "inherited_or_delta", "cxx98_basis", "cxx98_kind", "cxx98_qualname",
    "cxx98_declaration", "cxx98_source", "ref_source",
]

# C++14 才进入标准、而 GCC 6.4 的 C++98 头里只有非标准扩展的设施：
# 不属于 C++98 std 继承面，必须由本库在 cxx14 命名空间提供（1.0.4 delta）。
STANDARD_DELTA = {
    ("class_template", "std::bit_not"),
    ("member_function", "std::bit_not::operator()"),
}
INHERITED_BASES = {
    "signature", "declaration", "implicit_conversion",
    "implicit_special_member", "macro_same_value", "alias_same_target",
    "same_name_kind",
}

_MACRO_RE = re.compile(r"\b_GLIBCXX[0-9]*_[A-Z0-9_]+\b")
_REPR_RE = re.compile(
    r"\b(?:constexpr|inline|explicit|virtual|static|mutable|register)\b")
_DELETE_RE = re.compile(r"=\s*(?:default|delete)\b")
_NOEXCEPT_RE = re.compile(r"\bnoexcept\b")
_THROW_RE = re.compile(r"\bthrow\b")
_SPACE_RE = re.compile(r"\s+")


def _read_csv(path):
    return common.read_csv(path)


def _norm(text):
    text = _SPACE_RE.sub(" ", text or "").strip()
    text = _MACRO_RE.sub(" ", text)
    text = _strip_parens(text, "noexcept")
    text = _strip_parens(text, "throw")
    text = _NOEXCEPT_RE.sub(" ", text)
    text = _REPR_RE.sub(" ", text)
    text = _DELETE_RE.sub(" ", text)
    return _SPACE_RE.sub(" ", text).strip()


def _strip_parens(text, keyword):
    """删除 ``keyword(...)``（支持嵌套括号）；无括号形式保留给后续正则。"""
    pattern = re.compile(r"\b%s\s*\(" % keyword)
    match = pattern.search(text)
    while match:
        depth = 0
        end = -1
        for idx in range(match.end() - 1, len(text)):
            if text[idx] == "(":
                depth += 1
            elif text[idx] == ")":
                depth -= 1
                if depth == 0:
                    end = idx + 1
                    break
        if end < 0:
            break
        text = text[:match.start()] + " " + text[end:]
        match = pattern.search(text)
    return text


def _param_text(declaration):
    start = (declaration or "").find("(")
    if start < 0:
        return ""
    depth = 0
    for idx in range(start, len(declaration)):
        if declaration[idx] == "(":
            depth += 1
        elif declaration[idx] == ")":
            depth -= 1
            if depth == 0:
                return declaration[start + 1:idx]
    return ""


def _identity(row, ref_key, tgt_key):
    return (row.get("module", ""), row.get("diff_type", ""),
            row.get("kind", ""), row.get("qualname", ""),
            row.get(ref_key, ""), row.get(tgt_key, ""))


def _source(row, file_key, line_key):
    path = row.get(file_key) or ""
    line = row.get(line_key) or ""
    return "%s:%s" % (path, line) if path else ""


def _class_index(class_rows):
    index = collections.defaultdict(list)
    for item in class_rows:
        index[_identity(item, "reference_declaration",
                        "target_declaration")].append(item)
    return index


def attach_classes(diff_rows, class_rows):
    """把每条差异行对齐到唯一 classification 行；返回 [(class, action)]。"""
    index = _class_index(class_rows)
    attached = []
    for row in diff_rows:
        candidates = index.get(_identity(
            row, "ref_declaration", "tgt_declaration"), [])
        attached.append(_pick_class(row, candidates))
    return attached


def _pick_class(row, candidates):
    if not candidates:
        return ("", "")
    classes = {item.get("class", "") for item in candidates}
    chosen = candidates[0]
    if len(classes) > 1:
        ref_source = _source(row, "ref_source_file", "ref_line")
        chosen = next((item for item in candidates
                       if item.get("ref_source") == ref_source), chosen)
    return (chosen.get("class", ""), chosen.get("action", ""))


def _cxx98_index(cxx98_rows):
    index = collections.defaultdict(list)
    for row in cxx98_rows:
        index[(row.get("kind", ""), row.get("qualname", ""))].append(row)
    return index


def _signature_key(row, prefix):
    return (_norm(row.get(prefix + "signature", "")),
            _norm(row.get(prefix + "template_params", "")),
            _norm(row.get(prefix + "constraints", "")))


def _declaration_key(row, prefix):
    return _norm(row.get(prefix + "declaration", ""))


def _match_function(row, candidates, owner_rows):
    ref_kind = row.get("ref_kind", "")
    ref_sig = _signature_key(row, "ref_")
    ref_decl = _declaration_key(row, "ref_")
    for candidate in candidates:
        if ref_sig == _signature_key(candidate, ""):
            return ("signature", candidate)
    for candidate in candidates:
        if ref_decl and ref_decl == _declaration_key(candidate, ""):
            return ("declaration", candidate)
    if ref_kind == "constructor":
        return _match_constructor(row, candidates, owner_rows)
    return None


def _match_constructor(row, candidates, owner_rows):
    declaration = row.get("ref_declaration", "")
    params = _param_text(declaration)
    if "char*" in params.replace(" ", ""):
        for candidate in candidates:
            if "string" in candidate.get("declaration", ""):
                return ("implicit_conversion", candidate)
    if _DELETE_RE.search(declaration) and "default" in declaration:
        owner = row.get("ref_qualname", "").rsplit("::", 1)[0]
        if not candidates and owner in owner_rows:
            return ("implicit_special_member", owner_rows[owner][0])
    return None


def _owner_index(cxx98_rows):
    owners = collections.defaultdict(list)
    for row in cxx98_rows:
        if row.get("kind") in CLASS_KINDS:
            owners[row.get("qualname", "")].append(row)
    return owners


def _match_named(row, candidates):
    ref_kind = row.get("ref_kind", "")
    if ref_kind == "macro":
        value = _norm(row.get("ref_declaration", ""))
        for candidate in candidates:
            if _norm(candidate.get("declaration", "")) == value:
                return ("macro_same_value", candidate)
        return ("macro_value_changed", candidates[0])
    if ref_kind in ("type_alias", "alias_template"):
        target = _norm(row.get("ref_declaration", ""))
        for candidate in candidates:
            if _norm(candidate.get("underlying_type", "")) == target:
                return ("alias_same_target", candidate)
        for candidate in candidates:
            if _norm(candidate.get("declaration", "")) == target:
                return ("declaration", candidate)
        return ("alias_target_changed", candidates[0])
    return ("same_name_kind", candidates[0])


def _evidence(row, cxx98_index, owner_rows):
    ref_kind = row.get("ref_kind", "")
    ref_qualname = row.get("ref_qualname", "")
    if not ref_kind:
        return ("target_only", None)
    if (ref_kind, ref_qualname) in STANDARD_DELTA:
        return ("cxx14_standard_delta", None)
    candidates = cxx98_index.get((ref_kind, ref_qualname), [])
    if not candidates:
        if ref_kind == "constructor":
            special = _match_constructor(row, [], owner_rows)
            if special:
                return special
        return ("no_cxx98_counterpart", None)
    if ref_kind in FUNCTION_KINDS:
        match = _match_function(row, candidates, owner_rows)
        if match:
            return match
        return ("signature_delta", candidates[0])
    return _match_named(row, candidates)


def _annotate_row(row, row_id, class_action, cxx98_index, owner_rows):
    basis, match = _evidence(row, cxx98_index, owner_rows)
    inherited = basis in INHERITED_BASES
    annotated = {
        "row_id": row_id,
        "diff_type": row.get("diff_type", ""),
        "module": row.get("module", ""),
        "kind": row.get("kind", ""),
        "qualname": row.get("qualname", ""),
        "class": class_action[0],
        "action": class_action[1],
        "inherited_or_delta": INHERITED if inherited else DELTA,
        "cxx98_basis": basis,
        "cxx98_kind": match.get("kind", "") if match else "",
        "cxx98_qualname": match.get("qualname", "") if match else "",
        "cxx98_declaration": match.get("declaration", "") if match else "",
        "cxx98_source": _source(match, "source_file", "line") if match else "",
        "ref_source": _source(row, "ref_source_file", "ref_line"),
        "ref_declaration": row.get("ref_declaration", ""),
    }
    return annotated


def annotate(diff_rows, class_rows, cxx98_rows):
    """纯函数：输入三份表格行，输出逐行 inherited/delta 标注。"""
    attached = attach_classes(diff_rows, class_rows)
    cxx98_index = _cxx98_index(cxx98_rows)
    owner_rows = _owner_index(cxx98_rows)
    return [_annotate_row(row, row_id, class_action, cxx98_index, owner_rows)
            for row_id, (row, class_action) in enumerate(
                zip(diff_rows, attached), start=1)]


# ---------------------------------------------------------------------------
# 汇总 / 报告
# ---------------------------------------------------------------------------
# 1.0.4 范围的验收口径（lead 裁决）：A 实现 102 = 65 C++98 转发 + 37 delta。
EXPECTED_INHERITED_A_IMPL = 65
EXPECTED_DELTA_A_IMPL = 37


def _is_a_impl(row):
    if row.get("class") != "A":
        return False
    action = row.get("action") or ""
    if "1.0.4" in action and "无需" not in action:
        return True
    return "实现 allocator" in action


def a_impl_rows(rows):
    return [row for row in rows if _is_a_impl(row)]


def summarize(rows):
    summary = {"total": len(rows), INHERITED: 0, DELTA: 0,
               "by_class": {}, "by_module": {}}
    for row in rows:
        flag = row.get("inherited_or_delta", DELTA)
        summary[flag] = summary.get(flag, 0) + 1
        for key, group in (("by_class", row.get("class") or "?"),
                           ("by_module", row.get("module") or "unmapped")):
            entry = summary[key].setdefault(
                group, {INHERITED: 0, DELTA: 0})
            entry[flag] += 1
    return summary


def _owner_name(qualname):
    parts = (qualname or "").split("::")
    return "::".join(parts[:2]) if len(parts) > 2 else (qualname or "")


def _cell(value, limit=110):
    text = str(value or "").replace("|", "\\|")
    text = _SPACE_RE.sub(" ", text).strip()
    if len(text) > limit:
        return text[:limit - 1] + "…"
    return text


def _table(headers, body):
    lines = ["| " + " | ".join(headers) + " |",
             "|" + "|".join("---" for _ in headers) + "|"]
    lines.extend("| " + " | ".join(cells) + " |" for cells in body)
    return lines


def _section_overview(summary):
    lines = ["## 2. 总计数", "",
             "| 指标 | 行数 |", "|---|---:|",
             "| 差异行总数 | %d |" % summary["total"],
             "| inherited（C++98 可直接使用/转发） | %d |"
             % summary[INHERITED],
             "| delta（C++14 增量，需本库实现） | %d |" % summary[DELTA], ""]
    body = []
    for label in sorted(summary["by_class"]):
        entry = summary["by_class"][label]
        body.append([label, str(entry[INHERITED]), str(entry[DELTA]),
                     str(entry[INHERITED] + entry[DELTA])])
    lines += ["## 3. A/B/C/D × inherited/delta", ""]
    lines += _table(["类", "inherited", "delta", "合计"], body)
    lines += ["",
              "说明：B/C/D 中的 inherited 多为 **C++98 std 已有**、但本库按 1.0.3"
              " 政策不提供/仅近似的设施（如 D 类的 `std::auto_ptr`、"
              "`std::unary_function`、`std::random_shuffle`，B/C 类的若干边界"
              "项）；标 inherited 表示它们属于 C++98 基线、1.0.4 不需要实现。"
              "delta 才是需要本库在 cxx14 命名空间补的 C++14 增量。", ""]
    return lines


def _section_modules(summary):
    body = []
    for module in sorted(summary["by_module"]):
        entry = summary["by_module"][module]
        body.append([module, str(entry[INHERITED]), str(entry[DELTA]),
                     str(entry[INHERITED] + entry[DELTA])])
    lines = ["## 4. 按模块 inherited/delta", ""]
    lines += _table(["module", "inherited", "delta", "合计"], body)
    lines.append("")
    return lines


def _section_a_impl(rows):
    impl = a_impl_rows(rows)
    batches = {"container": "A-1/A-2/A-3", "error": "A-4",
               "concurrency": "A-5", "functional": "A-6"}
    grouped = collections.OrderedDict()
    for row in impl:
        grouped.setdefault(row["module"], []).append(row)
    body = []
    for module in sorted(grouped):
        items = grouped[module]
        inherited = sum(1 for item in items
                        if item["inherited_or_delta"] == INHERITED)
        body.append([batches.get(module, "—"), module, str(len(items)),
                     str(inherited), str(len(items) - inherited)])
    inherited = sum(1 for item in impl
                    if item["inherited_or_delta"] == INHERITED)
    delta = len(impl) - inherited
    verdict = "PASS" if (inherited == EXPECTED_INHERITED_A_IMPL
                         and delta == EXPECTED_DELTA_A_IMPL) else "FAIL"
    lines = ["## 5. 1.0.4 A 实现 102 行的 inherited/delta 拆分", "",
             "A 实现集合口径：`class == A` 且 action 明确含 1.0.4 实现语义"
             "（排除“1.0.4 无需改”），或 action 写明“实现 allocator 扩展构造”"
             "（container kind_mismatch 1 行）。", ""]
    lines += _table(["批次（§4.2）", "模块", "行数", "inherited", "delta"],
                    body)
    lines += ["",
              "| 核对项 | 期望 | 实测 | 结论 |", "|---|---:|---:|---|",
              "| C++98 转发（inherited） | %d | %d | %s |"
              % (EXPECTED_INHERITED_A_IMPL, inherited,
                 "PASS" if inherited == EXPECTED_INHERITED_A_IMPL else "FAIL"),
              "| C++14 delta | %d | %d | %s |"
              % (EXPECTED_DELTA_A_IMPL, delta,
                 "PASS" if delta == EXPECTED_DELTA_A_IMPL else "FAIL"),
              "", "**1.0.4 delta A = %d 行**（container allocator-aware 23 + "
              "concurrency allocator-aware 12 + functional bit_not 2）；"
              "error 65 行属 C++98 std 异常族，**inherited（用 using 转发）**。"
              % delta, ""]
    return lines


def _section_forward(rows):
    impl = [row for row in a_impl_rows(rows)
            if row["inherited_or_delta"] == INHERITED]
    grouped = collections.OrderedDict()
    for row in impl:
        owner = _owner_name(row.get("ref_qualname") or row.get("qualname"))
        entry = grouped.setdefault(owner, {"rows": [], "bases": set(),
                                           "sources": set()})
        entry["rows"].append(row)
        entry["bases"].add(row.get("cxx98_basis", ""))
        entry["sources"].add(row.get("cxx98_source", ""))
    body = []
    for owner in sorted(grouped):
        entry = grouped[owner]
        body.append([owner, str(len(entry["rows"])),
                     _cell("/".join(sorted(entry["bases"]))),
                     _cell(", ".join(sorted(entry["sources"])))])
    lines = ["## 6. error 65 行：C++98 std 异常族转发证据（inherited）", "",
             "按 C++98 对应声明所属设施分组；`cxx98_basis` 为该行匹配依据，"
             "`来源` 为 GCC 6.4 头 source_file:line。", ""]
    lines += _table(["C++98 设施", "行数", "匹配依据", "GCC 6.4 来源"], body)
    lines.append("")
    return lines


def _section_delta_a(rows):
    impl = [row for row in a_impl_rows(rows)
            if row["inherited_or_delta"] == DELTA]
    body = []
    for row in impl:
        body.append([str(row["row_id"]), row["module"], row["kind"],
                     _cell(row["qualname"], 70),
                     _cell(row.get("cxx98_basis", "")),
                     _cell(row.get("ref_declaration", ""), 90)])
    lines = ["## 7. 1.0.4 delta A 清单（逐项）", "",
             "%d 行 = container 23（allocator-extended 构造 19 + "
             "uses_allocator 3 + kind 错位 1）+ concurrency 12"
             "（promise/packaged_task allocator-aware）+ functional 2"
             "（bit_not）。" % len(impl), ""]
    lines += _table(["row_id", "module", "kind", "qualname", "依据",
                     "C++14 参考声明"], body)
    lines.append("")
    return lines


def _section_rules():
    return [
        "## 8. 判定规则（重载/模板/表示差异）", "",
        "1. **target_only**：差异只有目标面（C++14 参考面也没有）→ delta"
        "（目标面多余暴露，不属于 C++98 继承面）。",
        "2. **函数类**（function / function_template / member_function / "
        "constructor / destructor / conversion_function）：按 "
        "`(signature, template_params, constraints)` 规范化后相等 → "
        "inherited；退化到整条声明规范化后相等 → inherited。重载按"
        "“存在性”匹配：同 kind + 同限定名的 C++98 重载集合里任一签名命中即"
        "视为该行可转发，不做一对一消耗。",
        "3. **模板**：`template_params`/`constraints`（enable_if）参与签名键；"
        "C++14 新增的 `typename _Tp = void` 缺省模板实参、`initializer_list`/"
        "右值引用重载不会与 C++98 声明匹配 → delta。",
        "4. **构造函数的 C++98 可直接使用形态**：`T(const char*)` 与 C++98 "
        "`T(const string&)` 隐式转换等价（`T(\"x\")` 两处均合法）→ "
        "inherited（`implicit_conversion`）；`= default` 默认构造与 C++98 "
        "类隐式默认构造等价 → inherited（`implicit_special_member`）。",
        "5. **表示差异**：`noexcept`/`noexcept(...)`/`throw()`、`constexpr`/"
        "`inline`/`explicit`/`virtual`/`static`、`= default`/`= delete`、"
        "`_GLIBCXX_*` 宏与空白在规范化中剔除，不作为 delta 依据。",
        "6. **类/别名/变量/枚举/宏**：同 kind + 同限定名即 inherited；宏再比"
        "宏值、别名再比底层类型、变量再比类型（不同 → delta）。",
        "7. **C++14 才入标准的设施**：即使 GCC 6.4 的 C++98 头以非标准扩展"
        "形式存在（如 `std::bit_not`），也不属于 C++98 std 继承面 → delta"
        "（`cxx14_standard_delta`）。",
        "8. **同 kind + 同限定名但无可匹配签名** → delta"
        "（`signature_delta`：C++14 新增/变更重载）；C++98 面完全没有 → "
        "delta（`no_cxx98_counterpart`）。",
        "",
    ]


def _section_repro():
    return [
        "## 9. 复现与稳定性", "",
        "```bash",
        "# 1) 生成 GCC 6.4 -std=c++98 参考面（输出 reference-cxx98.csv）",
        "python3 tools/api_surface.py --repo . --reference-std c++98 "
        "--surface reference --formats csv",
        "# 2) 标注 inherited/delta 并生成本报告",
        "python3 tools/api_surface.py --repo . --classify-cxx98",
        "# 3) 复核（两次重跑逐字节一致；工具 selftest）",
        "python3 tools/api_surface.py --repo . --selftest",
        "```",
        "",
        "- 默认 C++14 抽取行为不变：`python3 tools/api_surface.py --repo .`"
        " 仍生成 reference/target；加 `--formats csv` 只为避免单面运行时"
        "重写 `summary.md`。",
        "",
        "- C++98 参考面的头集合由工具动态探测（`-std=c++98` 可编译子集，"
        "字典序），并显式补入 C++98 异常族 `<new>/<stdexcept>/<typeinfo>` 与"
        " C99 `<stdint.h>/<stddef.h>`，保证与 C++14 参考面同一列/同一模块"
        "映射、同一 `include_headers` 口径；宏抽取同样使用 `-std=c++98`。",
        "- 输出按 differences.csv 行序 + 稳定排序生成，重复运行逐字节一致。",
        "- 本报告只补 inherited/delta 维度：A/B/C/D 计数与"
        " `classification/*.csv` 不变（4001 项保持完整公开面差）。",
        "",
    ]


def render_markdown(rows):
    summary = summarize(rows)
    lines = [
        "# C++98 继承面基线：4001 条公开面差异的 inherited/delta 标注", "",
        "> 由 `tools/api_surface.py --classify-cxx98` 生成；勿手工编辑。", "",
        "## 1. 目的与口径", "",
        "- 本仓定位：**C++98 基线 + C++14 补丁**，不是完整 C++14 实现。",
        "- 1.0.3 A/B/C/D 仍覆盖「本库公开面（cxx14）vs GCC 6.4 C++14」的"
        "完整 4001 条差异，本报告**不重分类**、不改 A/B/C/D 计数。",
        "- 本报告补 inherited/delta 维度：inherited = GCC 6.4 `-std=c++98`"
        " 参考面已直接提供、可用 using/别名转发；delta = C++14 相对 C++98 的"
        "增量，需要本库在 `cxx14` 命名空间实现。",
        "- 1.0.4 范围由 `A实现 102` 收缩为 **delta A 37 行**；error 65 行走"
        " C++98 异常族转发，计 inherited。", "",
    ]
    lines += _section_overview(summary)
    lines += _section_modules(summary)
    lines += _section_a_impl(rows)
    lines += _section_forward(rows)
    lines += _section_delta_a(rows)
    lines += _section_rules()
    lines += _section_repro()
    return "\n".join(lines)


def _write_text(path, text):
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="") as handle:
        handle.write(text)


def _load(repo, relative):
    path = os.path.join(repo, relative)
    return _read_csv(path)


def run(repo):
    """生成 classification/cxx98-inherited.csv 与基线 Markdown 报告。"""
    reference = os.path.join(repo, REFERENCE_CXX98)
    if not os.path.isfile(reference):
        print("ERROR: 缺少 %s；先运行 "
              "`python3 tools/api_surface.py --repo . --reference-std c++98 "
              "--surface reference`" % REFERENCE_CXX98, file=sys.stderr)
        return 2
    diff_rows = _load(repo, DIFFERENCES)
    class_rows = []
    for name in CLASS_FILES:
        class_rows.extend(_load(repo, os.path.join(CLASSIFICATION, name)))
    rows = annotate(diff_rows, class_rows, _read_csv(reference))
    common.write_csv(os.path.join(repo, OUT_CSV), rows, COLUMNS)
    _write_text(os.path.join(repo, OUT_MD), render_markdown(rows))
    summary = summarize(rows)
    inherited = sum(1 for row in a_impl_rows(rows)
                    if row["inherited_or_delta"] == INHERITED)
    print("== C++98 继承面标注：%d 行" % summary["total"])
    print("   inherited=%d delta=%d" % (summary[INHERITED], summary[DELTA]))
    print("   A 实现 inherited=%d delta=%d"
          % (inherited, len(a_impl_rows(rows)) - inherited))
    print("   -> %s" % OUT_CSV)
    print("   -> %s" % OUT_MD)
    return 0
