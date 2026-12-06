#ifndef TASKFORGE_METRICS_HPP
#define TASKFORGE_METRICS_HPP

#include "taskforge/compat.hpp"

namespace taskforge {

struct MetricCell {
  cxx14::atomic<cxx14::int64_t> value;
  MetricCell() : value(0) {}
};

class Counter {
 public:
  explicit Counter(cxx14::shared_ptr<MetricCell> cell) : cell_(cell) {}
  void inc(cxx14::int64_t amount = 1) {
    cell_->value.fetch_add(static_cast<cxx14::int64_t>(amount));
  }
  cxx14::int64_t value() const { return cell_->value.load(); }

 private:
  cxx14::shared_ptr<MetricCell> cell_;
};

class Gauge {
 public:
  explicit Gauge(cxx14::shared_ptr<MetricCell> cell) : cell_(cell) {}
  void set(cxx14::int64_t value) { cell_->value.store(value); }
  void add(cxx14::int64_t delta) { cell_->value.fetch_add(delta); }
  cxx14::int64_t value() const { return cell_->value.load(); }

 private:
  cxx14::shared_ptr<MetricCell> cell_;
};

struct MetricValue {
  cxx14::string name;
  cxx14::string kind;
  cxx14::int64_t value;

  MetricValue() : value(0) {}
  MetricValue(const cxx14::string& n, const cxx14::string& k,
              cxx14::int64_t v)
      : name(n), kind(k), value(v) {}
};

typedef cxx14::vector<MetricValue> MetricsSnapshot;

class MetricsRegistry {
 public:
  MetricsRegistry() {}

  Counter counter(const cxx14::string& name);
  Gauge gauge(const cxx14::string& name);
  MetricsSnapshot snapshot() const;

 private:
  MetricsRegistry(const MetricsRegistry&);
  MetricsRegistry& operator=(const MetricsRegistry&);

  struct CellHolder {
    cxx14::shared_ptr<MetricCell> cell;
    cxx14::string kind;
    CellHolder() {}
    CellHolder(cxx14::shared_ptr<MetricCell> c, const cxx14::string& k)
        : cell(c), kind(k) {}
  };

  cxx14::shared_ptr<MetricCell> find_or_create(const cxx14::string& name,
                                               const cxx14::string& kind);

  mutable cxx14::mutex mutex_;
  cxx14::map<cxx14::string, CellHolder> cells_;
};

}  // namespace taskforge

#endif  // TASKFORGE_METRICS_HPP
