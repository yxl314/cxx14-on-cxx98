#include "taskforge/alert.hpp"
#include "taskforge/metrics.hpp"
#include "taskforge/pipeline.hpp"
#include "taskforge/registry.hpp"
#include "taskforge/scheduler.hpp"
#include "taskforge/thread_pool.hpp"

#include <iostream>

namespace {

using namespace taskforge;

int g_failures = 0;

#define CHECK(expr)                                                          \
  do {                                                                       \
    if (!(expr)) {                                                           \
      std::cerr << "CHECK failed: " #expr << " at " << __FILE__ << ":"       \
                << __LINE__ << std::endl;                                    \
      ++g_failures;                                                          \
    }                                                                        \
  } while (0)

const MetricValue* find_metric(const MetricsSnapshot& snapshot,
                               const cxx14::string& name) {
  for (MetricsSnapshot::const_iterator it = snapshot.begin();
       it != snapshot.end(); ++it) {
    if (it->name == name) {
      return &(*it);
    }
  }
  return NULL;
}

struct CountTask {
  cxx14::atomic<int>* count;
  typedef void result_type;
  explicit CountTask(cxx14::atomic<int>* c) : count(c) {}
  void operator()() const { count->fetch_add(1); }
};

struct GateTask {
  cxx14::promise<void>* started;
  cxx14::shared_future<void>* gate;
  typedef void result_type;
  GateTask(cxx14::promise<void>* s, cxx14::shared_future<void>* g)
      : started(s), gate(g) {}
  void operator()() const {
    started->set_value();
    gate->wait();
  }
};

struct PushOrderTask {
  cxx14::mutex* mutex;
  cxx14::vector<int>* order;
  int value;
  typedef void result_type;
  PushOrderTask(cxx14::mutex* m, cxx14::vector<int>* o, int v)
      : mutex(m), order(o), value(v) {}
  void operator()() const {
    cxx14::unique_lock<cxx14::mutex> lock(*mutex);
    order->push_back(value);
  }
};

struct NoopTask {
  typedef void result_type;
  void operator()() const {}
};

struct CancelTask {
  typedef void result_type;
  void operator()() const {}
};

struct SetIntTask {
  cxx14::promise<int>* promise;
  int value;
  typedef void result_type;
  SetIntTask(cxx14::promise<int>* p, int v) : promise(p), value(v) {}
  void operator()() const { promise->set_value(value); }
};

struct SetVoidTask {
  cxx14::promise<void>* promise;
  typedef void result_type;
  explicit SetVoidTask(cxx14::promise<void>* p) : promise(p) {}
  void operator()() const { promise->set_value(); }
};

struct CounterThread {
  Counter* counter;
  typedef void result_type;
  explicit CounterThread(Counter* c) : counter(c) {}
  void operator()() const {
    for (int i = 0; i < 1000; ++i) {
      counter->inc();
    }
  }
};

struct AlertHandlerFunctor {
  int* calls;
  typedef void result_type;
  explicit AlertHandlerFunctor(int* c) : calls(c) {}
  void operator()(const AlertEvent&) const { ++(*calls); }
};

struct OneFactory {
  typedef cxx14::shared_ptr<int> result_type;
  cxx14::shared_ptr<int> operator()() const {
    return cxx14::make_shared<int>(1);
  }
};

struct IncrementStage {
  typedef void result_type;
  void operator()(int& value) const { ++value; }
};

struct DoubleStage {
  typedef void result_type;
  void operator()(int& value) const { value *= 2; }
};

struct TestPlugin {
  virtual ~TestPlugin() {}
  virtual int value() const = 0;
};

struct SevenPlugin : public TestPlugin {
  virtual int value() const { return 7; }
};

void test_thread_pool_runs_all() {
  ThreadPool pool(4, 256);
  cxx14::atomic<int> count(0);
  cxx14::vector<cxx14::shared_future<void> > futures;
  futures.reserve(100);
  for (int i = 0; i < 100; ++i) {
    futures.push_back(pool.submit(kPriorityNormal, CountTask(&count)).share());
  }
  for (size_t i = 0; i < futures.size(); ++i) {
    futures[i].get();
  }
  pool.wait_idle();
  CHECK(count.load() == 100);
  const TaskStats stats = pool.stats();
  CHECK(stats.submitted == 100);
  CHECK(stats.completed == 100);
  CHECK(stats.failed == 0);
  pool.stop();
}

void test_thread_pool_priority() {
  ThreadPool pool(1, 64);
  cxx14::promise<void> started;
  cxx14::promise<void> release;
  cxx14::shared_future<void> gate = release.get_future().share();
  cxx14::future<void> started_future = started.get_future();

  cxx14::future<void> blocker =
      pool.submit(kPriorityNormal, GateTask(&started, &gate));
  started_future.wait();

  cxx14::mutex order_mutex;
  cxx14::vector<int> order;
  cxx14::future<void> low =
      pool.submit(10, PushOrderTask(&order_mutex, &order, 1));
  cxx14::future<void> high =
      pool.submit(100, PushOrderTask(&order_mutex, &order, 2));

  release.set_value();
  blocker.get();
  low.get();
  high.get();
  pool.wait_idle();

  CHECK(order.size() == 2);
  if (order.size() == 2) {
    CHECK(order[0] == 2);
    CHECK(order[1] == 1);
  }
  pool.stop();
}

void test_thread_pool_cancel_before_start() {
  ThreadPool pool(1, 64);
  cxx14::promise<void> started;
  cxx14::promise<void> release;
  cxx14::shared_future<void> gate = release.get_future().share();
  cxx14::future<void> started_future = started.get_future();

  cxx14::future<void> blocker =
      pool.submit(kPriorityNormal, GateTask(&started, &gate));
  started_future.wait();

  TaskHandle handle;
  cxx14::future<void> cancelled =
      pool.submit(kPriorityNormal, CancelTask(), &handle);
  handle.cancel();
  release.set_value();
  blocker.get();
  cancelled.wait_for(cxx14::chrono::milliseconds(100));
  pool.wait_idle();

  const TaskStats stats = pool.stats();
  CHECK(handle.cancelled());
  CHECK(stats.cancelled == 1);
  CHECK(stats.completed == 1);
  pool.stop();
}

void test_thread_pool_rejects_when_full() {
  ThreadPool pool(1, 1);
  cxx14::promise<void> started;
  cxx14::promise<void> release;
  cxx14::shared_future<void> gate = release.get_future().share();
  cxx14::future<void> started_future = started.get_future();

  cxx14::future<void> blocker =
      pool.submit(kPriorityNormal, GateTask(&started, &gate));
  started_future.wait();

  cxx14::future<void> filler = pool.submit(kPriorityNormal, NoopTask());
  bool rejected = false;
  try {
    cxx14::future<void> extra = pool.submit(kPriorityNormal, NoopTask());
    extra.get();
  } catch (const TaskRejected&) {
    rejected = true;
  } catch (const cxx14::system_error&) {
    rejected = true;
  }

  release.set_value();
  blocker.get();
  filler.get();
  pool.wait_idle();
  CHECK(rejected);
  CHECK(pool.stats().rejected == 1);
  pool.stop();
}

void test_scheduler_runs_and_cancels() {
  ThreadPool pool(2, 128);
  Scheduler scheduler(pool);

  cxx14::promise<int> fired;
  cxx14::future<int> fire_future = fired.get_future();
  scheduler.schedule_after(cxx14::chrono::milliseconds(10),
                           SetIntTask(&fired, 7));
  const cxx14::future_status status =
      fire_future.wait_for(cxx14::chrono::seconds(2));
  CHECK(status == cxx14::future_status::ready);
  if (status == cxx14::future_status::ready) {
    CHECK(fire_future.get() == 7);
  }

  cxx14::promise<void> cancelled;
  cxx14::future<void> cancelled_future = cancelled.get_future();
  TimerHandle timer = scheduler.schedule_after(
      cxx14::chrono::milliseconds(50), SetVoidTask(&cancelled));
  timer.cancel();
  CHECK(cancelled_future.wait_for(cxx14::chrono::milliseconds(150)) ==
        cxx14::future_status::timeout);

  scheduler.stop();
  pool.stop();
}

void test_metrics_thread_safe() {
  MetricsRegistry registry;
  Counter counter = registry.counter("requests");
  Gauge gauge = registry.gauge("inflight");
  gauge.set(3);

  cxx14::vector<cxx14::thread> threads;
  for (int t = 0; t < 4; ++t) {
    threads.emplace_back(CounterThread(&counter));
  }
  for (size_t i = 0; i < threads.size(); ++i) {
    threads[i].join();
  }

  CHECK(counter.value() == 4000);
  const MetricsSnapshot snapshot = registry.snapshot();
  const MetricValue* requests = find_metric(snapshot, "requests");
  const MetricValue* inflight = find_metric(snapshot, "inflight");
  CHECK(requests != NULL);
  CHECK(inflight != NULL);
  if (requests != NULL) {
    CHECK(requests->value == 4000);
  }
  if (inflight != NULL) {
    CHECK(inflight->value == 3);
  }
}

void test_alert_threshold_and_cooldown() {
  MetricsRegistry registry;
  Counter high_risk = registry.counter("high_risk");
  AlertManager alerts;
  int handler_calls = 0;
  alerts.set_handler(AlertHandlerFunctor(&handler_calls));

  AlertRule rule;
  rule.name = "high-risk";
  rule.metric = "high_risk";
  rule.compare = kAlertGreater;
  rule.threshold = 0;
  rule.cooldown = cxx14::chrono::hours(1);
  rule.message = "high risk detected";
  alerts.add_rule(rule);

  high_risk.inc();
  cxx14::vector<AlertEvent> first = alerts.evaluate(registry.snapshot());
  CHECK(first.size() == 1);
  CHECK(handler_calls == 1);

  cxx14::vector<AlertEvent> second = alerts.evaluate(registry.snapshot());
  CHECK(second.size() == 0);
  CHECK(handler_calls == 1);
  CHECK(alerts.events().size() == 1);
}

void test_registry_and_pipeline() {
  PluginRegistry<int> values;
  values.add("one", OneFactory());
  cxx14::shared_ptr<int> one = values.create("one");
  CHECK(one != NULL && *one == 1);
  CHECK(values.has("one"));
  CHECK(!values.has("missing"));

  Pipeline<int> pipeline;
  pipeline.add_stage("inc", IncrementStage());
  pipeline.add_stage("double", DoubleStage());
  int value = 3;
  pipeline.run(value);
  CHECK(value == 8);
  CHECK(pipeline.size() == 2);
}

void test_registry_typeindex() {
  PluginRegistry<TestPlugin> registry;
  registry.add_type<SevenPlugin>("seven");
  cxx14::shared_ptr<TestPlugin> plugin = registry.create("seven");
  CHECK(plugin->value() == 7);

  bool duplicate_rejected = false;
  try {
    registry.add_type<SevenPlugin>("seven-again");
  } catch (const cxx14::invalid_argument&) {
    duplicate_rejected = true;
  }
  CHECK(duplicate_rejected);
}

}  // namespace

int main() {
  test_thread_pool_runs_all();
  test_thread_pool_priority();
  test_thread_pool_cancel_before_start();
  test_thread_pool_rejects_when_full();
  test_scheduler_runs_and_cancels();
  test_metrics_thread_safe();
  test_alert_threshold_and_cooldown();
  test_registry_and_pipeline();
  test_registry_typeindex();

  if (g_failures != 0) {
    std::cerr << "taskforge tests: " << g_failures << " failure(s)"
              << std::endl;
    return 1;
  }
  std::cout << "taskforge tests: PASS" << std::endl;
  return 0;
}
