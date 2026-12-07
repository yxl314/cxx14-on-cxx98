/* ===========================================================================
 * typeindex 模块 · -fno-rtti 跨 TU 回归共享类型（task-43）
 *
 * 两个 RTTI 生产 TU（typeindex_fno_rtti_rtti_tu.cpp / _tu2.cpp）与
 * -fno-rtti 消费 TU（typeindex_fno_rtti_test.cpp）共享类型声明：
 * 同一外部链接类型在两个 RTTI TU 里由 typeid 产出 type_info，消费 TU 只通过
 * 导出的 type_info* 构造/比较/hash，从而验证 B3 的跨 TU 语义。
 * =========================================================================== */
#ifndef CXX14_TESTS_UNIT_TYPEINDEX_NORTTI_TYPES_HPP
#define CXX14_TESTS_UNIT_TYPEINDEX_NORTTI_TYPES_HPP 1

namespace ti_nortti_hunt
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

typedef box<box<box<int> > > box3;

} // namespace ti_nortti_hunt

#endif
