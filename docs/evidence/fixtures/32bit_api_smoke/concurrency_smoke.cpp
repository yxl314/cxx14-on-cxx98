// 32-bit public API smoke: thread + mutex + condition_variable.
#include <cxx14/concurrency/concurrency.hpp>

static cxx14::atomic<int> counter(0);
static cxx14::mutex m;
static cxx14::condition_variable cv;
static bool ready = false;

static void worker()
{
	for (int i = 0; i < 1000; ++i)
		counter.fetch_add(1);
	{
		cxx14::unique_lock<cxx14::mutex> lock(m);
		ready = true;
	}
	cv.notify_one();
}

int main()
{
	cxx14::thread t(worker);
	{
		cxx14::unique_lock<cxx14::mutex> lock(m);
		while (!ready)
			cv.wait(lock);
	}
	t.join();
	if (counter.load() != 1000)
		return 1;
	if (t.joinable())
		return 2;
	{
		cxx14::unique_lock<cxx14::mutex> lock(m);
		if (!lock.owns_lock())
			return 3;
	}
	return 0;
}
