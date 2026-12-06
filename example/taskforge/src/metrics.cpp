#include "taskforge/metrics.hpp"

namespace taskforge {

namespace {

struct MetricNameLess {
  bool operator()(const MetricValue& lhs, const MetricValue& rhs) const {
    return lhs.name < rhs.name;
  }
};

}  // namespace

cxx14::shared_ptr<MetricCell> MetricsRegistry::find_or_create(
    const cxx14::string& name, const cxx14::string& kind) {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  cxx14::map<cxx14::string, CellHolder>::iterator it = cells_.find(name);
  if (it == cells_.end()) {
    CellHolder holder(cxx14::make_shared<MetricCell>(), kind);
    it = cells_.insert(cxx14::make_pair(name, holder)).first;
  }
  return it->second.cell;
}

Counter MetricsRegistry::counter(const cxx14::string& name) {
  return Counter(find_or_create(name, "counter"));
}

Gauge MetricsRegistry::gauge(const cxx14::string& name) {
  return Gauge(find_or_create(name, "gauge"));
}

MetricsSnapshot MetricsRegistry::snapshot() const {
  cxx14::vector<MetricValue> result;
  {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    for (cxx14::map<cxx14::string, CellHolder>::const_iterator it =
             cells_.begin();
         it != cells_.end(); ++it) {
      result.push_back(MetricValue(it->first, it->second.kind,
                                   it->second.cell->value.load()));
    }
  }
  cxx14::sort(result.begin(), result.end(), MetricNameLess());
  return result;
}

}  // namespace taskforge
