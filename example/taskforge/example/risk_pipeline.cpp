// ---------------------------------------------------------------------------
// taskforge 示例：电商交易风控流水线（C++98 可编译版本）
// ---------------------------------------------------------------------------
#include "taskforge/alert.hpp"
#include "taskforge/backpressure_pipeline.hpp"
#include "taskforge/config_store.hpp"
#include "taskforge/metrics.hpp"
#include "taskforge/pipeline.hpp"
#include "taskforge/registry.hpp"
#include "taskforge/resource_pool.hpp"
#include "taskforge/scheduler.hpp"
#include "taskforge/task_graph.hpp"
#include "taskforge/thread_pool.hpp"
#include "taskforge/time_series.hpp"

#include <iomanip>
#include <iostream>

namespace {

using namespace taskforge;

enum FeatureBit {
  kTraceFeature = 0,
  kSummaryFeature = 1,
  kAlertFeature = 2
};

class FeatureFlags {
 public:
  void enable(FeatureBit bit) { bits_.set(static_cast<size_t>(bit)); }
  void disable(FeatureBit bit) { bits_.reset(static_cast<size_t>(bit)); }
  bool enabled(FeatureBit bit) const {
    return bits_.test(static_cast<size_t>(bit));
  }

 private:
  cxx14::bitset<8> bits_;
};

struct Order {
  cxx14::uint64_t id;
  cxx14::string account;
  cxx14::string symbol;
  cxx14::string region;
  cxx14::int64_t quantity;
  double price;
  cxx14::chrono::steady_clock::time_point received_at;
};

struct OrderContext {
  Order order;
  bool valid;
  bool accepted;
  cxx14::int64_t risk_score;
  cxx14::error_code error;
  cxx14::vector<cxx14::string> trace;

  OrderContext() : valid(true), accepted(false), risk_score(0) {}

  void reset(const Order& next) {
    order = next;
    valid = true;
    accepted = false;
    risk_score = 0;
    error = cxx14::error_code();
    trace.clear();
  }
};

cxx14::int64_t config_int(const ConfigStore& config, const cxx14::string& key,
                          cxx14::int64_t fallback) {
  cxx14::string value;
  if (!config.get(key, value)) {
    return fallback;
  }
  try {
    return taskforge::stoll(value);
  } catch (...) {
    return fallback;
  }
}

class AccountVelocity {
 public:
  bool allow(const cxx14::string& account,
             cxx14::chrono::steady_clock::time_point now,
             cxx14::int64_t limit) {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    cxx14::shared_ptr<SlidingWindowCounter>& counter = counters_[account];
    if (!counter) {
      counter = cxx14::make_shared<SlidingWindowCounter>(
          cxx14::chrono::milliseconds(1000));
    }
    return counter->allow(now, limit);
  }

 private:
  cxx14::mutex mutex_;
  cxx14::map<cxx14::string, cxx14::shared_ptr<SlidingWindowCounter> > counters_;
};

class IRiskPolicy {
 public:
  virtual ~IRiskPolicy() {}
  virtual cxx14::int64_t score(const Order& order) const = 0;
};

class DefaultRiskPolicy : public IRiskPolicy {
 public:
  DefaultRiskPolicy() {
    region_weight_.insert(cxx14::make_pair(cxx14::string("CN"), 8));
    region_weight_.insert(cxx14::make_pair(cxx14::string("HK"), 20));
    region_weight_.insert(cxx14::make_pair(cxx14::string("US"), 12));
    region_weight_.insert(cxx14::make_pair(cxx14::string("EU"), 10));
  }

  virtual cxx14::int64_t score(const Order& order) const {
    cxx14::int64_t base = 20;
    cxx14::unordered_map<cxx14::string, cxx14::int64_t>::const_iterator it =
        region_weight_.find(order.region);
    if (it != region_weight_.end()) {
      base += it->second;
    }
    const double notional = order.price * static_cast<double>(order.quantity);
    if (notional >= 3000.0) {
      base += 35;
    } else if (notional >= 1000.0) {
      base += 20;
    } else if (notional >= 200.0) {
      base += 8;
    }
    return base;
  }

