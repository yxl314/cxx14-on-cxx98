#include "taskforge/alert.hpp"

namespace taskforge {

namespace {

bool compare_metric(cxx14::int64_t value, AlertCompare compare,
                    cxx14::int64_t threshold) {
  switch (compare) {
    case kAlertGreater:
      return value > threshold;
    case kAlertGreaterEqual:
      return value >= threshold;
    case kAlertLess:
      return value < threshold;
    case kAlertLessEqual:
      return value <= threshold;
  }
  return false;
}

const MetricValue* find_metric(const MetricsSnapshot& snapshot,
                               const cxx14::string& name) {
  for (MetricsSnapshot::const_iterator it = snapshot.begin();
       it != snapshot.end(); ++it) {
    if (it->name == name) {
      return &(*it);
    }
  }
  return NULL;
}

}  // namespace

void AlertManager::set_handler(AlertHandler handler) {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  handler_ = handler;
}

void AlertManager::add_rule(const AlertRule& rule) {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  for (cxx14::vector<RuleState>::const_iterator it = rules_.begin();
       it != rules_.end(); ++it) {
    if (it->rule.name == rule.name) {
      throw cxx14::invalid_argument("taskforge: duplicate alert rule: " +
                                    rule.name);
    }
  }
  RuleState state;
  state.rule = rule;
  rules_.push_back(state);
}

cxx14::vector<AlertEvent> AlertManager::evaluate(
    const MetricsSnapshot& snapshot,
    cxx14::chrono::steady_clock::time_point now) {
  cxx14::vector<AlertEvent> fired;
  AlertHandler handler;
  {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    handler = handler_;
    for (cxx14::vector<RuleState>::iterator it = rules_.begin();
         it != rules_.end(); ++it) {
      const MetricValue* metric = find_metric(snapshot, it->rule.metric);
      if (metric == NULL) {
        continue;
      }
      if (!compare_metric(metric->value, it->rule.compare,
                          it->rule.threshold)) {
        continue;
      }
      if (it->fired &&
          now - it->last_fired < it->rule.cooldown) {
        continue;
      }
      AlertEvent event;
      event.rule = it->rule.name;
      event.metric = it->rule.metric;
      event.value = metric->value;
      event.message = it->rule.message;
      event.at = now;
      it->fired = true;
      it->last_fired = now;
      fired.push_back(event);
    }
    events_.insert(events_.end(), fired.begin(), fired.end());
  }

  if (handler) {
    for (cxx14::vector<AlertEvent>::const_iterator it = fired.begin();
         it != fired.end(); ++it) {
      handler(*it);
    }
  }
  return fired;
}

cxx14::vector<AlertEvent> AlertManager::events() const {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  return events_;
}

}  // namespace taskforge
