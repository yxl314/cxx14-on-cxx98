// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* C 类：operator<<(basic_ostream&, thread::id) 不提供（头注释文档化：
 * 需要 <ostream>，C++98 交付面不引入流依赖；用 to_string 类扩展替代）。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <sstream>

int main()
{
  std::ostringstream os;
  cxx14::thread::id id;
  os << id; // NEG-LINE
  return os.str().empty() ? 0 : 1;
}
// NEG-EXPECT: no match|no operator|invalid operands|cannot be used
