// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_ERROR_SUPPORT_ERROR_CATEGORIES_HPP
#define CXX14_TESTS_UNIT_ERROR_SUPPORT_ERROR_CATEGORIES_HPP 1

#include <cxx14/error/error.hpp>

#include <sstream>
#include <string>

namespace cxx14_test_error
{

class fixed_category : public cxx14::error_category
{
 public:
  fixed_category(const char *__name, const char *__prefix)
    : _M_name(__name), _M_prefix(__prefix)
  { }

  virtual const char *name() const throw() { return _M_name; }

  virtual std::string message(int __cxx14_value) const
  {
    std::ostringstream __os;
    __os << _M_prefix << ':' << __cxx14_value;
    return __os.str();
  }

 private:
  const char *_M_name;
  const char *_M_prefix;
};

inline const fixed_category &alternate_category()
{
  static fixed_category __cat("alternate", "alternate");
  return __cat;
}

inline const fixed_category &other_category()
{
  static fixed_category __cat("other", "other");
  return __cat;
}

}

#endif
