// typeindex 跨 TU 测试共享类型（外部链接 + 内部链接边界）
#ifndef HUNT_TU_SHARED_TYPES_HPP
#define HUNT_TU_SHARED_TYPES_HPP 1

namespace ti_hunt
{
struct alpha { int a; };
struct beta { virtual ~beta() { } int b; };
struct gamma { double g; };
struct empty { };
enum color { red, green };
union number { int i; double d; };
struct outer { struct inner { int x; }; };
template <typename T> struct box { T v; };
typedef box<box<box<int> > > box3;
typedef box<box<box<box<box<box<int> > > > > > box6;

// 长名字类型：用于 hash_code 长输入覆盖
struct very_long_type_name_for_hash_coverage_abcdefghijklmnopqrstuvwxyz_0123456789
{ int x; };
} // namespace ti_hunt
#endif
