#include "taskforge/time_series.hpp"

#include <cmath>

namespace taskforge {

TimeSeries::TimeSeries(size_t capacity, cxx14::chrono::milliseconds window)
    : capacity_(capacity), window_(window),
      latest_(cxx14::chrono::steady_clock::time_point::min()) {
  if (capacity_ == 0) {
    throw cxx14::invalid_argument("taskforge: TimeSeries capacity must be > 0");
  }
  if (window_.count() <= 0) {
    throw cxx14::invalid_argument("taskforge: TimeSeries window must be > 0");
  }
}

void TimeSeries::expire_locked(cxx14::chrono::steady_clock::time_point now) {
  const cxx14::chrono::steady_clock::time_point cutoff = now - window_;
  while (!samples_.empty() && samples_.front().time < cutoff) {
    samples_.pop_front();
  }
}

void TimeSeries::enforce_capacity_locked() {
  while (samples_.size() > capacity_) {
    samples_.pop_front();
  }
}

void TimeSeries::add(cxx14::chrono::steady_clock::time_point time,
                     double value) {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  if (latest_ == cxx14::chrono::steady_clock::time_point::min() ||
      time > latest_) {
    latest_ = time;
  }
  expire_locked(latest_);
  samples_.push_back(TimeSeriesSample(time, value));
  enforce_capacity_locked();
}

void TimeSeries::add_now(double value) {
  add(cxx14::chrono::steady_clock::now(), value);
}

size_t TimeSeries::size() const {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  return samples_.size();
}

bool TimeSeries::empty() const {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  return samples_.empty();
}

double TimeSeries::sum() const {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  double total = 0.0;
  for (cxx14::deque<TimeSeriesSample>::const_iterator it = samples_.begin();
       it != samples_.end(); ++it) {
    total += it->value;
  }
  return total;
}

double TimeSeries::average() const {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  if (samples_.empty()) {
    return 0.0;
  }
  double total = 0.0;
  for (cxx14::deque<TimeSeriesSample>::const_iterator it = samples_.begin();
       it != samples_.end(); ++it) {
    total += it->value;
  }
  return total / static_cast<double>(samples_.size());
}

double TimeSeries::percentile(double p) const {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  if (samples_.empty()) {
    return 0.0;
  }
  if (p <= 0.0) {
    p = 0.0;
  }
  if (p >= 1.0) {
    p = 1.0;
  }
  cxx14::vector<double> values;
  values.reserve(samples_.size());
  for (cxx14::deque<TimeSeriesSample>::const_iterator it = samples_.begin();
       it != samples_.end(); ++it) {
    values.push_back(it->value);
  }
  cxx14::sort(values.begin(), values.end());
  if (p <= 0.0) {
    return values.front();
  }
  const double rank = std::ceil(p * static_cast<double>(values.size()));
  size_t index = rank <= 0.0 ? 0 : static_cast<size_t>(rank) - 1;
  if (index >= values.size()) {
    index = values.size() - 1;
  }
  return values[index];
}

cxx14::vector<TimeSeriesSample> TimeSeries::snapshot() const {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  return cxx14::vector<TimeSeriesSample>(samples_.begin(), samples_.end());
}

cxx14::vector<double> TimeSeries::values() const {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  cxx14::vector<double> result;
  result.reserve(samples_.size());
  for (cxx14::deque<TimeSeriesSample>::const_iterator it = samples_.begin();
       it != samples_.end(); ++it) {
    result.push_back(it->value);
  }
  return result;
}

void TimeSeries::clear() {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  samples_.clear();
  latest_ = cxx14::chrono::steady_clock::time_point::min();
}

SlidingWindowCounter::SlidingWindowCounter(cxx14::chrono::milliseconds window)
    : window_(window) {
  if (window_.count() <= 0) {
    throw cxx14::invalid_argument(
        "taskforge: SlidingWindowCounter window must be > 0");
  }
}

void SlidingWindowCounter::expire_locked(
    cxx14::chrono::steady_clock::time_point now) {
  const cxx14::chrono::steady_clock::time_point cutoff = now - window_;
  while (!events_.empty() && events_.front() < cutoff) {
    events_.pop_front();
  }
}

void SlidingWindowCounter::add(cxx14::chrono::steady_clock::time_point now,
                               cxx14::int64_t amount) {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  expire_locked(now);
  for (cxx14::int64_t i = 0; i < amount; ++i) {
    events_.push_back(now);
  }
}

cxx14::int64_t SlidingWindowCounter::count(
    cxx14::chrono::steady_clock::time_point now) const {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  const cxx14::chrono::steady_clock::time_point cutoff = now - window_;
  cxx14::int64_t result = 0;
  for (cxx14::deque<cxx14::chrono::steady_clock::time_point>::const_iterator it =
           events_.begin();
       it != events_.end(); ++it) {
    if (*it >= cutoff) {
      ++result;
    }
  }
  return result;
}

bool SlidingWindowCounter::allow(cxx14::chrono::steady_clock::time_point now,
                                 cxx14::int64_t limit) {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  expire_locked(now);
  if (static_cast<cxx14::int64_t>(events_.size()) >= limit) {
    return false;
  }
  events_.push_back(now);
  return true;
}

void SlidingWindowCounter::clear() {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  events_.clear();
}

}  // namespace taskforge
