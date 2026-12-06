#include "taskforge/task_graph.hpp"

#include <algorithm>

namespace taskforge {

void TaskGraph::validate() const {
  const size_t n = nodes_.size();
  cxx14::vector<size_t> indegree(n, 0);
  cxx14::vector<cxx14::vector<DagNodeId> > dependents(n);
  for (size_t i = 0; i < n; ++i) {
    for (size_t d = 0; d < nodes_[i].dependencies.size(); ++d) {
      const DagNodeId dep = nodes_[i].dependencies[d];
      if (dep >= n) {
        throw cxx14::invalid_argument("taskforge: DAG unknown dependency");
      }
      ++indegree[i];
      dependents[dep].push_back(i);
    }
  }

  cxx14::vector<DagNodeId> ready;
  for (size_t i = 0; i < n; ++i) {
    if (indegree[i] == 0) {
      ready.push_back(i);
    }
  }
  size_t visited = 0;
  for (size_t head = 0; head < ready.size(); ++head) {
    const DagNodeId id = ready[head];
    ++visited;
    for (size_t i = 0; i < dependents[id].size(); ++i) {
      const DagNodeId next = dependents[id][i];
      if (--indegree[next] == 0) {
        ready.push_back(next);
      }
    }
  }
  if (visited != n) {
    throw cxx14::invalid_argument("taskforge: DAG contains a cycle");
  }
}

namespace {

struct NodeRuntime {
  size_t remaining;
  bool scheduled;
  bool done;
  bool success;
  bool skipped;

  NodeRuntime()
      : remaining(0), scheduled(false), done(false), success(false),
        skipped(false) {}
};

struct RunState {
  const TaskGraph* graph;
  ThreadPool* pool;
  cxx14::mutex* completion_mutex;
  cxx14::condition_variable* completion_cv;
  cxx14::vector<DagNodeId>* completed;
  cxx14::vector<cxx14::shared_future<void> >* futures;
  size_t* outstanding;
  cxx14::vector<NodeRuntime>* runtime;
  cxx14::vector<cxx14::vector<DagNodeId> >* dependents;
  TaskHandle* handle;
  DagResult* result;

  RunState()
      : graph(NULL), pool(NULL), completion_mutex(NULL), completion_cv(NULL),
        completed(NULL), futures(NULL), outstanding(NULL), runtime(NULL),
        dependents(NULL), handle(NULL), result(NULL) {}
};

struct NodeWorker {
  RunState* state;
  DagNodeId id;
  typedef void result_type;

  NodeWorker(RunState* s, DagNodeId node_id) : state(s), id(node_id) {}

  void operator()() const {
    bool ok = true;
    try {
      state->graph->node(id).work();
    } catch (...) {
      ok = false;
    }
    {
      cxx14::unique_lock<cxx14::mutex> lock(*state->completion_mutex);
      (*state->runtime)[id].done = true;
      (*state->runtime)[id].success = ok;
      --(*state->outstanding);
      state->completed->push_back(id);
    }
    state->completion_cv->notify_one();
  }
};

struct ScheduleNode {
  RunState* state;
  typedef bool result_type;

  explicit ScheduleNode(RunState* s) : state(s) {}

  bool operator()(DagNodeId id) const {
    if ((*state->runtime)[id].scheduled || (*state->runtime)[id].done ||
        (*state->runtime)[id].skipped) {
      return false;
    }
    if (state->handle != NULL && state->handle->cancelled()) {
      return false;
    }
    {
      cxx14::unique_lock<cxx14::mutex> lock(*state->completion_mutex);
      (*state->runtime)[id].scheduled = true;
      ++(*state->outstanding);
    }
    try {
      state->futures->push_back(
          state->pool->submit(state->graph->node(id).priority,
                              NodeWorker(state, id))
              .share());
      return true;
    } catch (...) {
      {
        cxx14::unique_lock<cxx14::mutex> lock(*state->completion_mutex);
        (*state->runtime)[id].scheduled = false;
        (*state->runtime)[id].done = true;
        (*state->runtime)[id].success = false;
        --(*state->outstanding);
        state->completed->push_back(id);
      }
      state->completion_cv->notify_one();
      return false;
    }
  }
};

struct SkipSubtree {
  RunState* state;
  typedef void result_type;

  explicit SkipSubtree(RunState* s) : state(s) {}

