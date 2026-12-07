/* L-7 最小复现抽取：与 tests/unit/algorithm/edge_cases_test.cpp:464 同构 ——
 * hay/nee 只初始化前缀，然后调用 cxx14::search/find_end（合法用法；
 * 算法不得读取 [last,end)）。gcc11 -O2 复现 -Wmaybe-uninitialized 用。 */
#include <cxx14/algorithm/algorithm.hpp>
bool SameAbs(int a, int b) { return (a < 0 ? -a : a) == (b < 0 ? -b : b); }
int main()
{
	int total = 0;
	for (int hn = 0; hn <= 6; ++hn)
	{
		for (int nn = 0; nn <= 3; ++nn)
		{
			int hay[8];
			int nee[4];
			for (int i = 0; i < hn; ++i) hay[i] = i % 2;
			for (int i = 0; i < nn; ++i) nee[i] = 0;
			total += (int)(cxx14::search(hay, hay + hn, nee, nee + nn) - hay);
			total += (int)(cxx14::search(hay, hay + hn, nee, nee + nn, SameAbs()) - hay);
			total += (int)(cxx14::find_end(hay, hay + hn, nee, nee + nn) - hay);
			total += (int)(cxx14::find_end(hay, hay + hn, nee, nee + nn, SameAbs()) - hay);
		}
	}
	return total >= 0 ? 0 : 1;
}
