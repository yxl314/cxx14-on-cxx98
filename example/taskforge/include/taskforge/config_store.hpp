#ifndef TASKFORGE_CONFIG_STORE_HPP
#define TASKFORGE_CONFIG_STORE_HPP

#include "taskforge/compat.hpp"

namespace taskforge {

class IConfigObserver {
 public:
  virtual ~IConfigObserver() {}
  virtual void on_config_changed(
      const cxx14::map<cxx14::string, cxx14::string>& values) = 0;
};

class ConfigStore {
 public:
  typedef cxx14::map<cxx14::string, cxx14::string> Values;

  ConfigStore() {}
  ~ConfigStore() {}

  void initialize(const Values& defaults);
  void set(const cxx14::string& key, const cxx14::string& value);
  bool get(const cxx14::string& key, cxx14::string& value) const;
  Values snapshot() const;
  void subscribe(cxx14::shared_ptr<IConfigObserver> observer);
  size_t observer_count() const;

 private:
  ConfigStore(const ConfigStore&);
  ConfigStore& operator=(const ConfigStore&);

  struct InitOnce {
    ConfigStore* self;
    const Values* defaults;
    typedef void result_type;
    InitOnce(ConfigStore* s, const Values* d) : self(s), defaults(d) {}
    void operator()() const;
  };

  mutable cxx14::shared_timed_mutex mutex_;
  Values values_;
  cxx14::once_flag init_once_;
  cxx14::vector<cxx14::weak_ptr<IConfigObserver> > observers_;
};

}  // namespace taskforge

#endif  // TASKFORGE_CONFIG_STORE_HPP
