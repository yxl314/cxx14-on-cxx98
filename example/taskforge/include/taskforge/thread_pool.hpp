#ifndef TASKFORGE_THREAD_POOL_HPP
#define TASKFORGE_THREAD_POOL_HPP

#include "taskforge/task.hpp"

namespace taskforge {

enum TaskPriority {
  kPriorityLow = 0,
  kPriorityNormal = 100,
  kPriorityHigh = 200
};

template <class Result>
struct TaskRunner {
  cxx14::shared_ptr<cxx14::packaged_task<Result()> > task;
  typedef void result_type;

  explicit TaskRunner(cxx14::shared_ptr<cxx14::packaged_task<Result()> > t)
      : task(t) {}
  void operator()() const { (*task)(); }
};

class ThreadPool {
 public:
  explicit ThreadPool(size_t workers, size_t capacity = 0);
  ~ThreadPool();

  template <class Fn>
  cxx14::future<typename Fn::result_type> submit(
      int priority, Fn fn, TaskHandle* handle = NULL) {
    typedef typename Fn::result_type Result;
    cxx14::shared_ptr<cxx14::packaged_task<Result()> > task =
        cxx14::make_shared<cxx14::packaged_task<Result()> >(fn);
    cxx14::future<Result> result = task->get_future();

    cxx14::shared_ptr<TaskState> state =
        handle != NULL ? handle->state() : cxx14::make_shared<TaskState>();

    {
      cxx14::unique_lock<cxx14::mutex> lock(mutex_);
      if (stopping_) {
        rejected_.fetch_add(1);
        throw TaskStopped("taskforge: submit after stop");
      }
      if (capacity_ != 0 && queue_.size() >= capacity_) {
        rejected_.fetch_add(1);
        throw TaskRejected("taskforge: task queue is full");
      }

      QueuedTask item;
      item.priority = priority;
      item.sequence = ++sequence_;
      item.state = state;
      item.work = cxx14::function<void()>(TaskRunner<Result>(task));
      state->id.store(item.sequence);
      queue_.push(item);
      submitted_.fetch_add(1);
    }
    condition_.notify_one();
    return result;
  }

  void stop();
  void wait_idle();

  size_t worker_count() const { return workers_.size(); }
  size_t queue_depth() const;
  TaskStats stats() const;

 private:
  ThreadPool(const ThreadPool&);
  ThreadPool& operator=(const ThreadPool&);

  void worker_loop();

  struct StoppingOrNotEmpty {
    const ThreadPool* self;
    typedef bool result_type;
    explicit StoppingOrNotEmpty(const ThreadPool* s) : self(s) {}
    bool operator()() const { return self->stopping_ || !self->queue_.empty(); }
  };

  struct IdlePredicate {
    const ThreadPool* self;
    typedef bool result_type;
    explicit IdlePredicate(const ThreadPool* s) : self(s) {}
    bool operator()() const {
      return self->queue_.empty() && self->active_ == 0;
    }
  };

  mutable cxx14::mutex mutex_;
  cxx14::condition_variable condition_;
  cxx14::condition_variable idle_condition_;
  cxx14::priority_queue<QueuedTask, cxx14::vector<QueuedTask>,
                        QueuedTaskCompare> queue_;
  cxx14::vector<cxx14::thread> workers_;
  bool stopping_;
  size_t capacity_;
  size_t active_;
  cxx14::uint64_t sequence_;

  cxx14::atomic<cxx14::uint64_t> submitted_;
  cxx14::atomic<cxx14::uint64_t> completed_;
  cxx14::atomic<cxx14::uint64_t> cancelled_;
  cxx14::atomic<cxx14::uint64_t> failed_;
  cxx14::atomic<cxx14::uint64_t> rejected_;
};

}  // namespace taskforge

#endif  // TASKFORGE_THREAD_POOL_HPP
