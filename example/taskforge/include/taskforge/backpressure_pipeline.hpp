#ifndef TASKFORGE_BACKPRESSURE_PIPELINE_HPP
#define TASKFORGE_BACKPRESSURE_PIPELINE_HPP

#include "taskforge/bounded_queue.hpp"

namespace taskforge {

struct StageStats {
  cxx14::string name;
  cxx14::uint64_t processed;
  cxx14::uint64_t errors;
  size_t queued;
  size_t capacity;

  StageStats() : processed(0), errors(0), queued(0), capacity(0) {}
};

template <class T>
class BackpressurePipeline {
 public:
  typedef cxx14::function<void(T&)> StageHandler;

  BackpressurePipeline() : started_(false), closed_(false) {}
  ~BackpressurePipeline() {
    try {
      close();
      wait();
    } catch (...) {
    }
  }

  void add_stage(const cxx14::string& name, StageHandler handler,
                 size_t capacity, size_t workers = 1) {
    if (started_) {
      throw cxx14::logic_error("taskforge: cannot add stage after start");
    }
    cxx14::shared_ptr<Stage> stage = cxx14::make_shared<Stage>();
    stage->name = name;
    stage->handler = handler;
    stage->input = cxx14::make_shared<BoundedQueue<T> >(capacity);
    stage->workers = workers == 0 ? 1 : workers;
    stage->active_workers.store(stage->workers);
    stage->processed.store(0);
    stage->errors.store(0);
    stages_.push_back(stage);
  }

  void start() {
    if (started_) {
      return;
    }
    if (stages_.empty()) {
      throw cxx14::logic_error("taskforge: pipeline has no stages");
    }
    started_ = true;
    for (size_t i = 0; i < stages_.size(); ++i) {
      for (size_t w = 0; w < stages_[i]->workers; ++w) {
        threads_.emplace_back(&BackpressurePipeline::stage_loop, this, i);
      }
    }
  }

  bool push(T value) {
    if (!started_) {
      throw cxx14::logic_error("taskforge: pipeline not started");
    }
    return stages_.front()->input->push(value);
  }

  template <class Rep, class Period>
  bool push_for(T value,
                const cxx14::chrono::duration<Rep, Period>& timeout) {
    if (!started_) {
      throw cxx14::logic_error("taskforge: pipeline not started");
    }
    return stages_.front()->input->push_for(value, timeout);
  }

  void close() {
    if (closed_) {
      return;
    }
    closed_ = true;
    if (!stages_.empty()) {
      stages_.front()->input->close();
    }
  }

  void wait() {
    for (size_t i = 0; i < threads_.size(); ++i) {
      if (threads_[i].joinable()) {
        threads_[i].join();
      }
    }
    threads_.clear();
  }

  cxx14::vector<StageStats> stats() const {
    cxx14::vector<StageStats> result;
    for (size_t i = 0; i < stages_.size(); ++i) {
      StageStats s;
      s.name = stages_[i]->name;
      s.processed = stages_[i]->processed.load();
      s.errors = stages_[i]->errors.load();
      s.queued = stages_[i]->input->size();
      s.capacity = stages_[i]->input->capacity();
      result.push_back(s);
    }
    return result;
  }

  size_t stage_count() const { return stages_.size(); }

 private:
  BackpressurePipeline(const BackpressurePipeline&);
  BackpressurePipeline& operator=(const BackpressurePipeline&);

  struct Stage {
    cxx14::string name;
    StageHandler handler;
    cxx14::shared_ptr<BoundedQueue<T> > input;
    size_t workers;
    cxx14::atomic<size_t> active_workers;
    cxx14::atomic<cxx14::uint64_t> processed;
    cxx14::atomic<cxx14::uint64_t> errors;

    Stage() : workers(1), active_workers(1), processed(0), errors(0) {}
  };

  void stage_loop(size_t index) {
    T item;
    while (stages_[index]->input->pop(item)) {
      try {
        stages_[index]->handler(item);
        stages_[index]->processed.fetch_add(1);
      } catch (...) {
        stages_[index]->errors.fetch_add(1);
        continue;
      }
      if (index + 1 < stages_.size()) {
        if (!stages_[index + 1]->input->push(item)) {
          break;
        }
      }
    }

    if (stages_[index]->active_workers.fetch_sub(1) == 1 &&
        index + 1 < stages_.size()) {
      stages_[index + 1]->input->close();
    }
  }

  cxx14::vector<cxx14::shared_ptr<Stage> > stages_;
  cxx14::vector<cxx14::thread> threads_;
  bool started_;
  bool closed_;
};

}  // namespace taskforge

#endif  // TASKFORGE_BACKPRESSURE_PIPELINE_HPP
