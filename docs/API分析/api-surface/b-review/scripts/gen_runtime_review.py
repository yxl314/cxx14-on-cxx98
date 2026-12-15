#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""1.0.8 B 类收口 · runtime 组逐行处置生成/闭合校验（task-36）。

输入（本仓库既有产物，本任务不改）：
  * docs/API分析/api-surface/classification/runtime.csv  —— 1.0.3 冻结分类（1202 数据行）
  * docs/API分析/api-surface/b-actions/runtime.csv        —— 1.0.5 B 处置（503 行；其中 row 1126 已升级 A）
  * docs/API分析/api-surface/a-review/runtime.csv         —— 1.0.7 A 复审（439 行；14 行 class=B 为 1.0.7 降 B）
输出（本任务产物）：
  * docs/API分析/api-surface/b-review/runtime.csv         —— 逐 B 行 disposition/evidence
  * docs/API分析/api-surface/b-review/logs/closure-108-runtime.json

口径（1.0.8）：
  * 运行时 B 全集 = 1.0.5 keep-B 502（b-actions 503 − 已升级 row 1126）+ 1.0.7 降 B 14 = 516。
  * disposition ∈ {keep-b, fix-b, upgrade-a}；final_class ∈ {B, A}。
  * fix-b：发现并修复了 B 类实现/边界 bug，但该行仍有不可消除的 C++98/平台边界 → 保留 B。
  * upgrade-a：修复到与 GCC 6.4 C++14 reference 语义等价 → 该行升 A（必须有实现/测试/契约证据）。
  * keep-b：复核边界可复现、测试/契约锚点齐备，无代码改动。
  * 不得把近似写成 A；upgrade-a 必须 change_ref/test_ref 非空。

用法：
  python3 docs/API分析/api-surface/b-review/scripts/gen_runtime_review.py --repo .
  python3 docs/API分析/api-surface/b-review/scripts/gen_runtime_review.py --repo . --check
