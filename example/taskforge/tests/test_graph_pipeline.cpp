#include "taskforge/backpressure_pipeline.hpp"
#include "taskforge/bounded_queue.hpp"
#include "taskforge/task_graph.hpp"
#include "test_support.hpp"

#include <algorithm>

namespace {

using namespace taskforge;

size_t find_order_index(const cxx14::vector<cxx14::string>& values,
                const cxx14::string& target) {
  for (size_t i = 0; i < values.size(); ++i) {
    if (values[i] == target) {
      return i;
    }
  }
  return values.size();
}

struct SumConsumer {
  BoundedQueue<int>* queue;
  cxx14::atomic<int>* sum;
  typedef void result_type;
  SumConsumer(BoundedQueue<int>* q, cxx14::atomic<int>* s)
      : queue(q), sum(s) {}
  void operator()() const {
    int value = 0;
    while (queue->pop(value)) {
      sum->fetch_add(value);
    }
  }
};

struct AppendStringTask {
  cxx14::mutex* mutex;
  cxx14::vector<cxx14::string>* order;
  cxx14::string name;
  typedef void result_type;
  AppendStringTask(cxx14::mutex* m, cxx14::vector<cxx14::string>* o,
                   const cxx14::string& n)
      : mutex(m), order(o), name(n) {}
  void operator()() const {
    cxx14::unique_lock<cxx14::mutex> lock(*mutex);
    order->push_back(name);
  }
};

struct ThrowTask {
  typedef void result_type;
  void operator()() const { throw cxx14::runtime_error("expected"); }
};

struct IncrementAtomicTask {
  cxx14::atomic<int>* value;
  typedef void result_type;
  explicit IncrementAtomicTask(cxx14::atomic<int>* v) : value(v) {}
  void operator()() const { value->fetch_add(1); }
};

struct NoopTask {
  typedef void result_type;
  void operator()() const {}
};

struct BlockingDagTask {
  cxx14::promise<void>* started;
  cxx14::shared_future<void>* gate;
  typedef void result_type;
  BlockingDagTask(cxx14::promise<void>* s, cxx14::shared_future<void>* g)
      : started(s), gate(g) {}
  void operator()() const {
    started->set_value();
    gate->wait();
  }
};

struct RunDagTask {
  DagScheduler* scheduler;
  const TaskGraph* graph;
  TaskHandle* handle;
  DagResult* result;
  typedef void result_type;
  RunDagTask(DagScheduler* s, const TaskGraph* g, TaskHandle* h,
             DagResult* r)
      : scheduler(s), graph(g), handle(h), result(r) {}
  void operator()() const { *result = scheduler->run(*graph, handle); }
};

struct PlusOneStage {
  typedef void result_type;
  void operator()(int& value) const { value += 1; }
};

struct TimesTenStage {
  typedef void result_type;
  void operator()(int& value) const { value *= 10; }
};

struct SinkStage {
  cxx14::mutex* mutex;
  cxx14::vector<int>* results;
  typedef void result_type;
  SinkStage(cxx14::mutex* m, cxx14::vector<int>* r) : mutex(m), results(r) {}
  void operator()(int& value) const {
    cxx14::unique_lock<cxx14::mutex> lock(*mutex);
    results->push_back(value);
  }
};

struct ThrowOnFiveStage {
  typedef void result_type;
  void operator()(int& value) const {
    if (value == 5) {
      throw cxx14::runtime_error("stage failure");
    }
  }
};

struct CountStage {
  cxx14::atomic<int>* count;
  typedef void result_type;
  explicit CountStage(cxx14::atomic<int>* c) : count(c) {}
  void operator()(int&) const { count->fetch_add(1); }
};

void test_bounded_queue_basic() {
  BoundedQueue<int> queue(2);
  TEST_CHECK(queue.capacity() == 2);
  TEST_CHECK(queue.try_push(1));
  TEST_CHECK(queue.try_push(2));
  TEST_CHECK(!queue.try_push(3));
  TEST_CHECK(queue.size() == 2);

  int value = 0;
  TEST_CHECK(!queue.push_for(3, cxx14::chrono::milliseconds(5)));
  TEST_CHECK(queue.pop(value) && value == 1);
  TEST_CHECK(queue.pop(value) && value == 2);
  TEST_CHECK(!queue.try_pop(value));

  TEST_CHECK(queue.push(4));
  queue.close();
  TEST_CHECK(!queue.push(5));
  TEST_CHECK(queue.pop(value) && value == 4);
  TEST_CHECK(!queue.pop(value));
}

void test_bounded_queue_concurrent() {
  BoundedQueue<int> queue(8);
  cxx14::atomic<int> sum(0);
  cxx14::thread consumer(SumConsumer(&queue, &sum));
  for (int i = 0; i < 2000; ++i) {
    TEST_CHECK(queue.push(i));
  }
  queue.close();
  consumer.join();
  TEST_CHECK(sum.load() == 1999 * 2000 / 2);
}

void test_dag_success_order() {
  ThreadPool pool(4, 1024);
  TaskGraph graph;
  cxx14::mutex mutex;
  cxx14::vector<cxx14::string> order;

  DagNodeId a = graph.add_node("A", AppendStringTask(&mutex, &order, "A"));
  DagNodeId b = graph.add_node("B", AppendStringTask(&mutex, &order, "B"));
  DagNodeId c = graph.add_node("C", AppendStringTask(&mutex, &order, "C"));
  DagNodeId d = graph.add_node("D", AppendStringTask(&mutex, &order, "D"));
  graph.add_dependency(a, b);
  graph.add_dependency(a, c);
  graph.add_dependency(b, d);
  graph.add_dependency(c, d);

  DagScheduler scheduler(pool);
  DagResult result = scheduler.run(graph);
  TEST_CHECK(result.success);
  TEST_CHECK(!result.cancelled);
  TEST_CHECK(result.failed_nodes.empty());
  TEST_CHECK(result.skipped_nodes.empty());
  TEST_CHECK(result.execution_order.size() == 4);
  TEST_CHECK(find_order_index(result.execution_order, "A") <
             find_order_index(result.execution_order, "B"));
  TEST_CHECK(find_order_index(result.execution_order, "A") <
             find_order_index(result.execution_order, "C"));
  TEST_CHECK(find_order_index(result.execution_order, "B") <
             find_order_index(result.execution_order, "D"));
  TEST_CHECK(find_order_index(result.execution_order, "C") <
             find_order_index(result.execution_order, "D"));
  TEST_CHECK(order.size() == 4);
  pool.stop();
}

void test_dag_cycle_rejected() {
  TaskGraph graph;
  DagNodeId a = graph.add_node("A", NoopTask());
  DagNodeId b = graph.add_node("B", NoopTask());
  graph.add_dependency(a, b);
  graph.add_dependency(b, a);
  bool rejected = false;
  try {
    graph.validate();
  } catch (const cxx14::invalid_argument&) {
    rejected = true;
  }
  TEST_CHECK(rejected);
}

void test_dag_failure_propagation() {
  ThreadPool pool(3, 256);
  TaskGraph graph;
  cxx14::atomic<int> independent(0);
  DagNodeId fail = graph.add_node("fail", ThrowTask());
  DagNodeId child = graph.add_node("child", NoopTask());
  DagNodeId grandchild = graph.add_node("grandchild", NoopTask());
  graph.add_node("ok", IncrementAtomicTask(&independent));
  graph.add_dependency(fail, child);
  graph.add_dependency(child, grandchild);

  DagScheduler scheduler(pool);
  DagResult result = scheduler.run(graph);
  TEST_CHECK(!result.success);
  TEST_CHECK(result.failed_nodes.size() == 1 &&
             result.failed_nodes[0] == "fail");
  TEST_CHECK(result.skipped_nodes.size() == 2);
  TEST_CHECK(find_order_index(result.skipped_nodes, "child") <
             find_order_index(result.skipped_nodes, "grandchild"));
  TEST_CHECK(result.execution_order.size() == 2);
  TEST_CHECK(independent.load() == 1);
  pool.stop();
}

void test_dag_cancel_before_start() {
  ThreadPool pool(2, 64);
  TaskGraph graph;
  cxx14::atomic<int> runs(0);
  graph.add_node("A", IncrementAtomicTask(&runs));
  graph.add_node("B", IncrementAtomicTask(&runs));
  TaskHandle handle;
  handle.cancel();
  DagScheduler scheduler(pool);
  DagResult result = scheduler.run(graph, &handle);
  TEST_CHECK(result.cancelled);
  TEST_CHECK(!result.success);
  TEST_CHECK(runs.load() == 0);
  pool.stop();
}

void test_dag_cancel_while_running() {
  ThreadPool pool(2, 64);
  TaskGraph graph;
  cxx14::promise<void> started;
  cxx14::promise<void> release;
  cxx14::shared_future<void> gate = release.get_future().share();
  cxx14::future<void> started_future = started.get_future();
  cxx14::atomic<int> independent(0);

  graph.add_node("blocking", BlockingDagTask(&started, &gate));
  graph.add_node("independent", IncrementAtomicTask(&independent));

  TaskHandle handle;
  DagScheduler scheduler(pool);
  DagResult result;
  cxx14::thread runner(RunDagTask(&scheduler, &graph, &handle, &result));
  started_future.wait();
  handle.cancel();
  release.set_value();
  runner.join();
  TEST_CHECK(result.cancelled);
  TEST_CHECK(!result.success);
  TEST_CHECK(independent.load() <= 1);
  pool.stop();
}

void test_backpressure_pipeline() {
  BackpressurePipeline<int> pipeline;
  pipeline.add_stage("plus-one", PlusOneStage(), 2, 2);
  pipeline.add_stage("times-ten", TimesTenStage(), 2, 1);
  cxx14::mutex result_mutex;
  cxx14::vector<int> results;
  pipeline.add_stage("sink", SinkStage(&result_mutex, &results), 2, 1);

  pipeline.start();
  for (int i = 1; i <= 100; ++i) {
    TEST_CHECK(pipeline.push(i));
  }
  pipeline.close();
  pipeline.wait();

  TEST_CHECK(results.size() == 100);
  cxx14::sort(results.begin(), results.end());
  for (size_t i = 0; i < results.size(); ++i) {
    TEST_CHECK(results[i] == static_cast<int>((i + 2) * 10));
  }
  cxx14::vector<StageStats> stats = pipeline.stats();
  TEST_CHECK(stats.size() == 3);
  for (size_t i = 0; i < stats.size(); ++i) {
    TEST_CHECK(stats[i].processed == 100);
    TEST_CHECK(stats[i].errors == 0);
  }
}

void test_backpressure_pipeline_exception() {
  BackpressurePipeline<int> pipeline;
  pipeline.add_stage("throw-on-5", ThrowOnFiveStage(), 2, 1);
  cxx14::atomic<int> received(0);
  pipeline.add_stage("sink", CountStage(&received), 2, 1);
  pipeline.start();
  for (int i = 0; i < 10; ++i) {
    TEST_CHECK(pipeline.push(i));
  }
  pipeline.close();
  pipeline.wait();
  TEST_CHECK(received.load() == 9);
  cxx14::vector<StageStats> stats = pipeline.stats();
  TEST_CHECK(stats.size() == 2);
  TEST_CHECK(stats[0].errors == 1);
}

}  // namespace

int main() {
  test_bounded_queue_basic();
  test_bounded_queue_concurrent();
  test_dag_success_order();
  test_dag_cycle_rejected();
  test_dag_failure_propagation();
  test_dag_cancel_before_start();
  test_dag_cancel_while_running();
  test_backpressure_pipeline();
  test_backpressure_pipeline_exception();
  return testsupport::finish("test_graph_pipeline");
}