 private:
  cxx14::unordered_map<cxx14::string, cxx14::int64_t> region_weight_;
};

class IPipelineStage {
 public:
  virtual ~IPipelineStage() {}
  virtual void process(OrderContext& context) const = 0;
};

class OrderBook {
 public:
  void add(const Order& order, cxx14::int64_t risk_score) {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    orders_.push_back(order);
    risk_scores_.push_back(risk_score);
  }

  size_t size() const {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    return orders_.size();
  }

  cxx14::vector<Order> orders() const {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    return orders_;
  }

 private:
  mutable cxx14::mutex mutex_;
  cxx14::vector<Order> orders_;
  cxx14::vector<cxx14::int64_t> risk_scores_;
};

class ValidateStage : public IPipelineStage {
 public:
  ValidateStage(MetricsRegistry& metrics, const FeatureFlags& features)
      : metrics_(metrics), features_(features) {}

  virtual void process(OrderContext& context) const {
    const Order& order = context.order;
    if (features_.enabled(kTraceFeature)) {
      context.trace.push_back("validate");
    }

    if (order.account.empty()) {
      reject(context, "empty account");
      return;
    }
    if (order.symbol.empty() || order.symbol == "UNKNOWN") {
      reject(context, "unknown symbol");
      return;
    }
    if (order.price <= 0.0) {
      reject(context, "non-positive price");
      return;
    }
    if (order.quantity <= 0) {
      reject(context, "non-positive quantity");
      return;
    }
    metrics_.counter("orders.valid").inc();
  }

 private:
  void reject(OrderContext& context, const char* why) const {
    context.valid = false;
    context.accepted = false;
    context.error = cxx14::make_error_code(cxx14::errc::invalid_argument);
    metrics_.counter("orders.invalid").inc();
    if (features_.enabled(kTraceFeature)) {
      context.trace.push_back(cxx14::string("reject:") + why);
    }
  }

  MetricsRegistry& metrics_;
  const FeatureFlags& features_;
};

class EnrichStage : public IPipelineStage {
 public:
  EnrichStage(MetricsRegistry& metrics, const FeatureFlags& features,
              cxx14::shared_ptr<IRiskPolicy> policy)
      : metrics_(metrics), features_(features), policy_(policy) {}

  virtual void process(OrderContext& context) const {
    if (!context.valid) {
      return;
    }
    context.risk_score = policy_->score(context.order);
    metrics_.gauge("risk.last_score").set(context.risk_score);
    metrics_.counter("orders.enriched").inc();
    if (features_.enabled(kTraceFeature)) {
      context.trace.push_back("enrich");
    }
  }

 private:
  MetricsRegistry& metrics_;
  const FeatureFlags& features_;
  cxx14::shared_ptr<IRiskPolicy> policy_;
};

class RiskDecisionStage : public IPipelineStage {
 public:
  RiskDecisionStage(MetricsRegistry& metrics, const FeatureFlags& features,
                    const ConfigStore& config, AccountVelocity& velocity,
                    TimeSeries& notional_series)
      : metrics_(metrics), features_(features), config_(config),
        velocity_(velocity), notional_series_(notional_series) {}

  virtual void process(OrderContext& context) const {
    if (!context.valid) {
      return;
    }
    if (features_.enabled(kTraceFeature)) {
      context.trace.push_back("risk");
    }

    const double notional =
        context.order.price * static_cast<double>(context.order.quantity);
    notional_series_.add(context.order.received_at, notional);
    metrics_.gauge("risk.notional").set(
        static_cast<cxx14::int64_t>(notional));

    const cxx14::int64_t high_threshold =
        config_int(config_, "risk.high_threshold", 70);
    const cxx14::int64_t reject_threshold =
        config_int(config_, "risk.reject_threshold", 70);
    const bool velocity_ok =
        velocity_.allow(context.order.account, context.order.received_at, 1000);

    if (context.risk_score >= high_threshold) {
      metrics_.counter("orders.high_risk").inc();
    }
    if (context.risk_score > reject_threshold || !velocity_ok) {
      context.accepted = false;
      metrics_.counter("orders.rejected").inc();
    } else {
      context.accepted = true;
      metrics_.counter("orders.accepted").inc();
    }
  }

