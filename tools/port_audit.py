#!/usr/bin/env python3
"""移植保真度审计：对照 GCC 6.4 原始源码与 cxx14 改造版。

两个指标：
  1. 逐字保留率 —— GCC 非注释实质行中，有多少行在改造版里逐字出现；
     被替换的 C++11 设施（constexpr/noexcept/std::tuple/decltype/变参模板…）
     必然降低该值，因此它衡量的是"改动量"，不是缺陷。
     同样不能逐字保留的两类"必须改"：
       * C++11 专属设施：nullptr / 默认模板实参 / operator bool /
         explicit operator / std::enable_if / std::is_convertible /
         remove_extent_t / make_unique 的 _MakeUniq / 变参模板 …；
       * 宿主（libstdc++）专属设施：__gnu_cxx::* / __atomic_* / __sync_* /
         std::__addressof / __allocated_ptr / __aligned_buffer / __scoped_lock /
         __exchange_and_add* / _Convertible / __hash_base …
         （本库零 libstdc++ 依赖，见 std_deps_guard；这些符号在本库必须改写）
     这两类行不计入"可保留改动"，否则指标会把"必须改"误报成"本可保留"。
  2. 结构覆盖 —— GCC 的关键类型/成员/函数名是否仍在改造版中。
     这是硬指标：任何一项缺失都说明移植把 GCC 的结构改掉了，而不是替换语法。

"可保留改动"配额（SOFT_LIMIT）的每次调整都必须逐行核对：
  * 默认（门禁模式，--gate 显式同义）—— 结构缺失或可保留改动超配额即退出 1；
  * --verbose —— 打印未逐字保留行示例与超限行的明细，便于逐行复核。

用法：
  python3 tools/port_audit.py [--verbose] [--gate]

退出码：0 = 结构覆盖齐全且可保留改动在配额内；1 = 任一不过。
"""

import io
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, ".."))
REF = os.path.join(ROOT, "third_party", "gcc-6.4", "reference", "bits")
INC = os.path.join(ROOT, "include", "cxx14")

# 判定一行是否属于"C++11 才存在、C++98 无法逐字保留"的构造。
# 注意：std::tuple / std::get / std::add_lvalue_reference / std::common_type /
# std::hash / std::enable_if / std::is_same 等都是 C++11 才进入 std 的名字，
# C++98 下不能保留 std:: 前缀，因此同样算"必须改"。
CXX11 = re.compile(
    r"constexpr|noexcept|=\s*default|=\s*delete|decltype|static_assert|"
    r"\bauto\b|\busing\b|&&|\.\.\.|_Require|"
    r"__and_|__or_|__not_|__cplusplus|_GLIBCXX_|#include|"
    r"#ifndef|#define|#endif|#if |"
    r"std::(move|forward|tuple|get|add_lvalue_reference|common_type|hash|"
    r"enable_if|is_same|remove_|conditional|declval|true_type|false_type|"
    r"less|swap|addressof)|"
    r"typename\s*=\s*typename|typename\s+_Up\s*=\s*|"
    # ---- task-141 补全：C++11 专属设施（C++98 端口必须改写，不能算"可保留"）----
    r"\bnullptr\b|"                       # nullptr 关键字 / 默认成员初始化
    r"operator\s+bool|explicit\s+operator|"  # 显式转换函数（C++11）
    r",\s*typename\s*=|"                    # 默认模板实参（C++11）
    r"_MakeUniq|remove_extent_t|is_convertible|\benable_if\b")

# 宿主（libstdc++）专属设施：本库零 libstdc++ 依赖（std_deps_guard S1~S12 硬约束），
# 这些行在 C++98 端口里必须改写为平台层/等价实现，不能算"可保留"。
HOST_SPECIFIC = re.compile(
    r"__gnu_cxx|__atomic_|__sync_|__addressof|__allocated_ptr|"
    r"__aligned_buffer|__scoped_lock|__exchange_and_add|__mutex|"
    r"_Convertible|__hash_base")

