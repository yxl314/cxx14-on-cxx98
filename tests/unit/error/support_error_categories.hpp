// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 error 模块单元测试共享辅助头：文本完全确定的错误类别。
//
// 为什么需要：generic/system 类别的 message() 文本由宿主 strerror 决定
// （契约 #20/#26 的 B 类边界：文本跨环境/CRT 版本实现定义），所以凡是需要
// 断言 message()/what() 精确文本的用例都改用本文件里的确定性类别。
//
// 只包含公开聚合头；不依赖实现差异。

#ifndef CXX14_TESTS_UNIT_ERROR_SUPPORT_ERROR_CATEGORIES_HPP
#define CXX14_TESTS_UNIT_ERROR_SUPPORT_ERROR_CATEGORIES_HPP 1

#include <cxx14/error/error.hpp>

#include <sstream>
#include <string>

namespace cxx14_test_error
{

// name() 与 message() 都由构造参数固定，便于跨环境精确断言：
// message(i) == "<prefix>:<i>"。
class fixed_category : public cxx14::error_category
{
 public:
  fixed_category(const char *__name, const char *__prefix)
    : _M_name(__name), _M_prefix(__prefix)
  { }

  virtual const char *name() const throw() { return _M_name; }

  virtual std::string message(int __value) const
  {
    std::ostringstream __os;
    __os << _M_prefix << ':' << __value;
    return __os.str();
  }

 private:
  const char *_M_name;
  const char *_M_prefix;
};

// 两个彼此不同、且与 generic/system 都不同的类别（地址身份比较用）。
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

} // namespace cxx14_test_error

#endif // CXX14_TESTS_UNIT_ERROR_SUPPORT_ERROR_CATEGORIES_HPP
