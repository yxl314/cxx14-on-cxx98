#include "taskforge/config_store.hpp"
#include "taskforge/resource_pool.hpp"
#include "taskforge/time_series.hpp"
#include "test_support.hpp"

namespace {

using namespace taskforge;

struct Buffer {
  int value;
  Buffer() : value(0) {}
};

void test_resource_pool_reuse() {
  cxx14::shared_ptr<ResourcePool<Buffer> > pool =
      ResourcePool<Buffer>::create(2);
  cxx14::shared_ptr<Buffer> first = pool->acquire();
  cxx14::shared_ptr<Buffer> second = pool->acquire();
  TEST_CHECK(first != NULL && second != NULL);
  TEST_CHECK(first.get() != second.get());
  TEST_CHECK(pool->created_count() == 2);
  TEST_CHECK(pool->free_count() == 0);

  Buffer* first_raw = first.get();
  first.reset();
  TEST_CHECK(pool->free_count() == 1);
  cxx14::shared_ptr<Buffer> reused = pool->acquire();
  TEST_CHECK(reused.get() == first_raw);
  TEST_CHECK(pool->created_count() == 2);

  reused.reset();
  second.reset();
  TEST_CHECK(pool->free_count() == 2);
}

void test_resource_pool_weak_lifetime() {
  cxx14::shared_ptr<ResourcePool<Buffer> > pool =
      ResourcePool<Buffer>::create(1);
  cxx14::shared_ptr<Buffer> lease = pool->acquire();
  cxx14::weak_ptr<ResourcePool<Buffer> > weak_pool = pool;
  pool.reset();
  TEST_CHECK(weak_pool.expired());
  TEST_CHECK(lease != NULL);
  lease.reset();
}

void test_weak_cache() {
  WeakCache<cxx14::string, Buffer> cache;
  cxx14::shared_ptr<Buffer> value = cxx14::make_shared<Buffer>();
  value->value = 42;
  cache.put("x", value);
  cxx14::shared_ptr<Buffer> hit = cache.get("x");
  TEST_CHECK(hit != NULL && hit->value == 42);
  TEST_CHECK(cache.size() == 1);

  value.reset();
  hit.reset();
  TEST_CHECK(cache.get("x") == NULL);
  TEST_CHECK(cache.size() == 0);
}

void test_time_series_window_and_percentile() {
  const cxx14::chrono::steady_clock::time_point t0 =
      cxx14::chrono::steady_clock::time_point() +
      cxx14::chrono::seconds(10);
  TimeSeries series(8, cxx14::chrono::milliseconds(1000));
  series.add(t0, 1.0);
  series.add(t0 + cxx14::chrono::milliseconds(100), 2.0);
  series.add(t0 + cxx14::chrono::milliseconds(200), 3.0);
  TEST_CHECK(series.size() == 3);
  TEST_CHECK(series.sum() == 6.0);
  TEST_CHECK(series.average() == 2.0);
  TEST_CHECK(series.percentile(0.5) == 2.0);
  TEST_CHECK(series.percentile(0.0) == 1.0);
  TEST_CHECK(series.percentile(1.0) == 3.0);

  series.add(t0 + cxx14::chrono::milliseconds(2000), 9.0);
  TEST_CHECK(series.size() == 1);
  TEST_CHECK(series.sum() == 9.0);
  series.clear();
  TEST_CHECK(series.empty());
}

void test_time_series_capacity() {
  const cxx14::chrono::steady_clock::time_point t0 =
      cxx14::chrono::steady_clock::time_point() +
      cxx14::chrono::seconds(30);
  TimeSeries series(3, cxx14::chrono::seconds(60));
  for (int i = 0; i < 10; ++i) {
    series.add(t0 + cxx14::chrono::milliseconds(i),
               static_cast<double>(i));
  }
  TEST_CHECK(series.size() == 3);
  TEST_CHECK(series.sum() == 7.0 + 8.0 + 9.0);
}

void test_sliding_window_counter() {
  const cxx14::chrono::steady_clock::time_point t0 =
      cxx14::chrono::steady_clock::time_point() +
      cxx14::chrono::seconds(40);
  SlidingWindowCounter counter(cxx14::chrono::milliseconds(1000));
  TEST_CHECK(counter.allow(t0, 2));
  TEST_CHECK(counter.allow(t0 + cxx14::chrono::milliseconds(10), 2));
  TEST_CHECK(!counter.allow(t0 + cxx14::chrono::milliseconds(20), 2));
  TEST_CHECK(counter.count(t0 + cxx14::chrono::milliseconds(20)) == 2);
  TEST_CHECK(counter.count(t0 + cxx14::chrono::seconds(2)) == 0);
  counter.clear();
  TEST_CHECK(counter.count(t0) == 0);
}

class CountingObserver : public IConfigObserver {
 public:
  explicit CountingObserver(ConfigStore* store)
      : store_(store), calls(0) {}

