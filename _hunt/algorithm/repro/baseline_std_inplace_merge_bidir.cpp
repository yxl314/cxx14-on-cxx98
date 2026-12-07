#include <list>
#include <algorithm>
#include <cstdio>
int main()
{
	std::list<int> l;
	l.push_back(0); l.push_back(1); l.push_back(2); l.push_back(3);
	std::list<int>::iterator mid = l.begin(); ++mid; ++mid;
	std::inplace_merge(l.begin(), mid, l.end());
	for (std::list<int>::iterator it = l.begin(); it != l.end(); ++it) std::printf("%d ", *it);
	std::printf("\n");
	return 0;
}