 private:
  MetricsRegistry& metrics_;
  const FeatureFlags& features_;
  const ConfigStore& config_;
  AccountVelocity& velocity_;
  TimeSeries& notional_series_;
};

class SinkStage : public IPipelineStage {
 public:
  SinkStage(OrderBook& book, MetricsRegistry& metrics,
            const FeatureFlags& features)
      : book_(book), metrics_(metrics), features_(features) {}

  virtual void process(OrderContext& context) const {
    if (context.accepted) {
      book_.add(context.order, context.risk_score);
      metrics_.counter("orders.sunk").inc();
    }
    if (features_.enabled(kTraceFeature)) {
      context.trace.push_back("sink");
    }
  }

 private:
  OrderBook& book_;
  MetricsRegistry& metrics_;
  const FeatureFlags& features_;
};

struct ValidateFactory {
  MetricsRegistry* metrics;
  const FeatureFlags* features;
  typedef cxx14::shared_ptr<IPipelineStage> result_type;
  ValidateFactory(MetricsRegistry* m, const FeatureFlags* f)
      : metrics(m), features(f) {}
  cxx14::shared_ptr<IPipelineStage> operator()() const {
    return cxx14::shared_ptr<IPipelineStage>(
        new ValidateStage(*metrics, *features));
  }
};

struct EnrichFactory {
  MetricsRegistry* metrics;
  const FeatureFlags* features;
  cxx14::shared_ptr<IRiskPolicy> policy;
  typedef cxx14::shared_ptr<IPipelineStage> result_type;
  EnrichFactory(MetricsRegistry* m, const FeatureFlags* f,
                cxx14::shared_ptr<IRiskPolicy> p)
      : metrics(m), features(f), policy(p) {}
  cxx14::shared_ptr<IPipelineStage> operator()() const {
    return cxx14::shared_ptr<IPipelineStage>(
        new EnrichStage(*metrics, *features, policy));
  }
};

struct RiskFactory {
  MetricsRegistry* metrics;
  const FeatureFlags* features;
  const ConfigStore* config;
  AccountVelocity* velocity;
  TimeSeries* notional_series;
  typedef cxx14::shared_ptr<IPipelineStage> result_type;
  RiskFactory(MetricsRegistry* m, const FeatureFlags* f,
              const ConfigStore* c, AccountVelocity* v, TimeSeries* n)
      : metrics(m), features(f), config(c), velocity(v), notional_series(n) {}
  cxx14::shared_ptr<IPipelineStage> operator()() const {
    return cxx14::shared_ptr<IPipelineStage>(
        new RiskDecisionStage(*metrics, *features, *config, *velocity,
                              *notional_series));
  }
};

struct SinkFactory {
  OrderBook* book;
  MetricsRegistry* metrics;
  const FeatureFlags* features;
  typedef cxx14::shared_ptr<IPipelineStage> result_type;
  SinkFactory(OrderBook* b, MetricsRegistry* m, const FeatureFlags* f)
      : book(b), metrics(m), features(f) {}
  cxx14::shared_ptr<IPipelineStage> operator()() const {
    return cxx14::shared_ptr<IPipelineStage>(
        new SinkStage(*book, *metrics, *features));
  }
};

struct StageRunner {
  cxx14::shared_ptr<IPipelineStage> stage;
  typedef void result_type;
  explicit StageRunner(cxx14::shared_ptr<IPipelineStage> s) : stage(s) {}
  void operator()(OrderContext& context) const { stage->process(context); }
};

struct AlertPrinter {
  cxx14::atomic<size_t>* alert_count;
  typedef void result_type;
  explicit AlertPrinter(cxx14::atomic<size_t>* c) : alert_count(c) {}
  void operator()(const AlertEvent& event) const {
    alert_count->fetch_add(1);
    std::cout << "[alert] " << event.rule << " value=" << event.value << " "
              << event.message << std::endl;
  }
};

struct HeartbeatTask {
  cxx14::promise<void>* heartbeat;
  typedef void result_type;
  explicit HeartbeatTask(cxx14::promise<void>* h) : heartbeat(h) {}
  void operator()() const { heartbeat->set_value(); }
};

struct ProcessOrderTask {
  cxx14::shared_ptr<Order> order;
  Pipeline<OrderContext>* pipeline;
  cxx14::shared_ptr<ResourcePool<OrderContext> > context_pool;
  typedef void result_type;
  ProcessOrderTask(cxx14::shared_ptr<Order> o, Pipeline<OrderContext>* p,
                   cxx14::shared_ptr<ResourcePool<OrderContext> > c)
      : order(o), pipeline(p), context_pool(c) {}
  void operator()() const {
    cxx14::shared_ptr<OrderContext> context = context_pool->acquire();
    context->reset(*order);
    pipeline->run(*context);
    if (!context->valid && context->error) {
      // 业务上 invalid 已由 validate 阶段计入指标；此处只消费 error_code。
    }
  }
};

struct AuditStage {
  MetricsRegistry* metrics;
  typedef void result_type;
  explicit AuditStage(MetricsRegistry* m) : metrics(m) {}
  void operator()(Order&) const { metrics->counter("orders.audited").inc(); }
};

struct AlertDagTask {
  AlertManager* alerts;
  MetricsRegistry* metrics;
  typedef void result_type;
  AlertDagTask(AlertManager* a, MetricsRegistry* m) : alerts(a), metrics(m) {}
  void operator()() const { alerts->evaluate(metrics->snapshot()); }
};

struct MaxNotionalTask {
  const cxx14::vector<Order>* accepted_orders;
  cxx14::vector<Order>::const_iterator* max_it;
  typedef void result_type;
  MaxNotionalTask(const cxx14::vector<Order>* a,
                  cxx14::vector<Order>::const_iterator* m)
      : accepted_orders(a), max_it(m) {}
  void operator()() const;
};

struct OrderNotionalLess {
  bool operator()(const Order& lhs, const Order& rhs) const {
    return lhs.price * lhs.quantity < rhs.price * rhs.quantity;
  }
};

void MaxNotionalTask::operator()() const {
  *max_it = cxx14::max_element(accepted_orders->begin(),
                               accepted_orders->end(),
                               OrderNotionalLess());
}

struct NoopTask {
  typedef void result_type;
  void operator()() const {}
};

Order make_order(cxx14::uint64_t id) {
  Order order;
  order.id = id;
  order.account = cxx14::string("acct-") + taskforge::to_string(id % 20);
  order.symbol = (id % 13 == 0)
                     ? cxx14::string("UNKNOWN")
                     : cxx14::string("SYM") + taskforge::to_string(id % 5);
  order.region = (id % 3 == 0) ? cxx14::string("HK") : cxx14::string("CN");
  order.quantity = (id % 11 == 0)
                       ? -1
                       : static_cast<cxx14::int64_t>(1 + id % 5);
  order.price = (id % 7 == 0)
                    ? 0.0
                    : static_cast<double>(100 + (id % 90) * 10);
  order.received_at = cxx14::chrono::steady_clock::now();
  return order;
}

}  // namespace

