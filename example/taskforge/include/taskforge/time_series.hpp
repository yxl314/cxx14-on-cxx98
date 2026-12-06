#ifndef TASKFORGE_TIME_SERIES_HPP
#define TASKFORGE_TIME_SERIES_HPP

#include "taskforge/compat.hpp"

namespace taskforge {

struct TimeSeriesSample {
  cxx14::chrono::steady_clock::time_point time;
  double value;

  TimeSeriesSample()
      : time(cxx14::chrono::steady_clock::time_point::min()), value(0.0) {}
  TimeSeriesSample(cxx14::chrono::steady_clock::time_point t, double v)
      : time(t), value(v) {}
};

// 固定容量 + 时间窗口的滑动序列。
class TimeSeries {
 public:
  TimeSeries(size_t capacity, cxx14::chrono::milliseconds window);

  void add(cxx14::chrono::steady_clock::time_point time, double value);
  void add_now(double value);

  size_t size() const;
  bool empty() const;
  double sum() const;
  double average() const;
  // p∈[0,1]；空序列返回 0。
  double percentile(double p) const;
  cxx14::vector<TimeSeriesSample> snapshot() const;
  cxx14::vector<double> values() const;
  void clear();

 private:
  void expire_locked(cxx14::chrono::steady_clock::time_point now);
  void enforce_capacity_locked();

  mutable cxx14::mutex mutex_;
  cxx14::deque<TimeSeriesSample> samples_;
  size_t capacity_;
  cxx14::chrono::milliseconds window_;
  cxx14::chrono::steady_clock::time_point latest_;
};

// 滑动窗口计数/限流：统计最近 window 内发生的事件数。
class SlidingWindowCounter {
 public:
  explicit SlidingWindowCounter(cxx14::chrono::milliseconds window);

  void add(cxx14::chrono::steady_clock::time_point now,
           cxx14::int64_t amount = 1);
  cxx14::int64_t count(cxx14::chrono::steady_clock::time_point now) const;
  // 当前计数小于 limit 时记录一次并返回 true；否则返回 false。
  bool allow(cxx14::chrono::steady_clock::time_point now,
             cxx14::int64_t limit);
  void clear();

 private:
  void expire_locked(cxx14::chrono::steady_clock::time_point now);

  mutable cxx14::mutex mutex_;
  cxx14::deque<cxx14::chrono::steady_clock::time_point> events_;
  cxx14::chrono::milliseconds window_;
};

}  // namespace taskforge

#endif  // TASKFORGE_TIME_SERIES_HPP
