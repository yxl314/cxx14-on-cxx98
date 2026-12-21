// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr C++14 标准模式测试 · 显式转换 / 可构造性 / 可转换性严格 std 对拍
//
// 口径：C++14 标准模式下本库 is_constructible / is_convertible 对智能指针
// 与裸指针、weak_ptr、派生类间关系的结果必须与 std 逐值一致（无条件断言）。
// 自 tests/unit/cxx14/explicit_conversion_test.cpp 与
// tests/unit/smart_ptr/ 的类类型 trait 精确断言迁入；unit 只保留 C++98 可严格
// 判定的基础类型断言。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；只经公开
// 聚合头 <cxx14/smart_ptr/smart_ptr.hpp>。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <memory>
#include <type_traits>

namespace
{

struct base_obj
{
};

struct derived_obj : base_obj
{
};

struct unrelated_obj
{
};

using cxx14_uptr = cxx14::unique_ptr<int>;
using std_uptr = std::unique_ptr<int>;
using cxx14_sptr = cxx14::shared_ptr<int>;
using std_sptr = std::shared_ptr<int>;
using cxx14_wptr = cxx14::weak_ptr<int>;
using std_wptr = std::weak_ptr<int>;

template <typename A, typename B>
bool same_result(bool a, bool b)
{
  return a == b;
}

} // namespace

TEST(SmartPtrCxx14Constructible, RawPointerConstructionMatchesStd)
{
  // unique_ptr<T> 从裸指针显式构造；非 explicit 的转换不可用。
  EXPECT_TRUE((same_result<cxx14_uptr, std_uptr>(
      cxx14::is_constructible<cxx14_uptr, int*>::value,
      std::is_constructible<std_uptr, int*>::value)));
  EXPECT_TRUE((same_result<cxx14_uptr, std_uptr>(
      cxx14::is_convertible<int*, cxx14_uptr>::value,
      std::is_convertible<int*, std_uptr>::value)));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_uptr, int*>::value == true));
  EXPECT_TRUE((cxx14::is_convertible<int*, cxx14_uptr>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_uptr, const int*>::value
               == std::is_constructible<std_uptr, const int*>::value));

  // shared_ptr<T> 从裸指针显式构造；转换到 shared_ptr 不可隐式。
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sptr, int*>::value
               == std::is_constructible<std_sptr, int*>::value));
  EXPECT_TRUE((cxx14::is_convertible<int*, cxx14_sptr>::value
               == std::is_convertible<int*, std_sptr>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sptr, int*>::value == true));
  EXPECT_TRUE((cxx14::is_convertible<int*, cxx14_sptr>::value == false));

  // 数组形态与 nullptr。
  EXPECT_TRUE((cxx14::is_constructible<cxx14::unique_ptr<int[]>, int*>::value
               == std::is_constructible<std::unique_ptr<int[]>, int*>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sptr, std::nullptr_t>::value
               == std::is_constructible<std_sptr, std::nullptr_t>::value));
}

TEST(SmartPtrCxx14Constructible, WeakPointerConstructionMatchesStd)
{
  // shared_ptr 从 weak_ptr 显式构造（bad_weak_ptr 路径）；反方向不可构造。
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sptr, cxx14_wptr>::value
               == std::is_constructible<std_sptr, std_wptr>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_wptr, cxx14_sptr>::value
               == std::is_convertible<std_wptr, std_sptr>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sptr, cxx14_wptr>::value == true));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_wptr, cxx14_sptr>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wptr, cxx14_sptr>::value
               == std::is_constructible<std_wptr, std_sptr>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wptr, cxx14_sptr>::value == true));
}

TEST(SmartPtrCxx14Constructible, DowncastConversionsAreConstrainedAndMatchStd)
{
  // E 缺陷（lead 3915314fc 修复）：shared_ptr/weak_ptr 异型转换构造按
  // C++14 [util.smartptr.shared.cons] p3/p19、[util.smartptr.weak.cons] p3/p6
  // 仅在 Y* 可隐式转换为 element_type* 时参与重载决议（GCC 6.4 `_Convertible`：
  // shared_ptr.h:100/224/241/470/476/482/494）。向下转换（Base -> Derived）的
  // 构造/转换/拷贝/移动/weak 转换全部拒绝，且与 std 逐值一致。
  using cxx14_sb = cxx14::shared_ptr<base_obj>;
  using cxx14_sd = cxx14::shared_ptr<derived_obj>;
  using cxx14_wb = cxx14::weak_ptr<base_obj>;
  using cxx14_wd = cxx14::weak_ptr<derived_obj>;
  using std_sb = std::shared_ptr<base_obj>;
  using std_sd = std::shared_ptr<derived_obj>;
  using std_wb = std::weak_ptr<base_obj>;
  using std_wd = std::weak_ptr<derived_obj>;

  // 向下转换：shared_ptr<Derived> <- shared_ptr<Base>（拷贝/转换构造）。
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_sb>::value
               == std::is_constructible<std_sd, std_sb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_sb>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14::tag<cxx14_sb> >::value
               == std::is_constructible<std_sd, std_sb&&>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_sb, cxx14_sd>::value
               == std::is_convertible<std_sb, std_sd>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_sb, cxx14_sd>::value == false));

  // 向下转换：weak_ptr<Derived> <- weak_ptr<Base>（拷贝/转换构造）。
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14_wb>::value
               == std::is_constructible<std_wd, std_wb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14_wb>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14::tag<cxx14_wb> >::value
               == std::is_constructible<std_wd, std_wb&&>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_wb, cxx14_wd>::value
               == std::is_convertible<std_wb, std_wd>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_wb, cxx14_wd>::value == false));

  // 向下转换：weak_ptr<Derived> <- shared_ptr<Base>（weak <- shared 转换构造）。
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14_sb>::value
               == std::is_constructible<std_wd, std_sb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14_sb>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14::tag<cxx14_sb> >::value
               == std::is_constructible<std_wd, const std_sb&>::value));

  // 向下转换：shared_ptr<Derived> <- weak_ptr<Base>（shared <- weak 显式转换构造）。
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_wb>::value
               == std::is_constructible<std_sd, std_wb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_wb>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14::tag<cxx14_wb> >::value
               == std::is_constructible<std_sd, const std_wb&>::value));
}

