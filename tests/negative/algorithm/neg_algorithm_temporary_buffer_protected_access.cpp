// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// C++98 档（A 类访问控制，1.1.10 复核）：内部类 cxx14::_Temporary_buffer 的
// 三个数据成员 _M_original_len/_M_len/_M_buffer 为 protected（GCC 6.4 同形），
// 公开函数/自由函数不得直接读写；仅派生类可访问（测试探针经派生读取）。
// 本负向锁定 protected 边界未被 1.1.10 的成员属性调整打开。
// NEG-EXPECT: is protected|protected member|protected within this context
#include <cxx14/algorithm/algorithm.hpp>

#include <cstddef>

std::ptrdiff_t raw_buffer_len(cxx14::_Temporary_buffer<int*, int>& buf)
{
	return buf._M_len; // NEG-LINE: protected 成员非法访问
}

int main()
{
	int data[2] = {1, 2};
	cxx14::_Temporary_buffer<int*, int> buf(data, data + 2);
	return raw_buffer_len(buf) == 2 ? 0 : 1;
}