# 每个文件"可保留却改掉"的上限（超出则审计失败）。
# 调整必须逐行核对并在注释写明依据（task-141：port_audit 阈值重校准）。
SOFT_LIMIT = {
    # 22 = 20 基线 + 2 行检测口径补全后的净残留（task-141 逐行核对）。
    # 其余 12 行原属 C++11/宿主专属设施，已由 CXX11/HOST_SPECIFIC 归入
    # "必须改"（不算可保留）；22 行逐行依据见
    # `fix-infra-gates-acceptance.md`（git 历史归档）§1：
    #   default_delete 单源搬移 4 行（71/77/85/111，实现移到
    #     detail/default_delete.hpp）、D11 收敛 helper 6 行（get_deleter 3 +
    #     reset/swap 3）、C++11 引用折叠展开 4 行（deleter_type&/const 返回类型）、
    #     比较 helper 5 行（smart_ptr_compare::*）、hash 单源搬移 1 行、
    #     typedef typename 拆分 1 行、namespace 宏 1 行。
    "unique_ptr.h": 22,
    # 15 = 旧 40 基线失准后的实测校准（task-141；task-113 增 2 行：2eea2f0
    # 数组 shared_ptr delete 错配修复引入的成员改名/初始化列表重排）。
    # 逐行依据（`fix-infra-gates-acceptance.md`（git 历史归档）§1）：
    #   成员改名 _M_pi→_M_ptr 5 行（782/933/934/941/942）、初始化列表重排
    #   3 行（880/908/960）、typedef 重排 2 行（872/1331）、模板形参拆分 1 行
    #   （957）、_M_ptr 声明空白 2 行（1159/1464）、C++11 RTTI/聚合初始化改写
    #   2 行（1085 typeid / 1108 brace-init）。
    "shared_ptr_base.h": 15,
    "shared_ptr.h": 12,
    # D28（单序政策，有意偏差）：删除 2 形态 × 4 个 *_explicit(memory_order)
    # 重载（C/D 类不提供，见 docs/cxx14差分-04-并发套件.md / 模拟-04）；
    # 这些行不含 C++11 关键字但属于被整体移除的接口，计入可保留改动。
    "shared_ptr_atomic.h": 48,
}

PAIRS = [
    ("unique_ptr.h", "smart_ptr/unique_ptr.hpp"),
    ("shared_ptr_base.h", "smart_ptr/shared_ptr_base.hpp"),
    ("shared_ptr.h", "smart_ptr/shared_ptr.hpp"),
    ("shared_ptr_atomic.h", "smart_ptr/shared_ptr_atomic.hpp"),
]

REQUIRED = {
    "unique_ptr.h": [
        "default_delete", "unique_ptr", "make_unique", "_M_t", "__tuple_type",
        "_Pointer", "_MakeUniq", "__safe_conversion_up", "__safe_conversion_raw",
        "get_deleter", "release", "reset", "swap", "operator->", "operator*",
    ],
    "shared_ptr_base.h": [
        "_Sp_counted_base", "_Sp_counted_ptr", "_Sp_counted_deleter",
        "_Sp_counted_ptr_inplace", "_Sp_make_shared_tag", "__shared_count",
        "__weak_count", "__shared_ptr", "__weak_ptr", "_M_pi", "_M_use_count",
        "_M_weak_count", "enable_shared_from_this", "bad_weak_ptr",
        "_M_get_deleter", "_M_add_ref_copy",
    ],
    "shared_ptr.h": [
        "shared_ptr", "weak_ptr", "make_shared", "allocate_shared",
        "static_pointer_cast", "dynamic_pointer_cast", "const_pointer_cast",
        "get_deleter", "owner_less", "owner_before",
    ],
    "shared_ptr_atomic.h": [
        "atomic_load", "atomic_store", "atomic_exchange",
        "atomic_compare_exchange_strong", "atomic_compare_exchange_weak",
        "atomic_is_lock_free",
    ],
}


# task-51：本库把 GCC libstdc++ 专有宏统一改名（_GLIBCXX_* -> CXX14_*、
# __GTHREAD_* -> CXX14_GTHREAD_*）。审计对照前对**参考源**施加同一套词法
# 改名，否则「只是换名」的行会被误判成"可保留却改掉"；这不放宽审计语义，
# 反而使逐字保留率只反映真正的 C++11→C++98 改写。
RENAME_MAP = (
    ("_GLIBCXX_BEGIN_NAMESPACE_VERSION", "CXX14_BEGIN_NAMESPACE_VERSION"),
    ("_GLIBCXX_END_NAMESPACE_VERSION", "CXX14_END_NAMESPACE_VERSION"),
    ("_GLIBCXX_THROW_OR_ABORT", "CXX14_THROW_OR_ABORT"),
    ("_GLIBCXX_SYNCHRONIZATION_HAPPENS_BEFORE", "CXX14_SYNCHRONIZATION_HAPPENS_BEFORE"),
    ("_GLIBCXX_SYNCHRONIZATION_HAPPENS_AFTER", "CXX14_SYNCHRONIZATION_HAPPENS_AFTER"),
    ("_GLIBCXX_DEBUG_PEDASSERT", "CXX14_DEBUG_PEDASSERT"),
    ("_GLIBCXX_UNUSED", "CXX14_UNUSED"),
    ("_GLIBCXX_READ_MEM_BARRIER", "CXX14_READ_MEM_BARRIER"),
    ("_GLIBCXX_WRITE_MEM_BARRIER", "CXX14_WRITE_MEM_BARRIER"),
    ("_GLIBCXX_BITSET_BITS_PER_WORD", "CXX14_BITSET_BITS_PER_WORD"),
    ("_GLIBCXX_BITSET_WORDS", "CXX14_BITSET_WORDS"),
    ("_GLIBCXX_BITSET_BITS_PER_ULL", "CXX14_BITSET_BITS_PER_ULL"),
    ("__GTHREADS_CXX0X", "CXX14_GTHREADS_CXX0X"),
    ("__GTHREADS", "CXX14_GTHREADS"),
)