TEST(SmartPtrCxx14Constructible, UpcastAndQualificationConversionsMatchStd)
{
  // 向上转换（Derived -> Base）、同型、cv 与 void 方向保持正确。
  using cxx14_sb = cxx14::shared_ptr<base_obj>;
  using cxx14_sd = cxx14::shared_ptr<derived_obj>;
  using cxx14_scb = cxx14::shared_ptr<const base_obj>;
  using cxx14_csd = cxx14::shared_ptr<const derived_obj>;
  using cxx14_sv = cxx14::shared_ptr<void>;
  using cxx14_wb = cxx14::weak_ptr<base_obj>;
  using cxx14_wd = cxx14::weak_ptr<derived_obj>;
  using cxx14_wcv = cxx14::weak_ptr<const base_obj>;
  using cxx14_wv = cxx14::weak_ptr<void>;
  using std_sb = std::shared_ptr<base_obj>;
  using std_sd = std::shared_ptr<derived_obj>;
  using std_scb = std::shared_ptr<const base_obj>;
  using std_csd = std::shared_ptr<const derived_obj>;
  using std_sv = std::shared_ptr<void>;
  using std_wb = std::weak_ptr<base_obj>;
  using std_wd = std::weak_ptr<derived_obj>;
  using std_wcv = std::weak_ptr<const base_obj>;
  using std_wv = std::weak_ptr<void>;

  // 向上（Derived -> Base）：shared/shared、weak/weak、weak<-shared、shared<-weak。
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sb, cxx14_sd>::value
               == std::is_constructible<std_sb, std_sd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sb, cxx14_sd>::value == true));
  EXPECT_TRUE((cxx14::is_constructible<cxx14::shared_ptr<const base_obj>,
                                       cxx14_csd>::value
               == std::is_constructible<std::shared_ptr<const base_obj>,
                                        std_csd>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_sd, cxx14_sb>::value
               == std::is_convertible<std_sd, std_sb>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_sd, cxx14_sb>::value == true));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sb, cxx14::tag<cxx14_sd> >::value
               == std::is_constructible<std_sb, std_sd&&>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wb, cxx14_wd>::value
               == std::is_constructible<std_wb, std_wd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wb, cxx14_wd>::value == true));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_wd, cxx14_wb>::value
               == std::is_convertible<std_wd, std_wb>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_wd, cxx14_wb>::value == true));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wb, cxx14::tag<cxx14_wd> >::value
               == std::is_constructible<std_wb, std_wd&&>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wb, cxx14_sd>::value
               == std::is_constructible<std_wb, std_sd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wb, cxx14_sd>::value == true));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wb, cxx14::tag<cxx14_sd> >::value
               == std::is_constructible<std_wb, const std_sd&>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_sd, cxx14_wb>::value
               == std::is_convertible<std_sd, std_wb>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_sd, cxx14_wb>::value == true));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sb, cxx14_wd>::value
               == std::is_constructible<std_sb, std_wd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sb, cxx14_wd>::value == true));
  // shared_ptr<-weak_ptr 构造为 explicit：is_convertible 两侧均 false。
  EXPECT_TRUE((cxx14::is_convertible<cxx14_wd, cxx14_sb>::value
               == std::is_convertible<std_wd, std_sb>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_wd, cxx14_sb>::value == false));

  // 同型构造：shared<-shared、weak<-weak、weak<-shared、shared<-weak。
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sb, cxx14_sb>::value
               == std::is_constructible<std_sb, std_sb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wb, cxx14_wb>::value
               == std::is_constructible<std_wb, std_wb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wb, cxx14_sb>::value
               == std::is_constructible<std_wb, std_sb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sb, cxx14_wb>::value
               == std::is_constructible<std_sb, std_wb>::value));

  // cv 限定：Derived -> const Base 可转换，const Base -> Derived 拒绝。
  EXPECT_TRUE((cxx14::is_constructible<cxx14_scb, cxx14_sd>::value
               == std::is_constructible<std_scb, std_sd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_scb, cxx14_sd>::value == true));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_scb, cxx14::tag<cxx14_sd> >::value
               == std::is_constructible<std_scb, std_sd&&>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_scb>::value
               == std::is_constructible<std_sd, std_scb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_scb>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14::tag<cxx14_scb> >::value
               == std::is_constructible<std_sd, std_scb&&>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wcv, cxx14_sd>::value
               == std::is_constructible<std_wcv, std_sd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wcv, cxx14_sd>::value == true));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14_sb>::value
               == std::is_constructible<std_wd, std_sb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14::tag<cxx14_scb> >::value
               == std::is_constructible<std_wd, const std_scb&>::value));

  // void 方向：Derived -> void 可转换；void -> Derived 拒绝（E 探针 5 组之一）。
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_sv>::value
               == std::is_constructible<std_sd, std_sv>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_sv>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sv, cxx14_sd>::value
               == std::is_constructible<std_sv, std_sd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sv, cxx14_sd>::value == true));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14_sv>::value
               == std::is_constructible<std_wd, std_sv>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14_sv>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wv, cxx14_sd>::value
               == std::is_constructible<std_wv, std_sd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wv, cxx14_sd>::value == true));

  // 无关类型：两个方向均拒绝。
  using cxx14_su = cxx14::shared_ptr<unrelated_obj>;
  using std_su = std::shared_ptr<unrelated_obj>;
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_su>::value
               == std::is_constructible<std_sd, std_su>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_su>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_su, cxx14_sd>::value
               == std::is_constructible<std_su, std_sd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_su, cxx14_sd>::value == false));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_sb, cxx14_su>::value
               == std::is_convertible<std_sb, std_su>::value));
}

