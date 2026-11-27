#!/usr/bin/env python3
"""从 third_party/gcc-6.4 生成 cxx14:: 命名空间下的智能指针头文件。

用法：python3 src/tools/vendor.py

变换清单（可审计）：
  1. namespace std -> namespace cxx14；
  2. 删除 _GLIBCXX_USE_DEPRECATED 块（auto_ptr 支持），本项目明确排除 auto_ptr；
  3. 内部 include <bits/xxx.h> -> 本目录同名副本（使用改名后的版本）；
  4. 指向本模块类型的 std:: 前缀去掉（unique_ptr / make_unique /
     allocate_shared / __allocate_shared / 6 个 atomic_* 交叉调用）；
  5. include guard 加 _CXX14_ 前缀，避免与系统头冲突；
  6. 文件头加"生成文件"横幅。
生成结果：src/include/cxx14/bits/*.h 与 src/src/shared_ptr_support.cpp。
"""

import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, ".."))
GCC = os.path.join(ROOT, "third_party", "gcc-6.4")
SRC = os.path.join(GCC, "include", "c++", "6", "bits")
OUT = os.path.join(ROOT, "include", "cxx14", "bits")
CC_SRC = os.path.join(GCC, "src", "shared_ptr.cc")
CC_OUT = os.path.join(ROOT, "src", "shared_ptr_support.cpp")

FILES = ["unique_ptr.h", "shared_ptr.h", "shared_ptr_base.h", "shared_ptr_atomic.h"]

GUARDS = {
    "_UNIQUE_PTR_H": "_CXX14_UNIQUE_PTR_H",
    "_SHARED_PTR_H": "_CXX14_SHARED_PTR_H",
    "_SHARED_PTR_BASE_H": "_CXX14_SHARED_PTR_BASE_H",
    "_SHARED_PTR_ATOMIC_H": "_CXX14_SHARED_PTR_ATOMIC_H",
}

# 只改指向本模块自身类型的引用；std::move/forward/tuple 等仍用标准库。
RENAMES = [
    ("std::unique_ptr", "unique_ptr"),
    ("std::make_unique", "make_unique"),
    ("std::allocate_shared", "allocate_shared"),
    ("std::__allocate_shared", "__allocate_shared"),
    ("std::atomic_store_explicit", "atomic_store_explicit"),
    ("std::atomic_load_explicit", "atomic_load_explicit"),
    ("std::atomic_exchange_explicit", "atomic_exchange_explicit"),
    ("std::atomic_compare_exchange_strong_explicit",
     "atomic_compare_exchange_strong_explicit"),
    ("std::atomic_compare_exchange_weak_explicit",
     "atomic_compare_exchange_weak_explicit"),
    ("std::atomic_is_lock_free", "atomic_is_lock_free"),
    # 避免 ADL 把 std::allocate_shared 拉进来（实参是 std::allocator）
    ("return allocate_shared<", "return cxx14::allocate_shared<"),
]

BANNER = (
    "// 生成文件，请勿手改；由 src/tools/vendor.py 从 GCC 6.4 libstdc++ 转换。\n"
    "// 变换：namespace std -> cxx14；去掉 auto_ptr 相关块；内部 include 指向本目录。\n"
    "#include \"compat.h\"\n\n"
)


def strip_deprecated(text):
    return re.sub(r"#if _GLIBCXX_USE_DEPRECATED\n.*?#endif\n", "", text,
                  flags=re.S)


def transform_header(name, text):
    text = strip_deprecated(text)
    text = text.replace("namespace std _GLIBCXX_VISIBILITY(default)",
                        "namespace cxx14")
    for f in FILES:
        text = text.replace("#include <bits/%s>" % f, '#include "%s"' % f)
    for old, new in RENAMES:
        text = text.replace(old, new)
    for old, new in GUARDS.items():
        text = text.replace(old, new)
    return BANNER + text


def transform_cc(text):
    text = text.replace("#include <memory>",
                        '#include <cxx14/smart_ptr/smart_ptr.hpp>\n#include <bits/hash_bytes.h>')
    text = text.replace("namespace std _GLIBCXX_VISIBILITY(default)",
                        "namespace cxx14")
    text = re.sub(r"^_GLIBCXX_BEGIN_NAMESPACE_VERSION\n", "", text, flags=re.M)
    text = re.sub(r"^_GLIBCXX_END_NAMESPACE_VERSION\n", "", text, flags=re.M)
    text = text.replace("_Hash_impl::hash", "std::_Hash_impl::hash")
    return ("// 生成文件，请勿手改；由 src/tools/vendor.py 从 GCC 6.4 "
            "src/c++11/shared_ptr.cc 转换。\n"
            "// 提供 bad_weak_ptr 与 _Sp_locker 的类外定义。\n") + text


def main():
    os.makedirs(OUT, exist_ok=True)
    for name in FILES:
        path = os.path.join(SRC, name)
        with open(path, encoding="utf-8") as fh:
            text = fh.read()
        with open(os.path.join(OUT, name), "w", encoding="utf-8") as fh:
            fh.write(transform_header(name, text))
        print("vendored", name)
    with open(CC_SRC, encoding="utf-8") as fh:
        cc = fh.read()
    with open(CC_OUT, "w", encoding="utf-8") as fh:
        fh.write(transform_cc(cc))
    print("vendored shared_ptr.cc ->", CC_OUT)


if __name__ == "__main__":
    main()