  void operator()(DagNodeId id) const {
    if ((*state->runtime)[id].done || (*state->runtime)[id].skipped) {
      return;
    }
    (*state->runtime)[id].skipped = true;
    state->result->skipped_nodes.push_back(state->graph->node(id).name);
    const cxx14::vector<DagNodeId>& children = (*state->dependents)[id];
    for (size_t i = 0; i < children.size(); ++i) {
      (*this)(children[i]);
    }
  }
};

}  // namespace

DagResult DagScheduler::run(const TaskGraph& graph, TaskHandle* handle) {
  graph.validate();
  DagResult result;
  const size_t n = graph.node_count();
  if (n == 0) {
    return result;
  }

  cxx14::vector<NodeRuntime> runtime(n);
  cxx14::vector<cxx14::vector<DagNodeId> > dependents(n);
  for (size_t i = 0; i < n; ++i) {
    const DagNode& node = graph.node(i);
    runtime[i].remaining = node.dependencies.size();
    for (size_t d = 0; d < node.dependencies.size(); ++d) {
      dependents[node.dependencies[d]].push_back(i);
    }
  }

  cxx14::mutex completion_mutex;
  cxx14::condition_variable completion_cv;
  cxx14::vector<DagNodeId> completed;
  cxx14::vector<cxx14::shared_future<void> > futures;
  size_t outstanding = 0;

  RunState state;
  state.graph = &graph;
  state.pool = &pool_;
  state.completion_mutex = &completion_mutex;
  state.completion_cv = &completion_cv;
  state.completed = &completed;
  state.futures = &futures;
  state.outstanding = &outstanding;
  state.runtime = &runtime;
  state.dependents = &dependents;
  state.handle = handle;
  state.result = &result;

  ScheduleNode schedule(&state);
  SkipSubtree skip_subtree(&state);

  for (size_t i = 0; i < n; ++i) {
    if (runtime[i].remaining == 0) {
      schedule(i);
    }
  }

  bool cancelled = false;
  while (true) {
    if (handle != NULL && handle->cancelled()) {
      cancelled = true;
      break;
    }
    cxx14::vector<DagNodeId> ready;
    {
      cxx14::unique_lock<cxx14::mutex> lock(completion_mutex);
      while (completed.empty()) {
        if (handle != NULL && handle->cancelled()) {
          cancelled = true;
          break;
        }
        if (outstanding == 0) {
          break;
        }
        completion_cv.wait_for(lock, cxx14::chrono::milliseconds(5));
      }
      ready.swap(completed);
    }

    if (cancelled) {
      break;
    }
    if (ready.empty() && outstanding == 0) {
      break;
    }

    cxx14::vector<DagNodeId> candidates;
    {
      cxx14::unique_lock<cxx14::mutex> lock(completion_mutex);
      for (size_t i = 0; i < ready.size(); ++i) {
        const DagNodeId id = ready[i];
        result.execution_order.push_back(graph.node(id).name);
        if (runtime[id].success) {
          for (size_t d = 0; d < dependents[id].size(); ++d) {
            const DagNodeId child = dependents[id][d];
            if (runtime[child].remaining > 0) {
              --runtime[child].remaining;
            }
            if (runtime[child].remaining == 0 && !runtime[child].skipped) {
              candidates.push_back(child);
            }
          }
        } else {
          result.success = false;
          result.failed_nodes.push_back(graph.node(id).name);
          for (size_t d = 0; d < dependents[id].size(); ++d) {
            skip_subtree(dependents[id][d]);
          }
        }
      }
    }

    if (cancelled) {
      break;
    }

    for (size_t i = 0; i < candidates.size(); ++i) {
      schedule(candidates[i]);
    }
  }

  if (cancelled) {
    result.cancelled = true;
    result.success = false;
  }

  {
    cxx14::unique_lock<cxx14::mutex> lock(completion_mutex);
    while (outstanding != 0) {
      completion_cv.wait_for(lock, cxx14::chrono::milliseconds(5));
    }
  }

  for (size_t i = 0; i < futures.size(); ++i) {
    try {
      futures[i].get();
    } catch (...) {
    }
  }

  if (cancelled) {
    for (size_t i = 0; i < n; ++i) {
      if (!runtime[i].done && !runtime[i].skipped) {
        skip_subtree(i);
      }
    }
  }
  return result;
}

}  // namespace taskforge
