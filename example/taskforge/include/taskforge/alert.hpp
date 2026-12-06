#ifndef TASKFORGE_ALERT_HPP
#define TASKFORGE_ALERT_HPP

#include "taskforge/metrics.hpp"

namespace taskforge {

enum AlertCompare {
  kAlertGreater = 0,
  kAlertGreaterEqual = 1,
  kAlertLess = 2,
  kAlertLessEqual = 3
};

struct AlertRule {
  cxx14::string name;
  cxx14::string metric;
  AlertCompare compare;
  cxx14::int64_t threshold;
  cxx14::chrono::milliseconds cooldown;
  cxx14::string message;

  AlertRule()
      : compare(kAlertGreater), threshold(0),
        cooldown(cxx14::chrono::milliseconds(0)) {}
};

struct AlertEvent {
  cxx14::string rule;
  cxx14::string metric;
  cxx14::int64_t value;
  cxx14::string message;
  cxx14::chrono::steady_clock::time_point at;

  AlertEvent()
      : value(0), at(cxx14::chrono::steady_clock::time_point::min()) {}
};

typedef cxx14::function<void(const AlertEvent&)> AlertHandler;

class AlertManager {
 public:
  AlertManager() {}
  ~AlertManager() {}

  void set_handler(AlertHandler handler);
  void add_rule(const AlertRule& rule);

  cxx14::vector<AlertEvent> evaluate(
      const MetricsSnapshot& snapshot,
      cxx14::chrono::steady_clock::time_point now =
          cxx14::chrono::steady_clock::now());

  cxx14::vector<AlertEvent> events() const;

 private:
  AlertManager(const AlertManager&);
  AlertManager& operator=(const AlertManager&);

  struct RuleState {
    AlertRule rule;
    bool fired;
    cxx14::chrono::steady_clock::time_point last_fired;
    RuleState() : fired(false),
                  last_fired(cxx14::chrono::steady_clock::time_point::min()) {}
  };

  mutable cxx14::mutex mutex_;
  cxx14::vector<RuleState> rules_;
  cxx14::vector<AlertEvent> events_;
  AlertHandler handler_;
};

}  // namespace taskforge

#endif  // TASKFORGE_ALERT_HPP
