#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""accept_matrix.py —— functional 边界/接受性编译差分（自由代码片段）。

对每个 case 生成一个 TU 的 main() 片段，分别用：
  cxx14: g++ -std=c++98 -DCXX14_MODE -Iinclude
  std  : g++ -std=c++17          （std::invoke 自 C++17 起可用）
编译，比较接受/拒绝。差异项需对照 docs/test-contract/functional.md §8 已知边界分级。
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
WORK = os.path.join(REPO, '_hunt', 'functional', 'accept_matrix')
os.makedirs(WORK, exist_ok=True)

COMMON = r'''
#include <cstddef>
#ifdef CXX14_MODE
# include <cxx14/cxx14.hpp>
namespace cf = cxx14;
# define MOVE(x) cf::move(x)
#else
# include <functional>
# include <memory>
# include <utility>
namespace cf = std;
# define MOVE(x) std::move(x)
#endif

struct C
{
  int m;
  C() : m(1) {}
  explicit C(int x) : m(x) {}
  int f(int x) { return m + x; }
  int cf(int x) const { return m + x; }
  int zero() { return m; }
  int vf(int, ...) { return m; }
  int var_i(int x, ...) { return m + x; }
};
struct D : C { };
struct f1 { typedef int result_type; int operator()(int x) const { return x; } };
struct f0 { typedef int result_type; int operator()() const { return 1; } };
struct f_i8 { int operator()(int, int, int, int, int, int, int, int) const { return 0; } };
struct not_callable { };
struct f_void_ret_nonvoid { int operator()() const { return 3; } };

int free_f(int x) { return x; }
int &free_ref() { static int r = 1; return r; }
const int ci = 5;

C g_c(5);
'''

CASES = [
    # ---- bind<R>（TR1 扩展）各种 R ----
    ('bind_R_int_2args', 'cf::function<int(int)> f = cf::bind<int>(free_f, cf::placeholders::_1); f(1);'),
    ('bind_R_double', 'cf::function<double(int)> f = cf::bind<double>(free_f, cf::placeholders::_1); f(1);'),
    ('bind_R_void_0', 'cf::function<void()> f = cf::bind<void>(f0()); f();'),
    ('bind_R_void_1ph', 'cf::function<void(int)> f = cf::bind<void>(free_f, cf::placeholders::_1); f(1);'),
    ('bind_R_void_2binds', 'cf::function<void()> f = cf::bind<void>(free_f, 1); f();'),
    ('bind_R_void_pmf', 'cf::function<void(C&,int)> f = cf::bind<void>(&C::f, cf::placeholders::_1, cf::placeholders::_2); f(g_c, 1);'),
    ('bind_R_intref', 'cf::function<int&()> f = cf::bind<int&>(free_ref); f();'),
    ('bind_R_constref', 'cf::function<const int&()> f = cf::bind<const int&>(ci); f();'),

    # ---- reference_wrapper 包成员指针作为可调用体 ----
    ('fn_from_ref_pmd', 'int C::* pm = &C::m; cf::function<int&(C&)> f = cf::ref(pm); f(g_c);'),
    ('fn_from_ref_pmf', 'int (C::*pmf)(int) = &C::f; cf::function<int(C&,int)> f = cf::ref(pmf); f(g_c, 2);'),
    ('fn_from_ref_function', 'cf::function<int(int)> src((f1())); cf::function<int(int)> f = cf::ref(src); int a=1; f(a);'),

    # ---- 弱结果类型（§8-5 边界）----
    ('fn_from_bind_no_result_type', 'struct NR { int operator()(int x) const { return x; } }; cf::function<int(int)> f = cf::bind(NR(), cf::placeholders::_1); f(1);'),

    # ---- mem_fn：PMD volatile / const volatile ----
    ('memfn_pmd_volatile', 'volatile C vc; (void)cf::mem_fn(&C::m)(vc);'),
    ('memfn_pmd_const_volatile', 'const volatile C cvc; (void)cf::mem_fn(&C::m)(cvc);'),
    ('memfn_pmd_refwrap_volatile', 'volatile C vc; (void)cf::mem_fn(&C::m)(cf::ref(vc));'),
    ('memfn_pmd_ptr_volatile', 'volatile C vc; (void)cf::mem_fn(&C::m)((volatile C *)&vc);'),
    ('memfn_pmf_volatile', 'volatile C vc; (void)cf::mem_fn(&C::f)(const_cast<C *>((const C *)&vc), 1);'),
    ('invoke_pmd_volatile_write', 'volatile C vc; cf::invoke(&C::m, vc) = 3;'),
    ('function_pmd_volatile', 'volatile C vc; cf::function<volatile int&(volatile C&)> f = cf::mem_fn(&C::m); f(vc) = 4;'),

    # ---- invoke / mem_fn：变参成员函数 ----
    ('invoke_pmf_vararg', 'int a=1,b=2,c=3; cf::invoke(&C::vf, g_c, a, b, c);'),
    ('memfn_pmf_vararg', 'int a=1,b=2,c=3; cf::mem_fn(&C::vf)(g_c, a, b, c);'),
    ('fn_pmf_vararg', 'cf::function<int(C&,int,int)> f = cf::mem_fn(&C::var_i); int a=1,b=2; f(g_c, a, b);'),

    # ---- mem_fn：智能指针对象（B 类边界，cxx14 用本库 smart_ptr）----
    ('memfn_pmf_smartptr', 'cf::shared_ptr<C> sp(new C(3)); cf::mem_fn(&C::f)(sp, 1);'),

    # ---- function 引用形参签名 ----
    ('fn_ref_sig', 'cf::function<int&(int&)> f = f1(); (void)f;'),
    ('fn_ref_ret', 'cf::function<int&()> f = free_ref; f() = 9;'),
    ('fn_ref_param_bind', 'cf::function<int(int&)> f = cf::bind(f1(), cf::placeholders::_1); int x = 1; f(x);'),

    # ---- 空指针/0 构造（§8-2 边界）----
    ('fn_null_zero', 'cf::function<int(int)> f = 0; (void)f;'),
    ('fn_null_zero_direct', 'cf::function<int()> f(0); (void)f;'),
    ('fn_void_from_int_functor', 'cf::function<void()> f = f0(); f();'),
    ('fn_constref_ret', 'cf::function<const int&()> f = ci; (void)f;'),
    ('fn_null_fptr', 'cf::function<int(int)> f = (int (*)(int))0; (void)f;'),
    ('fn_null_pmd', 'cf::function<int&(C&)> f = (int C::*)0; (void)f;'),

    # ---- 9 元 / 超限（§8-7 边界）----
    ('fn_9args', 'cf::function<int(int,int,int,int,int,int,int,int,int)> f = f_i8(); (void)f;'),
    ('memfn_8args_obj', 'cf::function<int(C&,int,int,int,int,int,int,int,int)> f = cf::mem_fn(&C::f); (void)f;'),

    # ---- mem_fn 结果存 function / bind 组合 ----
    ('fn_from_memfn_pmd', 'cf::function<int&(C&)> f = cf::mem_fn(&C::m); f(g_c) = 2;'),
    ('fn_from_bind_void_result', 'cf::function<void(int)> f = cf::bind(f1(), cf::placeholders::_1); f(1);'),

    # ---- 无 result_type 的类函数对象作为 invoke 目标（§8-13 边界）----
    ('invoke_no_result_type_functor', 'struct NR2 { int operator()(int x) const { return x; } }; NR2 n; cf::invoke(n, 1);'),

    # ---- 移动入口：function tag 移动 / bind tag（§8-9 边界）----
    ('fn_tag_move', 'cf::function<int(int)> f((f1())); cf::function<int(int)> g(MOVE(f)); (void)g;'),
    ('bind_tag_move', 'f1 ff; cf::function<int(int)> f = cf::bind(MOVE(ff), cf::placeholders::_1); int a=1; f(a);'),
]


