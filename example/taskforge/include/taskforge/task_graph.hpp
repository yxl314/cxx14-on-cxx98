#ifndef TASKFORGE_TASK_GRAPH_HPP
#define TASKFORGE_TASK_GRAPH_HPP

#include "taskforge/thread_pool.hpp"

namespace taskforge {

typedef size_t DagNodeId;

struct DagNode {
  DagNodeId id;
  cxx14::string name;
  int priority;
  cxx14::function<void()> work;
  cxx14::vector<DagNodeId> dependencies;

  DagNode() : id(0), priority(kPriorityNormal) {}
};

class TaskGraph {
 public:
  TaskGraph() {}

  DagNodeId add_node(const cxx14::string& name,
                     cxx14::function<void()> work,
                     int priority = kPriorityNormal) {
    DagNode node;
    node.id = nodes_.size();
    node.name = name;
    node.priority = priority;
    node.work = work;
    nodes_.push_back(node);
    return node.id;
  }

  void add_dependency(DagNodeId before, DagNodeId after) {
    if (before >= nodes_.size() || after >= nodes_.size()) {
      throw cxx14::out_of_range("taskforge: DAG node id out of range");
    }
    if (before == after) {
      throw cxx14::invalid_argument("taskforge: DAG self dependency");
    }
    cxx14::vector<DagNodeId>& deps = nodes_[after].dependencies;
    for (size_t i = 0; i < deps.size(); ++i) {
      if (deps[i] == before) {
        return;
      }
    }
    deps.push_back(before);
  }

  size_t node_count() const { return nodes_.size(); }
  const DagNode& node(DagNodeId id) const { return nodes_[id]; }
  const cxx14::vector<DagNode>& nodes() const { return nodes_; }

  void validate() const;

 private:
  TaskGraph(const TaskGraph&);
  TaskGraph& operator=(const TaskGraph&);

  cxx14::vector<DagNode> nodes_;
};

struct DagResult {
  bool success;
  bool cancelled;
  cxx14::vector<cxx14::string> execution_order;
  cxx14::vector<cxx14::string> failed_nodes;
  cxx14::vector<cxx14::string> skipped_nodes;

  DagResult() : success(true), cancelled(false) {}
};

class DagScheduler {
 public:
  explicit DagScheduler(ThreadPool& pool) : pool_(pool) {}

  DagResult run(const TaskGraph& graph, TaskHandle* handle = NULL);

 private:
  DagScheduler(const DagScheduler&);
  DagScheduler& operator=(const DagScheduler&);

  ThreadPool& pool_;
};

}  // namespace taskforge

#endif  // TASKFORGE_TASK_GRAPH_HPP
