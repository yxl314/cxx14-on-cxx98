#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""ctor_matrix.py —— function 构造 SFINAE 的 cxx14 vs std(C++14) 编译期差分矩阵。

对 (function 签名 × 可调用体表达式) 组合各生成一个最小 TU：
  cxx14 模式：g++ -std=c++98 -DCXX14_MODE -Iinclude -fsyntax-only
  std   模式：g++ -std=c++14 -fsyntax-only
比较「可构造 / 拒绝」是否一致；不一致项输出供人工分级。
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
WORK = os.path.join(REPO, '_hunt', 'functional', 'ctor_matrix')
os.makedirs(WORK, exist_ok=True)

COMMON = r'''
#include <cstddef>
#ifdef CXX14_MODE
# include <cxx14/cxx14.hpp>
namespace cf = cxx14;
#else
# include <functional>
namespace cf = std;
#endif

struct C
{
  int m;
  C() : m(1) {}
  explicit C(int x) : m(x) {}
  int f(int x) { return m + x; }
  int cf(int x) const { return m + x; }
  int overloaded(int) { return 1; }
  int overloaded(double) { return 2; }
  void vf(int) {}
};
struct D : C { };
int free_f(int x) { return x + 1; }
void free_v(int) {}
double free_d(int x) { return x; }
int free_f0() { return 0; }
int &free_ret_ref() { static int r = 0; return r; }

struct not_callable { };
struct f_i0 { typedef int result_type; int operator()() const { return 1; } };
struct f_i0_nores { int operator()() const { return 1; } };
struct f_v0 { typedef void result_type; void operator()() const {} };
struct f_i1 { typedef int result_type; int operator()(int x) const { return x; } };
struct f_i1_nores { int operator()(int x) const { return x; } };
struct f_i1_nonconst { int operator()(int x) { return x; } };
struct f_i1_ref { int operator()(int &x) const { return x; } };
struct f_i1_cref { int operator()(const int &x) const { return x; } };
struct f_d1 { double operator()(int x) const { return x; } };
struct f_s1 { const char *operator()(int) const { return ""; } };
struct f_i2 { typedef int result_type; int operator()(int a, int b) const { return a + b; } };
struct f_i8 { int operator()(int, int, int, int, int, int, int, int) const { return 0; } };
struct f_i9 { int operator()(int, int, int, int, int, int, int, int, int) const { return 0; } };
struct f_vol { int operator()() volatile { return 1; } };
struct ambiguous { int operator()(int) { return 1; } int operator()(double) { return 2; } };
struct big_functor
{
  int pad[64];
  big_functor() { for (int i = 0; i < 64; ++i) pad[i] = i; }
  int operator()(int x) const { return x + pad[63]; }
};
struct abstract_callable { virtual int operator()(int) const = 0; virtual ~abstract_callable() {} };

C g_c(5);
'''

TEMPLATE = '''
int main()
{
  cf::function<%s> fn((%s));
  (void)fn;
  return 0;
}
'''

# (函数签名, 构造实参表达式)
CASES = []
def add(sig, *exprs):
    for e in exprs:
        CASES.append((sig, e))

add('int()', 'f_i0()', 'f_i0_nores()', 'big_functor()', 'free_f0', '0', 'free_f', 'not_callable()', 'cf::ref(f_i0())')
add('void()', 'f_v0()', 'f_i0()', 'free_f0', '0')
add('int(int)', 'f_i1()', 'f_i1_nores()', 'f_d1()', 'free_f', 'f_i1_nonconst()',
    'f_i1_ref()', 'f_i1_cref()', 'f_vol()', 'not_callable()', '1', 'free_d',
    'ambiguous()', '&C::f', '&C::m', 'cf::ref(g_c)', 'cf::ref(f_i1())',
    'cf::bind(f_i1(), cf::placeholders::_1)', 'cf::bind(f_i2(), cf::placeholders::_1, 3)',
    'cf::function<int(int)>(f_i1())', 'free_ret_ref')
add('void(int)', 'f_v0()', 'f_i1()', 'free_v', 'free_f', 'f_i1_ref()', 'f_i1_cref()')
add('int(int&)', 'f_i1_ref()', 'f_i1_cref()', 'f_i1()', 'free_f')
add('int(const int&)', 'f_i1_cref()', 'f_i1()', 'f_i1_ref()', 'free_f')
add('int(int,int)', 'f_i2()', 'f_i1()', 'f_i8()', 'free_f')
add('int(C&,int)', '&C::f', '&C::cf', 'f_i2()')
add('int(C*,int)', '&C::f', '&C::cf')
add('int(C,int)', '&C::f', '&C::cf')
add('int&(C&)', '&C::m', '&C::f')
add('void(C&,int)', '&C::vf', '&C::f')
add('int(int,int,int,int,int,int,int,int)', 'f_i8()', 'f_i9()')
add('int(int,int,int,int,int,int,int,int,int)', 'f_i9()')
add('int(int,int,int,int,int,int,int,int,int,int)', 'f_i9()')


def tu_source(sig, expr):
    return COMMON + (TEMPLATE % (sig, expr))


def compile_one(args):
    idx, sig, expr = args
    name = 'case_%03d' % idx
    src = tu_source(sig, expr)
    cxx14 = os.path.join(WORK, name + '_cxx14.cpp')
    std = os.path.join(WORK, name + '_std.cpp')
    with open(cxx14, 'w') as f:
        f.write(src)
    with open(std, 'w') as f:
        f.write(src)
    cmd14 = ['g++', '-std=c++98', '-DCXX14_MODE',
             '-I' + os.path.join(REPO, 'include'), '-fsyntax-only', cxx14]
    cmdstd = ['g++', '-std=c++14', '-fsyntax-only', std]
    r14 = subprocess.run(cmd14, capture_output=True, text=True)
    rst = subprocess.run(cmdstd, capture_output=True, text=True)
    return (idx, sig, expr, r14.returncode == 0, rst.returncode == 0,
            (r14.stderr or ''), (rst.stderr or ''))


def main():
    tasks = [(i, sig, expr) for i, (sig, expr) in enumerate(CASES)]
    with ThreadPoolExecutor(max_workers=8) as ex:
        results = list(ex.map(compile_one, tasks))
    mism = [r for r in results if r[3] != r[4]]
    print('cases=%d mismatch=%d' % (len(results), len(mism)))
    with open(os.path.join(WORK, 'results.txt'), 'w') as f:
        for r in results:
            f.write('%03d | fn<%s> <- (%s) | cxx14=%s std=%s\n'
                    % (r[0], r[1], r[2], 'OK' if r[3] else 'REJECT',
                       'OK' if r[4] else 'REJECT'))
    for r in mism:
        idx, sig, expr, ok14, okstd, e14, est = r
        print('\nMISMATCH #%03d fn<%s> <- (%s)  cxx14=%s std=%s'
              % (idx, sig, expr, 'OK' if ok14 else 'REJECT',
                 'OK' if okstd else 'REJECT'))
        print('  cxx14: %s' % ' '.join(e14.split())[:280])
        print('  std  : %s' % ' '.join(est.split())[:280])
    return 0 if not mism else 1


if __name__ == '__main__':
    sys.exit(main())
