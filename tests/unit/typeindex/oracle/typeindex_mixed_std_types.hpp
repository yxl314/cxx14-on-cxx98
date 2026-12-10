/* typeindex 混合标准链接回归共享类型：主 TU（C++98）与 C++14 第二 TU 共享同一外部链接
 * 类型——第二 TU 用 C++14 编译 cxx14::type_index 并导出 hash/name/type_info*，主 TU 用
 * C++98 编译后逐项对拍，验证 hash_code 单一 inline 定义（混合标准 TU 链接不出现两套 hash）。 */
#ifndef CXX14_TESTS_UNIT_TYPEINDEX_MIXED_STD_TYPES_HPP
#define CXX14_TESTS_UNIT_TYPEINDEX_MIXED_STD_TYPES_HPP 1

namespace ti_mixed_std_hunt
{

struct alpha
{
	int value;
};

struct beta
{
	virtual ~beta() { }
	int value;
};

template <typename T>
struct box
{
	T value;
};

typedef box<box<box<box<int> > > > box4;

struct very_long_type_name_for_hash_coverage_abcdefghijklmnopqrstuvwxyz_0123456789
{
	int value;
};

} // namespace ti_mixed_std_hunt

#endif
