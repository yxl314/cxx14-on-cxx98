// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_ABI_SYMBOLS_HPP
#define CXX14_DETAIL_PLATFORM_ABI_SYMBOLS_HPP 1

// cxx14/detail/platform/abi/symbols.hpp —— 外部 ABI 符号名/调用约定归一化
//
// 把「宿主 C++11 ABI 入口」声明差异收拢到 abi/ 后端，并补齐 Mach-O（Apple）
// 符号前缀。归一化项：
//   1) CXX14_ABI_SYMBOL_PREFIX / CXX14_DETAIL_ABI_ASM_SYMBOL(s)
//      __asm__ 标签给的是**精确汇编名**：Itanium mangling 以 "_Z..." 开头，而
//      PE（MinGW 32 位 cdecl 外部符号）与 Mach-O 的汇编符号还须再加一个前导
//      下划线；缺失时链接器找不到 libstdc++ 的 C1/D1/current_exception 等。
//      64 位 PE 与 ELF（Linux/BSD）无此前缀。
//   2) CXX14_DETAIL_ABI_THIS_CALL
//      MinGW 32 位下宿主 libstdc++ 的 exception_ptr 成员函数（拷贝构造/析构/
//      CXX14_EXCEPTION_TYPE_CXA）按 thiscall（ECX 传 this）调用；按 cdecl 声
//      明会在调用点把实参压栈而宿主按 ECX 取，会崩溃；其余平台即普通 cdecl。
//   3) CXX14_DETAIL_ABI_SRET_CALLEE_POPS
//      i386 SysV（非 Windows）：返回非平凡类的函数由**被调用方**弹出隐藏返回
//      指针（libstdc++.so 的 current_exception 以 ret $4 返回）。__stdcall__
//      在这里表达的正是 callee-pops；否则调用方再清一次栈会把 esp 弄错。
//      x86_64/PE/Mach-O 无此问题。
//
// 用法：只被 abi/ 后端（当前为 itanium.hpp 的宿主 C++11 ABI 入口声明）使用。
// 这些宏只描述**外部符号 ABI**，不参与库内公开类型布局；属性拼写统一由
// platform/compiler/ 的属性层提供（本处暂保留最小裸属性）。

/* ---------------------------------------------------------------------------
 * 1. 汇编符号前导下划线（PE 32 / Mach-O）
 * ------------------------------------------------------------------------- */
#ifndef CXX14_ABI_SYMBOL_PREFIX
# if (defined(__MINGW32__) && !defined(__x86_64__)) || defined(__APPLE__)
#  define CXX14_ABI_SYMBOL_PREFIX 1
# else
#  define CXX14_ABI_SYMBOL_PREFIX 0
# endif
#endif

#ifndef CXX14_DETAIL_ABI_ASM_SYMBOL
# if CXX14_ABI_SYMBOL_PREFIX
/* s 必须是字符串字面量：展开为 "_" s 的相邻字面量连接。 */
#  define CXX14_DETAIL_ABI_ASM_SYMBOL(s) "_" s
# else
#  define CXX14_DETAIL_ABI_ASM_SYMBOL(s) s
# endif
#endif

/* ---------------------------------------------------------------------------
 * 2. 成员函数调用约定（MinGW 32 thiscall）
 * ------------------------------------------------------------------------- */
#ifndef CXX14_DETAIL_ABI_THIS_CALL
# if defined(__MINGW32__) && !defined(__x86_64__)
#  define CXX14_DETAIL_ABI_THIS_CALL __attribute__((__thiscall__))
# else
#  define CXX14_DETAIL_ABI_THIS_CALL
# endif
#endif

/* ---------------------------------------------------------------------------
 * 3. i386 SysV 隐藏返回指针的弹栈方（callee-pops）
 * ------------------------------------------------------------------------- */
#ifndef CXX14_DETAIL_ABI_SRET_CALLEE_POPS
# if defined(__i386__) && !defined(_WIN32) \
     && (defined(__GNUC__) || defined(__clang__))
#  define CXX14_DETAIL_ABI_SRET_CALLEE_POPS __attribute__((__stdcall__))
# else
#  define CXX14_DETAIL_ABI_SRET_CALLEE_POPS
# endif
#endif

#endif // CXX14_DETAIL_PLATFORM_ABI_SYMBOLS_HPP