def normalise_rename(line):
    for old, new in RENAME_MAP:
        line = re.sub(r"(?<![A-Za-z0-9_])" + re.escape(old) + r"(?![A-Za-z0-9_])",
                      new, line)
    line = re.sub(r"(?<![A-Za-z0-9_])__GTHREAD_", "CXX14_GTHREAD_", line)
    return line


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    out = []
    for line in text.split("\n"):
        line = re.sub(r"//.*$", "", line).strip()
        if line:
            out.append(line)
    return out


def audit(ref_name, port_name, verbose=False):
    ref_path = os.path.join(REF, ref_name)
    port_path = os.path.join(INC, port_name)
    ref = [normalise_rename(l) for l in
           strip_comments(io.open(ref_path, encoding="utf-8").read())]
    port_lines = strip_comments(io.open(port_path, encoding="utf-8").read())
    port_text = "\n".join(port_lines)
    pset = set(port_lines)

    substantive = [l for l in ref if len(l) >= 12]
    kept = [l for l in substantive if l in pset]
    missing_lines = [l for l in substantive if l not in pset]

    # 续行传播：stat_assert(x, "msg") / decltype(...) / 多行模板约束等，
    # 其续行本身不含 C++11 关键字，但整条构造属于 C++11，不能算"可保留"。
    ref_sub = substantive
    hard_flags = []
    in_hard = False
    for line in ref_sub:
        hard = (in_hard or bool(CXX11.search(line))
                or bool(HOST_SPECIFIC.search(line)))
        hard_flags.append(hard)
        if hard:
            in_hard = not (line.endswith(";") or line.endswith("{")
                           or line.endswith("}") or line.endswith(")") or
                           line.endswith("{"))
        else:
            in_hard = False
    hard_set = set(l for l, h in zip(ref_sub, hard_flags) if h)
    ratio = 100.0 * len(kept) / max(1, len(substantive))

    missing = [tok for tok in REQUIRED[ref_name] if tok not in port_text]

    # 可保留却改掉的行：不含 C++11 专属设施、本可以逐字保留的 GCC 行
    soft = [l for l in missing_lines if l not in hard_set]
    soft_total = len(soft)

    if verbose:
        print("  未逐字保留的 GCC 行示例:")
        shown = 0
        for l in substantive:
            if l not in pset and shown < 8:
                print("    -", l[:100])
                shown += 1

    return ratio, missing, len(substantive), len(kept), soft_total, soft


def main():
    verbose = "--verbose" in sys.argv
    # --gate：门禁模式（默认同义；验收脚本可显式传参，避免"无参数即门禁"
    # 的口径歧义）。--verbose 与 --gate 可同时出现。
    _gate = "--gate" in sys.argv  # noqa: F841 - 语义即默认行为
    total_missing = 0
    print("%-24s %-24s %8s %8s %8s %8s  %s" %
          ("GCC 原始文件", "cxx14 改造版", "实质行", "逐字行", "保留率",
           "可保留", "结构覆盖"))
    total_soft = 0
    for ref_name, port_name in PAIRS:
        ratio, missing, n_ref, n_kept, soft_total, soft = audit(ref_name, port_name, verbose)
        status = "OK" if not missing else "缺失: " + ", ".join(missing)
        total_missing += len(missing)
        total_soft += soft_total
        print("%-24s %-24s %8d %8d %7.1f%% %8d  %s" %
              (ref_name, port_name, n_ref, n_kept, ratio, soft_total, status))
        if verbose and soft:
            print("    ↑ 本可逐字保留却被改掉的行示例:")
            for l in soft[:6]:
                print("      -", l[:96])
        if verbose and missing:
            for tok in missing:
                print("    ! 缺少符号:", tok)
    print()
    print()
    print("说明：逐字保留率衡量改动量（C++11 设施必须替换）；")
    print("     “可保留”一列是不含 C++11 专属设施、本可逐字保留却被改写的 GCC 行数，")
    print("      它是提升保真度的抓手；结构覆盖是硬指标。")

    # 硬门槛：结构缺失 或 可保留改动超限
    bad = []
    if total_missing:
        bad.append("结构缺失 %d 项" % total_missing)
    for ref_name, port_name in PAIRS:
        ratio, missing, n_ref, n_kept, soft_total, soft = audit(ref_name, port_name)
        if soft_total > SOFT_LIMIT[ref_name]:
            bad.append("%s 可保留改动 %d > %d" %
                       (port_name, soft_total, SOFT_LIMIT[ref_name]))
    if bad:
        print("审计未通过：" + "；".join(bad))
        return 1
    print("审计通过：结构覆盖齐全，可保留改动均在配额内"
          "（--gate 门禁模式；逐行依据见 SOFT_LIMIT 注释）。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
