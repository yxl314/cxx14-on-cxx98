// 32-bit public API smoke: shared_ptr/make_shared/weak_ptr.
#include <cxx14/smart_ptr/smart_ptr.hpp>

struct Tracked
{
	static int alive;
	Tracked() { ++alive; }
	~Tracked() { --alive; }
};
int Tracked::alive = 0;

int main()
{
	{
		cxx14::shared_ptr<int> p(new int(42));
		if (!p || *p != 42)
			return 1;
		cxx14::shared_ptr<int> q(p);
		if (p.use_count() != 2 || q.use_count() != 2)
			return 2;
		cxx14::weak_ptr<int> w(p);
		if (w.expired())
			return 3;
		cxx14::shared_ptr<int> locked = w.lock();
		if (!locked || *locked != 42 || locked.use_count() != 3)
			return 4;
		q.reset();
		locked.reset();
		if (p.use_count() != 1)
			return 5;
		w.reset();
	}
	{
		cxx14::shared_ptr<Tracked> t = cxx14::make_shared<Tracked>();
		if (!t || Tracked::alive != 1)
			return 6;
	}
	if (Tracked::alive != 0)
		return 7;
	return 0;
}
