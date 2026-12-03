// 32-bit public API smoke: vector/deque/map/unordered_map.
#include <cxx14/container/container.hpp>

int main()
{
	cxx14::vector<int> v;
	v.push_back(1);
	v.push_back(2);
	v.push_back(3);
	if (v.size() != 3 || v[0] != 1 || v.back() != 3)
		return 1;
	v.erase(v.begin());
	if (v.size() != 2 || v.front() != 2)
		return 2;

	cxx14::deque<int> d;
	d.push_back(2);
	d.push_front(1);
	if (d.size() != 2 || d.front() != 1 || d.back() != 2)
		return 3;
	d.pop_front();
	if (d.size() != 1 || d.front() != 2)
		return 4;

	cxx14::map<int, int> m;
	m[1] = 10;
	m.insert(cxx14::make_pair(2, 20));
	cxx14::map<int, int>::iterator mi = m.find(2);
	if (mi == m.end() || mi->second != 20 || m[1] != 10)
		return 5;
	m.erase(1);
	if (m.find(1) != m.end() || m.size() != 1)
		return 6;

	cxx14::unordered_map<int, int> um;
	um[5] = 50;
	um.insert(cxx14::make_pair(6, 60));
	cxx14::unordered_map<int, int>::iterator ui = um.find(5);
	if (ui == um.end() || ui->second != 50 || um.find(6) == um.end())
		return 7;
	um.erase(5);
	if (um.find(5) != um.end() || um.size() != 1)
		return 8;
	return 0;
}
