#ifndef _CXX14_DETAIL_PLATFORM_ABI_SYMBOLS_HPP
#define _CXX14_DETAIL_PLATFORM_ABI_SYMBOLS_HPP 1

// ===========================================================================
// cxx14/detail/platform/abi/symbols.hpp —— 外部 ABI 符号名/调用约定归一化
//
// 平台层差异优化方案 P4b：把散落在 detail/exception/abi.hpp 里的
// 「宿主 C++11 ABI 入口」声明差异（P4b 前以 CXX14_DETAIL_HOST_EP_THIS /
// CXX14_DETAIL_HOST_EP_ASM / i386 stdcall 三个临时宏表达）收拢到 abi/ 后端，
// 并补齐 Mach-O（Apple）符号前缀——既有跨平台修复不再散落在 ABI 布局头里。
//
// 归一化项（对应既有实测修复）
//   1) CXX14_ABI_SYMBOL_PREFIX / CXX14_ABI_ASM_SYMBOL(s)
//      __asm__ 标签给的是**精确汇编名**：Itanium mangling 以 "_Z..." 开头，
//      而 PE（MinGW 32 位 cdecl 外部符号）与 Mach-O（Apple）的汇编符号还须
//      再加一个前导下划线。缺失时链接器找不到 libstdc++ 的
//      C1/D1/current_exception 等（32 位 MinGW 与 macOS GNU GCC 实测）。
//      64 位 PE 无此前缀；ELF（Linux/BSD）无此前缀。
//      既有修复：mingw32 前缀（Pe 32）、macOS GNU GCC 宿主符号
//      （d018ca7/d15957e「Mach-O 需要前导下划线」）。
//   2) CXX14_ABI_THIS_CALL
//      MinGW 32 位下，宿主 libstdc++ 的 exception_ptr 成员函数（拷贝构造/
//      析构/CXX14_EXCEPTION_TYPE_CXA）按 thiscall（ECX 传 this）调用；按 cdecl
//      声明会在调用点把实参压栈而宿主按 ECX 取，实测崩溃（07d708a）。
//      其余平台成员函数即普通 cdecl/系统默认。
//   3) CXX14_ABI_SRET_CALLEE_POPS
//      i386 SysV（非 Windows）：返回非平凡类的函数由**被调用方**弹出隐藏
//      返回指针（libstdc++.so 的 current_exception 以 ret $4 返回）。
//      __stdcall__ 在这里表达的正是 callee-pops；否则调用方再清一次栈会把
//      esp 弄错（clang -m32 实测在宿主 CXX14_EXCEPTION_TYPE_CXA 中崩溃；8ba5e0a）。
//      x86_64/PE/Mach-O 无此问题（8e8b8e0 系列五系统 x GCC/Clang x 32/64 修复）。
//
// 用法：只被 abi/ 后端（当前为 itanium.hpp 的宿主 C++11 ABI 入口声明）使用。
// 本目录是 ABI 后端，允许原始宏/裸属性；这些宏只描述**外部符号 ABI**，
// 不参与库内公开类型布局。
//
// 注意（与 P4a 的边界）：属性拼写统一由 platform/compiler/ 的属性层提供；
// P4a 完成后本头的 __attribute__((thiscall/stdcall)) 可换成语义等价的
// platform/compiler 宏。P4b 不依赖 P4a（并行），故此处保留最小裸属性。
// ===========================================================================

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

#ifndef CXX14_ABI_ASM_SYMBOL
# if CXX14_ABI_SYMBOL_PREFIX
/* s 必须是字符串字面量：展开为 "_" s 的相邻字面量连接。 */
#  define CXX14_ABI_ASM_SYMBOL(s) "_" s
# else
#  define CXX14_ABI_ASM_SYMBOL(s) s
# endif
#endif

/* ---------------------------------------------------------------------------
 * 2. 成员函数调用约定（MinGW 32 thiscall）
 * ------------------------------------------------------------------------- */
#ifndef CXX14_ABI_THIS_CALL
# if defined(__MINGW32__) && !defined(__x86_64__)
#  define CXX14_ABI_THIS_CALL __attribute__((__thiscall__))
# else
#  define CXX14_ABI_THIS_CALL
# endif
#endif

/* ---------------------------------------------------------------------------
 * 3. i386 SysV 隐藏返回指针的弹栈方（callee-pops）
 * ------------------------------------------------------------------------- */
#ifndef CXX14_ABI_SRET_CALLEE_POPS
# if defined(__i386__) && !defined(_WIN32) \
     && (defined(__GNUC__) || defined(__clang__))
#  define CXX14_ABI_SRET_CALLEE_POPS __attribute__((__stdcall__))
# else
#  define CXX14_ABI_SRET_CALLEE_POPS
# endif
#endif

#endif // _CXX14_DETAIL_PLATFORM_ABI_SYMBOLS_HPP