  virtual void on_config_changed(
      const cxx14::map<cxx14::string, cxx14::string>& values) {
    ++calls;
    cxx14::map<cxx14::string, cxx14::string>::const_iterator it =
        values.find("mode");
    if (it != values.end()) {
      last_mode = it->second;
    }
    cxx14::string value;
    if (store_ != NULL) {
      store_->get("mode", value);
    }
  }

  ConfigStore* store_;
  int calls;
  cxx14::string last_mode;
};

void test_config_store() {
  ConfigStore store;
  ConfigStore::Values defaults;
  defaults["workers"] = "4";
  defaults["mode"] = "normal";
  store.initialize(defaults);

  ConfigStore::Values other;
  other["workers"] = "999";
  store.initialize(other);

  cxx14::string value;
  TEST_CHECK(store.get("workers", value) && value == "4");
  TEST_CHECK(!store.get("missing", value));

  cxx14::shared_ptr<CountingObserver> observer =
      cxx14::make_shared<CountingObserver>(&store);
  store.subscribe(observer);
  store.set("mode", "safe");
  TEST_CHECK(observer->calls == 1);
  TEST_CHECK(observer->last_mode == "safe");
  TEST_CHECK(store.observer_count() == 1);

  cxx14::weak_ptr<CountingObserver> weak_observer = observer;
  observer.reset();
  TEST_CHECK(weak_observer.expired());
  store.set("mode", "fast");
  TEST_CHECK(store.observer_count() == 0);
}

struct ConfigReader {
  ConfigStore* store;
  cxx14::atomic<int>* reads;
  typedef void result_type;
  ConfigReader(ConfigStore* s, cxx14::atomic<int>* r) : store(s), reads(r) {}
  void operator()() const {
    cxx14::string value;
    for (int j = 0; j < 1000; ++j) {
      if (store->get("key", value)) {
        reads->fetch_add(1);
      }
    }
  }
};

struct ConfigWriter {
  ConfigStore* store;
  typedef void result_type;
  explicit ConfigWriter(ConfigStore* s) : store(s) {}
  void operator()() const {
    for (int i = 0; i < 1000; ++i) {
      store->set("key", taskforge::to_string(i));
    }
  }
};

void test_config_store_concurrent_readers() {
  ConfigStore store;
  ConfigStore::Values defaults;
  defaults["key"] = "0";
  store.initialize(defaults);
  cxx14::atomic<int> reads(0);
  cxx14::vector<cxx14::thread> threads;
  for (int i = 0; i < 4; ++i) {
    threads.emplace_back(ConfigReader(&store, &reads));
  }
  cxx14::thread writer((ConfigWriter(&store)));
  for (size_t i = 0; i < threads.size(); ++i) {
    threads[i].join();
  }
  writer.join();
  TEST_CHECK(reads.load() == 4000);
}

}  // namespace

int main() {
  test_resource_pool_reuse();
  test_resource_pool_weak_lifetime();
  test_weak_cache();
  test_time_series_window_and_percentile();
  test_time_series_capacity();
  test_sliding_window_counter();
  test_config_store();
  test_config_store_concurrent_readers();
  return testsupport::finish("test_lifetime_time_config");
}
