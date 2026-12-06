#include "taskforge/scheduler.hpp"
#include "taskforge/task_graph.hpp"
#include "taskforge/thread_pool.hpp"
#include "test_support.hpp"

namespace {

using namespace taskforge;

struct IncrementTask {
  cxx14::atomic<int>* count;
  typedef void result_type;
  explicit IncrementTask(cxx14::atomic<int>* c) : count(c) {}
  void operator()() const { count->fetch_add(1); }
};

struct ThrowIntTask {
  typedef int result_type;
  int operator()() const { throw cxx14::runtime_error("expected failure"); }
};

struct SetVoidTask {
  cxx14::promise<void>* promise;
  typedef void result_type;
  explicit SetVoidTask(cxx14::promise<void>* p) : promise(p) {}
  void operator()() const { promise->set_value(); }
};

struct AppendDagNodeTask {
  cxx14::atomic<int>* executed;
  typedef void result_type;
  explicit AppendDagNodeTask(cxx14::atomic<int>* e) : executed(e) {}
  void operator()() const { executed->fetch_add(1); }
};

void test_thread_pool_stress() {
  ThreadPool pool(8, 10000);
  cxx14::atomic<int> count(0);
  cxx14::vector<cxx14::shared_future<void> > futures;
  futures.reserve(5000);
  for (int i = 0; i < 5000; ++i) {
    futures.push_back(pool.submit(kPriorityNormal, IncrementTask(&count)).share());
  }
  for (size_t i = 0; i < futures.size(); ++i) {
    futures[i].get();
  }
  pool.wait_idle();
  TEST_CHECK(count.load() == 5000);
  const TaskStats stats = pool.stats();
  TEST_CHECK(stats.submitted == 5000);
  TEST_CHECK(stats.completed == 5000);
  TEST_CHECK(stats.failed == 0);
  pool.stop();
}

void test_future_exception() {
  ThreadPool pool(2, 64);
  cxx14::future<int> future =
      pool.submit(kPriorityNormal, ThrowIntTask());
  bool caught = false;
  try {
    (void)future.get();
  } catch (const cxx14::runtime_error&) {
    caught = true;
  }
  TEST_CHECK(caught);
  pool.stop();
}

void test_scheduler_timeout_cancel() {
  ThreadPool pool(2, 64);
  Scheduler scheduler(pool);
  cxx14::promise<void> never;
  cxx14::future<void> future = never.get_future();
  TimerHandle timer = scheduler.schedule_after(
      cxx14::chrono::milliseconds(500), SetVoidTask(&never));
  timer.cancel();
  TEST_CHECK(future.wait_for(cxx14::chrono::milliseconds(300)) ==
             cxx14::future_status::timeout);
  scheduler.stop();
  pool.stop();
}

void test_dag_chain_stress() {
  ThreadPool pool(8, 2048);
  TaskGraph graph;
  cxx14::atomic<int> executed(0);
  DagNodeId previous = 0;
  for (int i = 0; i < 100; ++i) {
    DagNodeId node = graph.add_node(
        cxx14::string("node-") + taskforge::to_string(i),
        AppendDagNodeTask(&executed));
    if (i > 0) {
      graph.add_dependency(previous, node);
    }
    previous = node;
  }
  DagScheduler scheduler(pool);
  DagResult result = scheduler.run(graph);
  TEST_CHECK(result.success);
  TEST_CHECK(result.execution_order.size() == 100);
  TEST_CHECK(executed.load() == 100);
  pool.stop();
}

}  // namespace

int main() {
  test_thread_pool_stress();
  test_future_exception();
  test_scheduler_timeout_cancel();
  test_dag_chain_stress();
  return testsupport::finish("test_stress");
}