def source(body):
    return COMMON + '\nint main()\n{\n  ' + body + '\n  return 0;\n}\n'


def compile_one(args):
    idx, name, body = args
    src = source(body)
    base = os.path.join(WORK, 'case_%03d_%s' % (idx, name))
    c14 = base + '_cxx14.cpp'
    cst = base + '_std.cpp'
    with open(c14, 'w') as f:
        f.write(src)
    with open(cst, 'w') as f:
        f.write(src)
    r14 = subprocess.run(['g++', '-std=c++98', '-DCXX14_MODE',
                          '-I' + os.path.join(REPO, 'include'), '-fsyntax-only', c14],
                         capture_output=True, text=True)
    rst = subprocess.run(['g++', '-std=c++17', '-fsyntax-only', cst],
                         capture_output=True, text=True)
    return (idx, name, r14.returncode == 0, rst.returncode == 0,
            (r14.stderr or ''), (rst.stderr or ''))


def main():
    tasks = [(i, n, b) for i, (n, b) in enumerate(CASES)]
    with ThreadPoolExecutor(max_workers=8) as ex:
        results = list(ex.map(compile_one, tasks))
    mism = [r for r in results if r[2] != r[3]]
    print('cases=%d mismatch=%d' % (len(results), len(mism)))
    with open(os.path.join(WORK, 'results.txt'), 'w') as f:
        for r in results:
            f.write('%03d %-32s cxx14=%-6s std=%-6s\n'
                    % (r[0], r[1], 'OK' if r[2] else 'REJECT', 'OK' if r[3] else 'REJECT'))
    for r in mism:
        idx, name, a, b, e14, est = r
        print('\nMISMATCH #%03d %s  cxx14=%s std=%s'
              % (idx, name, 'OK' if a else 'REJECT', 'OK' if b else 'REJECT'))
        print('  cxx14: %s' % ' '.join(e14.split())[:300])
        print('  std  : %s' % ' '.join(est.split())[:300])
    return 0


if __name__ == '__main__':
    sys.exit(main())
