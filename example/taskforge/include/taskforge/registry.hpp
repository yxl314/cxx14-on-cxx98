#ifndef TASKFORGE_REGISTRY_HPP
#define TASKFORGE_REGISTRY_HPP

#include "taskforge/compat.hpp"

namespace taskforge {

template <class Interface>
class PluginRegistry {
 public:
  typedef cxx14::function<cxx14::shared_ptr<Interface>()> Factory;

  PluginRegistry() {}

  void add(const cxx14::string& name, Factory factory) {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    if (factories_.find(name) != factories_.end()) {
      throw cxx14::invalid_argument("taskforge: duplicate plugin name: " + name);
    }
    factories_.insert(cxx14::make_pair(name, factory));
  }

  template <class Impl>
  void add_type(const cxx14::string& name) {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    const cxx14::type_index key(typeid(Impl));
    if (types_.find(key) != types_.end()) {
      throw cxx14::invalid_argument(
          "taskforge: plugin implementation registered twice: " + name);
    }
    if (factories_.find(name) != factories_.end()) {
      throw cxx14::invalid_argument(
          "taskforge: duplicate plugin name: " + name);
    }
    types_.insert(cxx14::make_pair(key, name));
    factories_.insert(cxx14::make_pair(name, Factory(DefaultFactory<Impl>())));
  }

  cxx14::shared_ptr<Interface> create(const cxx14::string& name) const {
    Factory factory;
    {
      cxx14::unique_lock<cxx14::mutex> lock(mutex_);
      typename cxx14::map<cxx14::string, Factory>::const_iterator it =
          factories_.find(name);
      if (it == factories_.end()) {
        throw cxx14::out_of_range("taskforge: unknown plugin: " + name);
      }
      factory = it->second;
    }
    return factory();
  }

  cxx14::vector<cxx14::string> names() const {
    cxx14::vector<cxx14::string> result;
    {
      cxx14::unique_lock<cxx14::mutex> lock(mutex_);
      for (typename cxx14::map<cxx14::string, Factory>::const_iterator it =
               factories_.begin();
           it != factories_.end(); ++it) {
        result.push_back(it->first);
      }
    }
    cxx14::sort(result.begin(), result.end());
    return result;
  }

  bool has(const cxx14::string& name) const {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    return factories_.find(name) != factories_.end();
  }

 private:
  PluginRegistry(const PluginRegistry&);
  PluginRegistry& operator=(const PluginRegistry&);

  template <class Impl>
  struct DefaultFactory {
    typedef cxx14::shared_ptr<Interface> result_type;
    cxx14::shared_ptr<Interface> operator()() const {
      return cxx14::shared_ptr<Interface>(new Impl());
    }
  };

  mutable cxx14::mutex mutex_;
  cxx14::map<cxx14::string, Factory> factories_;
  cxx14::map<cxx14::type_index, cxx14::string> types_;
};

}  // namespace taskforge

#endif  // TASKFORGE_REGISTRY_HPP