int main() {
  const size_t kWorkers = 4;
  const size_t kOrderCount = 200;

  FeatureFlags features;
  features.enable(kTraceFeature);
  features.enable(kSummaryFeature);
  features.enable(kAlertFeature);

  MetricsRegistry metrics;
  OrderBook book;
  ThreadPool pool(kWorkers, kOrderCount * 2);
  Scheduler scheduler(pool);
  AlertManager alerts;
  ConfigStore config;
  ConfigStore::Values defaults;
  defaults["risk.high_threshold"] = "70";
  defaults["risk.reject_threshold"] = "70";
  config.initialize(defaults);
  AccountVelocity velocity;
  TimeSeries notional_series(1024, cxx14::chrono::seconds(300));
  cxx14::shared_ptr<ResourcePool<OrderContext> > context_pool =
      ResourcePool<OrderContext>::create(64);

  cxx14::atomic<size_t> alert_count(0);
  alerts.set_handler(AlertPrinter(&alert_count));

  AlertRule high_risk_rule;
  high_risk_rule.name = "high-risk-order";
  high_risk_rule.metric = "orders.high_risk";
  high_risk_rule.compare = kAlertGreater;
  high_risk_rule.threshold = 0;
  high_risk_rule.cooldown = cxx14::chrono::milliseconds(1000);
  high_risk_rule.message = "high risk order detected";
  alerts.add_rule(high_risk_rule);

  PluginRegistry<IRiskPolicy> policy_registry;
  policy_registry.add_type<DefaultRiskPolicy>("default");
  cxx14::shared_ptr<IRiskPolicy> policy =
      policy_registry.create("default");

  PluginRegistry<IPipelineStage> stage_registry;
  stage_registry.add("validate", ValidateFactory(&metrics, &features));
  stage_registry.add("enrich",
                     EnrichFactory(&metrics, &features, policy));
  stage_registry.add("risk",
                     RiskFactory(&metrics, &features, &config, &velocity,
                                 &notional_series));
  stage_registry.add("sink",
                     SinkFactory(&book, &metrics, &features));

  Pipeline<OrderContext> pipeline;
  const char* stage_names[] = {"validate", "enrich", "risk", "sink"};
  for (size_t i = 0; i < sizeof(stage_names) / sizeof(stage_names[0]); ++i) {
    cxx14::shared_ptr<IPipelineStage> stage =
        stage_registry.create(stage_names[i]);
    pipeline.add_stage(stage_names[i], StageRunner(stage));
  }

  cxx14::promise<void> heartbeat;
  cxx14::future<void> heartbeat_future = heartbeat.get_future();
  scheduler.schedule_after(cxx14::chrono::milliseconds(20),
                           HeartbeatTask(&heartbeat));

  cxx14::vector<cxx14::shared_future<void> > futures;
  futures.reserve(kOrderCount);
  for (size_t i = 0; i < kOrderCount; ++i) {
    cxx14::shared_ptr<Order> order =
        cxx14::make_shared<Order>(make_order(i));
    futures.push_back(
        pool.submit(kPriorityNormal,
                    ProcessOrderTask(order, &pipeline, context_pool))
            .share());
  }

  for (size_t i = 0; i < futures.size(); ++i) {
    futures[i].get();
  }
  heartbeat_future.wait();

  const cxx14::vector<Order> accepted_orders = book.orders();
  BackpressurePipeline<Order> audit_pipeline;
  audit_pipeline.add_stage("audit", AuditStage(&metrics), 16, 2);
  audit_pipeline.start();
  for (size_t i = 0; i < accepted_orders.size(); ++i) {
    audit_pipeline.push(accepted_orders[i]);
  }
  audit_pipeline.close();
  audit_pipeline.wait();

  cxx14::vector<Order>::const_iterator max_it = accepted_orders.end();
  TaskGraph report_graph;
  DagNodeId alert_node = report_graph.add_node(
      "alerts", AlertDagTask(&alerts, &metrics));
  DagNodeId max_node = report_graph.add_node(
      "max-notional", MaxNotionalTask(&accepted_orders, &max_it));
  DagNodeId report_node = report_graph.add_node("report", NoopTask());
  report_graph.add_dependency(alert_node, report_node);
  report_graph.add_dependency(max_node, report_node);
  DagScheduler dag(pool);
  const DagResult dag_result = dag.run(report_graph);
  if (!dag_result.success) {
    std::cerr << "report DAG failed" << std::endl;
    return 1;
  }

  scheduler.stop();
  pool.stop();

  const MetricsSnapshot snapshot = metrics.snapshot();
  const cxx14::tuple<cxx14::uint64_t, cxx14::uint64_t, cxx14::uint64_t,
                     cxx14::uint64_t>
      summary = cxx14::make_tuple(
          static_cast<cxx14::uint64_t>(kOrderCount),
          static_cast<cxx14::uint64_t>(accepted_orders.size()),
          static_cast<cxx14::uint64_t>(kOrderCount -
                                       accepted_orders.size()),
          static_cast<cxx14::uint64_t>(alert_count.load()));

  std::cout << "taskforge demo: orders=" << cxx14::get<0>(summary)
            << " accepted=" << cxx14::get<1>(summary)
            << " rejected=" << cxx14::get<2>(summary)
            << " alerts=" << cxx14::get<3>(summary) << std::endl;
  if (max_it != accepted_orders.end()) {
    std::cout << "max notional order id=" << max_it->id
              << " account=" << max_it->account << std::endl;
  }
  for (MetricsSnapshot::const_iterator it = snapshot.begin();
       it != snapshot.end(); ++it) {
    if (it->kind == "counter") {
      std::cout << "metric " << it->name << "=" << it->value
                << std::endl;
    }
  }
  return 0;
}
