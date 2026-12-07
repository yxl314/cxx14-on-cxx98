// 双标准 oracle 共享声明：迭代器设施的值语义差分用例表。
#ifndef CXX14_TEST_ITERATOR_DIFF_CASES_HPP
#define CXX14_TEST_ITERATOR_DIFF_CASES_HPP 1

struct IT_DIFF_CASE
{
	const char *name;
	long (*run)(long *aux);
	int check;
};

#endif
