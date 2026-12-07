#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_traits_probe.py —— 生成 type_traits 双标准差分探针（C++98 cxx14 vs std C++17）。

类型矩阵 × 判定矩阵 → `name=value` 行；两模式各自编译运行后 diff。
规避点：long long 用 typedef 避免 -Wlong-long 噪声；class-only 判定只对类类型
实例化；构造/赋值/析构判定只对对象类型实例化（与 std 前置条件一致）。
"""
import os

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(REPO, '_hunt', 'tt', 'probe_traits.cpp')
os.makedirs(os.path.dirname(OUT), exist_ok=True)

TYPES = [
    ('void', 'void'),
    ('cvoid', 'const void'),
    ('bool', 'bool'),
    ('char', 'char'),
    ('schar', 'signed char'),
    ('uchar', 'unsigned char'),
    ('wchar_t', 'wchar_t'),
    ('short', 'short'),
    ('ushort', 'unsigned short'),
    ('int', 'int'),
    ('cint', 'const int'),
    ('vint', 'volatile int'),
    ('cvint', 'const volatile int'),
    ('uint', 'unsigned int'),
    ('long', 'long'),
    ('ulong', 'unsigned long'),
    ('ll', 'LL'),
    ('ull', 'ULL'),
    ('float', 'float'),
    ('double', 'double'),
    ('ldouble', 'long double'),
    ('int_ptr', 'int *'),
    ('cint_ptr', 'const int *'),
    ('int_ptr_ptr', 'int **'),
    ('int_ref', 'int &'),
    ('cint_ref', 'const int &'),
    ('int_arr3', 'int[3]'),
    ('cint_arr3', 'const int[3]'),
    ('int_arr3x4', 'int[3][4]'),
    ('fn', 'int()'),
    ('fn_ptr', 'int (*)()'),
    ('fn_type', 'int(int)'),
    ('mem_obj_ptr', 'int C::*'),
    ('mem_fn_ptr', 'int (C::*)()'),
    ('mem_fn_cptr', 'int (C::*)() const'),
    ('enum', 'E'),
    ('union', 'U'),
    ('class', 'C'),
    ('empty', 'Empty'),
    ('poly', 'Poly'),
    ('abstract', 'Abstract'),
    ('vdt', 'VDT'),
    ('nontrivial', 'NonTrivial'),
]

# 对所有类型安全（不要求类完整/可构造）的判定
CATEGORY_TRAITS = [
    'is_void', 'is_const', 'is_volatile', 'is_integral', 'is_floating_point',
    'is_array', 'is_enum', 'is_union', 'is_class', 'is_function',
    'is_pointer', 'is_lvalue_reference', 'is_rvalue_reference',
    'is_reference', 'is_member_pointer', 'is_member_object_pointer',
    'is_member_function_pointer', 'is_fundamental', 'is_arithmetic',
    'is_scalar', 'is_object', 'is_compound', 'is_signed', 'is_unsigned',
    'is_trivial', 'is_trivially_copyable', 'is_standard_layout',
    'is_trivially_destructible', 'is_nothrow_destructible', 'is_destructible',
]

# 仅对类类型（std 前置：T 为 class/union）安全的判定
CLASS_TRAITS = ['is_empty', 'is_polymorphic', 'is_abstract',
                'has_virtual_destructor']

# 构造/赋值/析构：仅对对象类型（非 void/函数/引用/数组）安全
OBJ_TRAITS_0 = ['is_default_constructible', 'is_copy_constructible',
                'is_move_constructible', 'is_trivially_default_constructible',
                'is_trivially_copy_constructible',
                'is_trivially_move_constructible',
                'is_nothrow_default_constructible',
                'is_nothrow_copy_constructible',
                'is_nothrow_move_constructible']
OBJ_TRAITS_1 = ['is_constructible', 'is_trivially_constructible',
                'is_nothrow_constructible']
OBJ_TRAITS_ASSIGN = ['is_copy_assignable', 'is_move_assignable',
                     'is_trivially_copy_assignable', 'is_trivially_move_assignable',
                     'is_nothrow_copy_assignable', 'is_nothrow_move_assignable']
OBJ_TRAITS_ASSIGN_2 = ['is_assignable', 'is_trivially_assignable',
                       'is_nothrow_assignable']

OBJ_TYPES = [t for t in TYPES if t[0] not in ('void', 'cvoid', 'fn', 'fn_type',
                                              'int_ref', 'cint_ref',
                                              'int_arr3', 'cint_arr3', 'int_arr3x4')]
CLASS_TYPES = [t for t in TYPES if t[0] in ('class', 'empty', 'poly', 'abstract',
                                            'vdt', 'nontrivial', 'union')]

TRANSFORMS = [
    ('remove_const', 'int', ['cint']),
    ('remove_volatile', 'int', ['vint']),
    ('remove_cv', 'int', ['cvint']),
    ('add_const', 'const int', ['int']),
    ('add_volatile', 'volatile int', ['int']),
    ('add_cv', 'const volatile int', ['int']),
    ('remove_reference', 'int', ['int_ref', 'cint_ref']),
    ('add_lvalue_reference', 'int &', ['int']),
    ('add_rvalue_reference', 'int &', ['int']),   # C++98：与左值引用同值（B 类）
    ('remove_pointer', 'int', ['int_ptr', 'cint_ptr', 'int_ptr_ptr']),
    ('add_pointer', 'int *', ['int']),
    ('remove_extent', 'int', ['int_arr3', 'int_arr3x4']),
    ('remove_all_extents', 'int', ['int_arr3x4']),
    ('decay', 'int', ['int', 'cint', 'int_ref', 'int_arr3', 'fn_type',
                      'fn_ptr', 'cint_arr3']),
    ('make_signed', 'int', ['int', 'uint', 'char', 'schar', 'uchar', 'short',
                            'ushort', 'long', 'ulong', 'll', 'ull', 'wchar_t']),
    ('make_unsigned', 'unsigned int', ['int', 'uint', 'char', 'schar', 'uchar',
                                       'short', 'ushort', 'long', 'ulong', 'll',
                                       'ull', 'wchar_t']),
]

HEADER = r'''// 自动生成：gen_traits_probe.py（勿手改）——type_traits 双标准差分探针
#include <cstdio>
#include <cstddef>


#ifdef CXX14_MODE
# include <cxx14/type_traits/type_traits.hpp>
namespace mv = cxx14;
# define MODE 1
#else
# include <type_traits>
namespace mv = std;
# define MODE 0
#endif

typedef long long LL;
typedef unsigned long long ULL;

struct Empty {};
struct Poly { virtual ~Poly() {} virtual void f() {} };
struct Abstract { virtual void f() = 0; };
struct VDT { virtual ~VDT() {} };
struct NonTrivial
{
  NonTrivial() {}
  NonTrivial(const NonTrivial &) {}
  NonTrivial &operator=(const NonTrivial &) { return *this; }
  ~NonTrivial() {}
};
struct C
{
  int a;
  int f() const { return a; }
};
enum E { E0 = 0, E1 = 1 };
union U { int i; long l; };
struct Base {};
struct Derived : Base {};
struct PrivateBase {};
struct PrivDerived : private PrivateBase {};
struct PolyBase { virtual ~PolyBase() {} };
struct PolyDerived : PolyBase {};

template <class T> struct LRef { typedef T &type; };

static int g = 0;
static void out(const char *n, long v) { ++g; std::printf("%03d %s=%ld\n", g, n, v); }
'''

lines = [HEADER]
lines.append('int main()\n{\n')

for tname, ttype in TYPES:
    for tr in CATEGORY_TRAITS:
        lines.append('  out("%s.%s", mv::%s<%s>::value);' % (tr, tname, tr, ttype))
for tname, ttype in CLASS_TYPES:
    for tr in CLASS_TRAITS:
        lines.append('  out("%s.%s", mv::%s<%s>::value);' % (tr, tname, tr, ttype))
for tname, ttype in OBJ_TYPES:
    for tr in OBJ_TRAITS_0:
        lines.append('  out("%s.%s", mv::%s<%s>::value);' % (tr, tname, tr, ttype))
    for tr in OBJ_TRAITS_1:
        lines.append('  out("%s.%s", mv::%s<%s>::value);' % (tr, tname, tr, ttype))
    lines.append('  out("is_assignable.%s", mv::is_assignable<LRef<%s>::type, %s>::value);' % (tname, ttype, ttype))
    for tr in OBJ_TRAITS_ASSIGN:
        lines.append('  out("%s.%s", mv::%s<%s>::value);' % (tr, tname, tr, ttype))
    lines.append('  out("is_nothrow_assignable.%s", mv::is_nothrow_assignable<LRef<%s>::type, %s>::value);' % (tname, ttype, ttype))
    lines.append('  out("is_trivially_assignable.%s", mv::is_trivially_assignable<LRef<%s>::type, %s>::value);' % (tname, ttype, ttype))

# is_same / is_convertible / is_base_of
SAME_PAIRS = [
    ('int', 'int'), ('int', 'cint'), ('cint', 'cint'), ('int', 'long'),
    ('int_ref', 'int_ref'), ('int_ptr', 'int_ptr'), ('fn', 'fn'),
    ('fn', 'fn_ptr'), ('int_arr3', 'int_arr3'), ('class', 'class'),
    ('empty', 'empty'), ('ull', 'ull'), ('ll', 'll'),
]
TM = dict(TYPES)
TM.update({'Base': 'Base', 'Derived': 'Derived', 'PrivateBase': 'PrivateBase',
           'PrivDerived': 'PrivDerived', 'PolyBase': 'PolyBase',
           'PolyDerived': 'PolyDerived'})
for a, b in SAME_PAIRS:
    lines.append('  out("is_same.%s.%s", mv::is_same<%s, %s>::value);' % (a, b, TM[a], TM[b]))

CONVERT_PAIRS = [('int', 'double'), ('double', 'int'), ('int', 'uint'),
                 ('int_ptr', 'cint_ptr'), ('cint_ptr', 'int_ptr'),
                 ('int', 'int'), ('Derived', 'Base'), ('Base', 'Derived'),
                 ('Derived', 'Derived'), ('void', 'void')]
for a, b in CONVERT_PAIRS:
    lines.append('  out("is_convertible.%s.%s", mv::is_convertible<%s, %s>::value);' % (a, b, TM[a], TM[b]))

BASE_PAIRS = [('Derived', 'Base'), ('Base', 'Derived'), ('Derived', 'Derived'),
              ('PrivDerived', 'PrivateBase'), ('PolyDerived', 'PolyBase'),
              ('PolyDerived', 'PolyDerived')]
for a, b in BASE_PAIRS:
    lines.append('  out("is_base_of.%s.%s", mv::is_base_of<%s, %s>::value);' % (a, b, TM[a], TM[b]))

# 变换：比较类型同一性（期望类型写死，双模式同码），以及 rank/extent/alignment
for tr, expected, types in TRANSFORMS:
    for t in types:
        lines.append('  out("same.%s.%s", mv::is_same<mv::%s<%s>::type, %s>::value);'
                     % (tr, t, tr, TM[t], expected))

RANK_EXTENT = [('int_arr3', 3), ('int_arr3x4', 3), ('int', 0), ('cint_arr3', 3)]
for t, _ in [('int_arr3', 3), ('int_arr3x4', 3), ('int', 0), ('cint_arr3', 3)]:
    lines.append('  out("rank.%s", mv::rank<%s>::value);' % (t, TM[t]))
for t in ['int_arr3', 'int_arr3x4', 'int', 'cint_arr3']:
    lines.append('  out("extent.%s", mv::extent<%s>::value);' % (t, TM[t]))
    lines.append('  out("extent2.%s", mv::extent<%s, 1>::value);' % (t, TM[t]))

for t in ['int', 'double', 'int_ptr', 'class', 'int_arr3']:
    lines.append('  out("alignment.%s", (long)mv::alignment_of<%s>::value);' % (t, TM[t]))

lines.append('  out("storage.size", (long)sizeof(mv::aligned_storage<16, 8>::type));')
lines.append('  out("storage.align", (long)mv::alignment_of<mv::aligned_storage<16, 8>::type>::value);')
lines.append('  out("storage.size1", (long)sizeof(mv::aligned_storage<1, 1>::type));')
lines.append('  out("storage.size256", (long)sizeof(mv::aligned_storage<16, 256>::type));')

# integral_constant / conditional / enable_if
lines.append('  out("ic.value", (long)mv::integral_constant<int, 42>::value);')
lines.append('  out("ic.type", (long)mv::is_same<mv::integral_constant<int, 7>::type, int>::value);')
lines.append('  out("true_type", (long)mv::true_type::value);')
lines.append('  out("false_type", (long)mv::false_type::value);')
lines.append('  out("conditional.true", (long)mv::is_same<mv::conditional<true, int, long>::type, int>::value);')
lines.append('  out("conditional.false", (long)mv::is_same<mv::conditional<false, int, long>::type, long>::value);')
lines.append('  out("enable_if.true", (long)mv::is_same<mv::enable_if<true, int>::type, int>::value);')
# enable_if<false, int>::type 不存在（负向契约，非运行时可观察）

# common_type（1~8 元）
CT = [('int,int', 'int', 'int'), ('int,long', 'int', 'long'),
      ('char,int', 'char', 'int'), ('int,double', 'int', 'double'),
      ('ull,ull', 'ull', 'ull')]
for name, a, b in CT:
    lines.append('  out("common2.%s", (long)mv::is_same<mv::common_type<%s, %s>::type, %s>::value);'
                 % (name.replace(',', '.'), TM[a], TM[b], TM[b]))
lines.append('  out("common3", (long)mv::is_same<mv::common_type<int, char, long>::type, long>::value);')
lines.append('  out("common4", (long)mv::is_same<mv::common_type<int, char, long, short>::type, long>::value);')

# underlying_type
# underlying_type：老编译器（GCC 4.4.7/Clang 3.4）诚实失败无 type，故差分探针
# 只在 std 侧取值；cxx14 侧由单测/负向用例覆盖（见 findings §五）。
lines.append('#if !MODE')
lines.append('  out("underlying.E", (long)mv::is_same<mv::underlying_type<E>::type, unsigned int>::value || mv::is_same<mv::underlying_type<E>::type, int>::value);')
lines.append('#endif')

lines.append('  out("done", 1);')
lines.append('  return 0;')
lines.append('}\n')

with open(OUT, 'w', encoding='utf-8') as f:
    f.write('\n'.join(lines))
print('generated', OUT, 'lines=', len('\n'.join(lines).splitlines()))