"""
from __future__ import print_function

import argparse
import csv
import json
import os
import sys

FIELDS = [
    "row_id", "module", "diff_type", "kind", "qualname",
    "prior_class", "family", "disposition", "final_class",
    "reason", "boundary", "cxx98_limit", "platform_limit",
    "contract_ref", "test_ref", "evidence", "change_ref",
]

# 1.0.8 升级 A（修复到语义等价）：future 拷贝赋值 3 行 + duration 默认构造 1 行。
UPGRADE_A = {
    311: {
        "change_ref": "include/cxx14/concurrency/future.hpp future& operator=(const future&) → private 未定义声明封印（与 std `= delete` 同为编译期拒绝）",
        "contract_ref": "concurrency.md #15（B 边界收窄：拷贝构造 B / 拷贝赋值 A）、§3 #26",
        "test_ref": "negative/concurrency/neg_future_copy_assign.cpp；unit/concurrency/future_test.cpp:TEST(Future, CopyTransfersStateForCxx98Return)（tag 赋值转移）",
        "boundary": "1.0.8 升级 A：GCC 6.4 reference `future& operator=(const future&) = delete`；本库改 private 未定义声明封印 → 同样编译期拒绝。类型转移改用 tag 赋值（`f = cxx14::move(g)`，对应 std 移动赋值，其 tag 拼写差异由 B 行 row 313/314 承载）。",
        "evidence": "1.0.8 复核+修复：封印前 `future<int> a,b; a=b;` 可编译并转移共享状态（与 std deleted 不符）；封印后 g++ 15.2 `-std=c++98 -pedantic-errors` 编译拒绝（negative 用例 PASS）；`cxx14::swap`（tag 移动泛型）与 `future::swap` 扩展不受影响。",
    },
    312: {
        "change_ref": "include/cxx14/concurrency/future.hpp future& operator=(const future&) → private 未定义声明封印（与 std `= delete` 同为编译期拒绝）",
        "contract_ref": "concurrency.md #15（B 边界收窄）、§3 #26",
        "test_ref": "negative/concurrency/neg_future_copy_assign.cpp；unit/concurrency/future_test.cpp:TEST(Future, CopyTransfersStateForCxx98Return)",
        "boundary": "同 row 311（`future<T&>` 形态共用同一类模板）：reference deleted 拷贝赋值 → 本库 private 封印，编译期拒绝等价。",
        "evidence": "同 row 311：封印后拷贝赋值编译期拒绝；future<int&> 的 tag 赋值/swap 用例全绿。",
    },
    1103: {
        "change_ref": "include/cxx14/concurrency/future.hpp future& operator=(const future&) → private 未定义声明封印（与 std `= delete` 同为编译期拒绝）",
        "contract_ref": "concurrency.md #15（B 边界收窄）、§3 #26",
        "test_ref": "negative/concurrency/neg_future_copy_assign.cpp；unit/concurrency/future_test.cpp:TEST(Future, TagMoveSwapForms)",
        "boundary": "同 row 311（signature_mismatch 形态）：原 target 为公开转移赋值，与 reference deleted 不匹配；1.0.8 改 private 封印后签名约束等价。",
        "evidence": "同 row 311：negative 用例锁定编译期拒绝；tag 移动赋值（row 313/314/1104，B 保留）提供转移语义。",
    },
}

# 1.0.8 修复但保留 B（边界收窄）：promise 三形态纯 tag 移动构造补 throw()（对齐 std noexcept）。
FIX_B = {
    260: {
        "change_ref": "include/cxx14/concurrency/future.hpp promise(const tag<promise>&) throw()（promise<T> 形态；三形态同改）",
        "boundary": "C++98 无右值引用 → `promise(promise&&) noexcept` 以 `promise(const tag<promise>&) throw()` 载体承载：1.0.8 补 `throw()` 对齐 std `noexcept`（C++98 throw() 等价“不抛”）；源级仍需 `cxx14::move`，tag 形参类型与 reference `promise&&` 的差异保留 B。",
        "evidence": "1.0.8 修复：三形态 tag 移动构造补 `throw()`；`unit/concurrency/promise_test.cpp:TEST(Promise, TagMoveAndSwapForms)` + 分配器移动构造用例全绿（移动后源无共享状态、目标持有状态）。",
    },
    261: {
        "change_ref": "include/cxx14/concurrency/future.hpp promise(const tag<promise>&) throw()（promise<_Res> 形态）",
        "boundary": "同 row 260（promise<_Res>）：tag 移动构造补 `throw()` 对齐 reference `noexcept`；tag 拼写/形参类型差异保留 B。",
        "evidence": "1.0.8 修复：promise<_Res>（值形态）tag 移动构造补 `throw()`；`unit/concurrency/promise_test.cpp:TEST(Promise, TagMoveAndSwapForms)` 全绿；移动后源无共享状态，目标 set_value→future::get 正常。",
    },
    262: {
        "change_ref": "include/cxx14/concurrency/future.hpp promise(const tag<promise>&) throw()（promise<T&> 形态）",
        "boundary": "同 row 260（promise<T&>）：tag 移动构造补 `throw()` 对齐 reference `noexcept`；tag 拼写/形参类型差异保留 B。",
        "evidence": "1.0.8 修复：promise<T&>（引用形态）tag 移动构造补 `throw()`；`unit/concurrency/promise_test.cpp:TEST(Promise, ReferenceAndVoidMoveForms)` 全绿；移动后引用形态 future 正常取值。",
    },
}

# 1.0.7 降 B 14 行的 family/边界/证据补全（不在 b-actions/runtime.csv 内）。
DOWNGRADE = {
    249: dict(
        family="concurrency-future-copy-ctor",
        boundary="C++98 return-by-value（`future<int> f = p.get_future();`）要求拷贝构造可访问（private 拷贝构造实测 g++ -std=c++98 编译失败），只能保留公开 auto_ptr 风格转移构造；reference 为 `future(const future&) = delete` → 保留 B（1.0.8 复核：无法在 C++98 消除）。",
        test_ref="unit/concurrency/future_test.cpp:TEST(Future, CopyTransfersStateForCxx98Return)；negative/concurrency/neg_future_copy_assign.cpp（赋值侧 A 已封印）",
        evidence="编译矩阵：`future<int> g(f)` cxx14=OK（源变 invalid）/ std C++14=FAIL（deleted）；private 拷贝构造探针 `X f(){return X(1);}` 在 g++ -std=c++98 -pedantic-errors 下报 “X::X(const X&) is private” → 不可封印。契约 #15 B。",
    ),
    252: dict(
        family="concurrency-future-copy-ctor",
        boundary="同 row 249（`future<T&>` 形态）：C++98 return-by-value 需公开转移拷贝构造；reference deleted → 保留 B。",
        test_ref="unit/concurrency/future_test.cpp:TEST(Future, ReferenceForm)；TEST(Future, CopyTransfersStateForCxx98Return)",
        evidence="同 row 249（`future<int&> f = p.get_future();` cxx14=OK / std=FAIL）。契约 #15 B。",
    ),
    1065: dict(
        family="concurrency-future-copy-ctor",
        boundary="同 row 249（signature_mismatch 形态）：target 拷贝构造（公开转移）与 reference deleted 签名不匹配；C++98 return-by-value 约束不可消除 → 保留 B。",
        test_ref="unit/concurrency/future_test.cpp:TEST(Future, CopyTransfersStateForCxx98Return)",
        evidence="同 row 249：三种 future 形态（值/引用/void）拷贝构造 cxx14=OK / std=FAIL；return-by-value 需要可访问拷贝构造的编译器实测（private 构造在 return 语句处硬错）。契约 #15 B。",
    ),
    294: dict(
        family="concurrency-tag移动",
        boundary="reference `template<typename _Allocator> packaged_task(allocator_arg_t, const _Allocator&, packaged_task&&) noexcept`；C++98 以 `const tag<packaged_task>&` 载体承载 allocator-extended 移动构造（源级需 `cxx14::move`）→ 形参类型/拼写差异保留 B；target 已 `throw()` 对齐 noexcept。",
        test_ref="unit/concurrency/allocator_aware_test.cpp:TEST(PackagedTaskAllocator, MoveConstructorTransfersStateAndIgnoresAllocator)",
        evidence="tag 载体移动构造：转移共享状态/存储任务、allocator 不参与（LWG 2095 注记）、源无共享状态；`throw()` 对齐 reference noexcept。契约 #28。",
    ),
    298: dict(
        family="concurrency-tag移动",
        boundary="reference `template<typename _Allocator> promise(allocator_arg_t, const _Allocator&, promise&&)`（无 noexcept）；C++98 以 tag 载体承载 → 形参类型/拼写差异保留 B。",
        test_ref="unit/concurrency/allocator_aware_test.cpp:TEST(PromiseAllocator, MoveConstructorTransfersStateAndIgnoresAllocator)",
        evidence="转移共享状态/存储、allocator 不参与（a is not used）；三形态同形。契约 #27。",
    ),
    300: dict(
        family="concurrency-tag移动",
        boundary="同 row 298（`promise<_Res>` 形态）：allocator-extended 移动构造以 tag 载体承载；形参类型差异保留 B。",
        test_ref="unit/concurrency/allocator_aware_test.cpp:TEST(PromiseAllocator, MoveConstructorTransfersStateAndIgnoresAllocator)",
        evidence="同 row 298。契约 #27。",
    ),
    302: dict(
        family="concurrency-tag移动",
        boundary="同 row 298（`promise<T&>` 形态）：allocator-extended 移动构造以 tag 载体承载；形参类型差异保留 B。",
        test_ref="unit/concurrency/allocator_aware_test.cpp:TEST(PromiseAllocator, MoveConstructorTransfersStateAndIgnoresAllocator)；TEST(PromiseAllocator, ReferenceAndVoidForms)",
        evidence="同 row 298（引用/void 形态同形）。契约 #27。",
    ),
    888: dict(
        family="concurrency-ext-swap",
        boundary="C++14 `[futures.unique_future]` **无成员 swap**（GCC 6.4 头无公开 swap，仅私有 `_M_swap`；libstdc++ 15 实测 `std::future<int>::swap` 不存在）→ 本库 `future::swap` 为非标准扩展，按扩展政策保留 B。语义=共享状态交换（`_M_swap`），自交换无操作。",
        contract_ref="concurrency.md #30（成员 swap 扩展 B）、#26（标准自由 swap A；`cxx14::swap` 泛型经 tag 移动）",
        test_ref="unit/concurrency/future_test.cpp:TEST(Future, TagMoveSwapForms)（swap + cxx14::swap 回交换 + 自交换）",
        evidence="1.0.8 标准成员判定复核：GCC 6.4 `future` 类无公开 swap；本机 g++15 `-std=c++14` `std::future<int> a,b; a.swap(b)` → error: ‘class std::future<int>’ has no member named ‘swap’；`a = b` 同样 deleted。`unit/concurrency/future_test.cpp` 扩展用例 PASS。",
    ),
    897: dict(
        family="concurrency-ext-swap",
        boundary="C++14 `[futures.shared_future]` **无成员 swap**（GCC 6.4/本机 libstdc++ 15 实测均无；shared_future 可拷贝，标准未提供成员 swap）→ 本库 `shared_future::swap` 为非标准扩展，保留 B。语义=共享状态交换。",
        contract_ref="concurrency.md #30（成员 swap 扩展 B）、#16",
        test_ref="unit/concurrency/shared_future_test.cpp:TEST(SharedFuture, TagMoveAndSwapForms)（swap + cxx14::swap 回交换 + 自交换）",
        evidence="同 row 888：`std::shared_future<int> a,b; a.swap(b)` 在 g++15 `-std=c++14` 编译失败（no member named ‘swap’）；本库扩展用例 PASS。extra-audit 原“标准成员（libc++ 明确声明）”判定更正为非标准扩展。",
    ),
    1061: dict(
        family="concurrency-arity",
        boundary="reference `template<typename _Res, typename... _ArgTypes> class packaged_task<_Res(_ArgTypes...)>` 无界变参；C++98 无变参类模板 → 展开 0~8 元 9 个偏特化（arity 上限 8）→ 非等价，保留 B。",
        test_ref="negative/concurrency/neg_packaged_task_nine_signature_args.cpp；unit/concurrency/packaged_task_test.cpp:TEST(PackagedTask, ZeroToSevenArguments)",
        evidence="头文件 9 个特化（packaged_task<_Res()> … <_Res(_A0.._A7)>）；9 元签名负向用例编译拒绝（NEG-EXPECT 命中）。契约 #18 B。",
    ),
    1025: dict(
        family="chrono-duration-default-ctor",
        boundary="reference `constexpr duration() = default;`（内建 rep 默认初始化=不确定）；C++98 无法写 `= default`，且 converting 构造模板抑制隐式默认构造（g++ -std=c++98 实测 `no matching function for call to D::D()`）→ 任何用户构造只能二选一：本库 `duration() : __r()` 零初始化 → value-init 与 std 一致（`duration<int>()`/`{}` 得 0）、default-init 比 std 更确定（std 不写值）；删除零初始化则反转。二选一不可同时消除 → 保留 B，不得近似冒充 A。",
        contract_ref="chrono.md #11（B，1.0.8 复核保留）、§1.0.8 B 类收口",
        test_ref="unit/chrono/duration_test.cpp:TEST(ChronoDuration, DefaultConstructZeroInitializes)；b-review/probes/probe_runtime_boundary.cpp（双编译 default-init/value-init 对拍）",
        evidence="1.0.8 双编译探针实测：std `duration<int>` default-init 不写存储（writes=0）/ value-init 写零（count()==0）；本库零初始化 ctor 使两者均 0。C++98 `= default` 不可表达且隐式默认构造被构造模板抑制 → 原 a-review「删零初始化升 A」建议经复核不可行，保留 B（诚实边界）。",
    ),
}

MODULE_ORDER = ["atomic", "chrono", "concurrency", "error", "smart_ptr"]


def read_csv(path):
    with open(path, encoding="utf-8") as fh:
        return list(csv.DictReader(fh))


def repo_path(repo, rel):
    return os.path.join(repo, rel)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--repo", default=".")
    ap.add_argument("--check", action="store_true", help="只做闭合校验，不写 CSV")
    args = ap.parse_args(argv)
    repo = os.path.abspath(args.repo)
    base = os.path.join("docs", "API分析", "api-surface")
    cls_rows = read_csv(repo_path(repo, os.path.join(base, "classification", "runtime.csv")))
    b_actions = read_csv(repo_path(repo, os.path.join(base, "b-actions", "runtime.csv")))
    a_review = read_csv(repo_path(repo, os.path.join(base, "a-review", "runtime.csv")))

    # 冻结分类：row_id = 1-based 数据行号（与 b-actions/a-review 的 row_id 约定一致）。
    frozen = dict((i, r) for i, r in enumerate(cls_rows, 1))
    assert len(cls_rows) == 1202, "classification/runtime.csv 应为 1202 数据行"
    assert len(b_actions) == 503, "b-actions/runtime.csv 应为 503 数据行"
    assert len(a_review) == 439, "a-review/runtime.csv 应为 439 数据行"

    # 1.0.5 keep-B：b-actions 中 disposition=保留 B（排除 upgrade=是 的 row 1126）。
    keep = {}
    for r in b_actions:
        rid = int(r["row_id"])
        assert rid in frozen, "b-actions row_id 越界：%s" % rid
        assert frozen[rid]["class"] in ("B", "A"), rid
        if r["upgrade"].startswith("是"):
            assert r["disposition"] == "升级 A", rid
            continue
        assert r["disposition"] == "保留 B", (rid, r["disposition"])
        keep[rid] = r

    # 1.0.7 降 B 14 行。
    downgraded = {}
    for r in a_review:
        if r["class"] != "B":
            continue
        rid = int(r["row_id"])
        assert r["prior_class"] == "A", rid
        downgraded[rid] = r

    b_set = set(keep) | set(downgraded)
    # 闭合：516 = 502 keep-B(1.0.5) + 14 downgrade(1.0.7)
    assert len(keep) == 502, len(keep)
    assert len(downgraded) == 14, len(downgraded)
    assert len(b_set) == 516, len(b_set)
    assert not (set(keep) & set(downgraded)), "1.0.5 keep-B 与 1.0.7 降 B 重叠"
    # 14 行降 B 必须全部位于 runtime 且冻结类为 A（1.0.7 a-review 已登记）。
    for rid in downgraded:
        assert frozen[rid]["class"] == "A", rid
    # 升级/修复行必须都在 B 全集中。
    assert set(UPGRADE_A) <= b_set and set(FIX_B) <= b_set
    assert not (set(UPGRADE_A) & set(FIX_B)), "同一行不能既升级又仅修复"

    out = []
    for rid in sorted(b_set):
        f = frozen[rid]
        row = dict((k, "") for k in FIELDS)
        row["row_id"] = rid
        row["module"] = f["module"]
        row["diff_type"] = f["diff_type"]
        row["kind"] = f["kind"]
        row["qualname"] = f["qualname"]
        row["prior_class"] = "B"
        if rid in keep:
            src = keep[rid]
            row["family"] = src["family"]
            row["reason"] = src["reason"]
            row["boundary"] = src["boundary"]
            row["cxx98_limit"] = src["cxx98_limit"]
            row["platform_limit"] = src["platform_limit"]
            row["contract_ref"] = src["contract_ref"]
            row["test_ref"] = src["test_ref"]
            row["evidence"] = src["evidence"]
            row["change_ref"] = "无（keep-B 复核）"
        else:
            src = downgraded[rid]
            d = DOWNGRADE.get(rid)
            if d is None:
                # 14 行降 B 中由 1.0.8 升级 A 的行（311/312/1103）：基础字段由
                # UPGRADE_A 覆盖，这里只给最小占位。
                d = dict(
                    family="concurrency-future-copy-assign",
                    boundary="1.0.7 降 B：reference 拷贝赋值 deleted；1.0.8 升级 A（见 change_ref）。",
                    test_ref="negative/concurrency/neg_future_copy_assign.cpp",
                    contract_ref="concurrency.md #15",
                    evidence="1.0.7 降 B 登记见 classification-1.0.7.md §3；1.0.8 升级详见本行 change_ref。",
                )
            row["family"] = d["family"]
            row["reason"] = "1.0.7 A 复审降 B：%s" % src["action"]
            row["boundary"] = d.get("boundary", "")
            row["cxx98_limit"] = "见 boundary（C++98 语言/载体限制）"
            row["platform_limit"] = "无平台依赖" if f["module"] != "concurrency" else "线程运行时依赖宿主平台（pthread/win32），本行边界为 C++98 语言形态"
            row["contract_ref"] = d.get(
                "contract_ref",
                "concurrency.md #15" if f["module"] == "concurrency" else "chrono.md #11")
            row["test_ref"] = d.get("test_ref", "")
            row["evidence"] = d.get("evidence", "")
            row["change_ref"] = "无（keep-B 复核）"

        if rid in UPGRADE_A:
            u = UPGRADE_A[rid]
            row["disposition"] = "upgrade-a"
            row["final_class"] = "A"
            row["boundary"] = u["boundary"]
            row["contract_ref"] = u["contract_ref"]
            row["test_ref"] = u["test_ref"]
            row["evidence"] = u["evidence"]
            row["change_ref"] = u["change_ref"]
        elif rid in FIX_B:
            x = FIX_B[rid]
            row["disposition"] = "fix-b"
            row["final_class"] = "B"
            row["boundary"] = x["boundary"]
            row["evidence"] = row["evidence"] + "；" + x["evidence"]
            row["change_ref"] = x["change_ref"]
        else:
            row["disposition"] = "keep-b"
            row["final_class"] = "B"
            if rid not in keep:
                row["evidence"] = row["evidence"] + "；1.0.8 复核：边界可复现、非升级项（不得近似冒充 A）"
            else:
                row["evidence"] = row["evidence"] + "；1.0.8 复核：边界可复现 keep-B"
        out.append(row)

    # 行级校验。
    for row in out:
        for k in FIELDS:
            assert row[k] is not None
        assert row["disposition"] in ("keep-b", "fix-b", "upgrade-a"), row
        assert row["final_class"] in ("B", "A")
        assert row["evidence"].strip() and row["boundary"].strip(), row["row_id"]
        assert row["test_ref"].strip() and row["contract_ref"].strip(), row["row_id"]
        if row["disposition"] == "upgrade-a":
            assert row["final_class"] == "A"
            assert "private" in row["change_ref"] or "duration()" in row["change_ref"], row
        elif row["disposition"] == "fix-b":
            assert row["final_class"] == "B" and row["change_ref"] != "无（keep-B 复核）"
        else:
            assert row["final_class"] == "B" and row["change_ref"] == "无（keep-B 复核）"

    stats = {
        "total_b_rows": len(out),
        "disposition": {
            "keep-b": sum(1 for r in out if r["disposition"] == "keep-b"),
            "fix-b": sum(1 for r in out if r["disposition"] == "fix-b"),
            "upgrade-a": sum(1 for r in out if r["disposition"] == "upgrade-a"),
        },
        "final_class": {
            "B": sum(1 for r in out if r["final_class"] == "B"),
            "A": sum(1 for r in out if r["final_class"] == "A"),
        },
        "by_module": {},
        "sources": {
            "keep_b_1_0_5": len(keep),
            "downgrade_b_1_0_7": len(downgraded),
            "b_actions_rows_excluded_upgrade_a": 1,
        },
        "upgrade_rows": sorted(UPGRADE_A),
        "fix_rows": sorted(FIX_B),
        "closure": "PASS",
    }
    for mod in MODULE_ORDER:
        rows = [r for r in out if r["module"] == mod]
        stats["by_module"][mod] = {
            "B": len(rows),
            "keep-b": sum(1 for r in rows if r["disposition"] == "keep-b"),
            "fix-b": sum(1 for r in rows if r["disposition"] == "fix-b"),
            "upgrade-a": sum(1 for r in rows if r["disposition"] == "upgrade-a"),
        }

    outdir = repo_path(repo, os.path.join(base, "b-review"))
    logdir = os.path.join(outdir, "logs")
    os.makedirs(logdir, exist_ok=True)
    if not args.check:
        with open(os.path.join(outdir, "runtime.csv"), "w", encoding="utf-8", newline="") as fh:
            w = csv.DictWriter(fh, fieldnames=FIELDS)
            w.writeheader()
            for row in out:
                w.writerow(row)
    with open(os.path.join(logdir, "closure-108-runtime.json"), "w", encoding="utf-8") as fh:
        json.dump(stats, fh, ensure_ascii=False, indent=2, sort_keys=True)
        fh.write("\n")

    print("RESULT: PASS")
    print("B 全集（1.0.5 keep-B 502 + 1.0.7 降 B 14）= %d" % stats["total_b_rows"])
    print("disposition: keep-b %d / fix-b %d / upgrade-a %d" % (
        stats["disposition"]["keep-b"], stats["disposition"]["fix-b"],
        stats["disposition"]["upgrade-a"]))
    print("final_class: B %d / A %d" % (
        stats["final_class"]["B"], stats["final_class"]["A"]))
    for mod in MODULE_ORDER:
        m = stats["by_module"][mod]
        print("  %-10s B=%3d  keep=%3d fix=%d upgrade=%d" % (
            mod, m["B"], m["keep-b"], m["fix-b"], m["upgrade-a"]))
    if args.check:
        print("（--check：未写 runtime.csv，仅校验并刷新 logs/closure-108-runtime.json）")
    return 0


if __name__ == "__main__":
    sys.exit(main())