TEST(SmartPtrCxx14Constructible, DowncastAssignmentFollowsGcc64Reference)
{
  // B-14（宿主漂移，登记 docs/验证/1.1.5/smart_ptr.md）：C++14 标准未要求
  // shared_ptr/weak_ptr 赋值模板参与约束；GCC 6.4 的赋值模板无 _Convertible
  // （shared_ptr.h:273-280、weak_ptr:488-505），向下赋值 trait=1，而
  // libstdc++13 等宿主 std=0。本库按 GCC 6.4 参考保持无约束：向下直接断言为
  // true，不与宿主 std 对拍；向上方向两侧一致仍对拍。
  using cxx14_sb = cxx14::shared_ptr<base_obj>;
  using cxx14_sd = cxx14::shared_ptr<derived_obj>;
  using cxx14_wb = cxx14::weak_ptr<base_obj>;
  using cxx14_wd = cxx14::weak_ptr<derived_obj>;
  using std_sb = std::shared_ptr<base_obj>;
  using std_sd = std::shared_ptr<derived_obj>;
  using std_wb = std::weak_ptr<base_obj>;
  using std_wd = std::weak_ptr<derived_obj>;

  // 向上赋值：两侧一致。
  EXPECT_TRUE((cxx14::is_assignable<cxx14_sb&, cxx14_sd&>::value
               == std::is_assignable<std_sb&, std_sd&>::value));
  EXPECT_TRUE((cxx14::is_assignable<cxx14_sb&, cxx14_sd&>::value == true));
  EXPECT_TRUE((cxx14::is_assignable<cxx14_wb&, cxx14_wd&>::value
               == std::is_assignable<std_wb&, std_wd&>::value));
  EXPECT_TRUE((cxx14::is_assignable<cxx14_wb&, cxx14_wd&>::value == true));
  // 向下赋值：按 GCC 6.4 参考直接断言（B-14，不要求 std 相等）。
  EXPECT_TRUE((cxx14::is_assignable<cxx14_sd&, cxx14_sb&>::value == true));
  EXPECT_TRUE((cxx14::is_assignable<cxx14_wd&, cxx14_wb&>::value == true));
  EXPECT_TRUE((cxx14::is_assignable<cxx14_wd&, cxx14_sb&>::value == true));
}

TEST(SmartPtrCxx14Constructible, DefaultAndCopyConstructibleMatchesStd)
{
  EXPECT_TRUE((cxx14::is_default_constructible<cxx14_uptr>::value
               == std::is_default_constructible<std_uptr>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<cxx14_sptr>::value
               == std::is_default_constructible<std_sptr>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<cxx14_wptr>::value
               == std::is_default_constructible<std_wptr>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14_uptr>::value
               == std::is_copy_constructible<std_uptr>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14_sptr>::value
               == std::is_copy_constructible<std_sptr>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14_wptr>::value
               == std::is_copy_constructible<std_wptr>::value));
}
