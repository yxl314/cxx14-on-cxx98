#include "taskforge/config_store.hpp"

namespace taskforge {

void ConfigStore::InitOnce::operator()() const {
  cxx14::unique_lock<cxx14::shared_timed_mutex> lock(self->mutex_);
  self->values_ = *defaults;
}

void ConfigStore::initialize(const Values& defaults) {
  cxx14::call_once(init_once_, InitOnce(this, &defaults));
}

void ConfigStore::set(const cxx14::string& key, const cxx14::string& value) {
  cxx14::vector<cxx14::shared_ptr<IConfigObserver> > observers;
  Values snapshot;
  {
    cxx14::unique_lock<cxx14::shared_timed_mutex> lock(mutex_);
    values_[key] = value;
    snapshot = values_;
    for (size_t i = 0; i < observers_.size();) {
      cxx14::shared_ptr<IConfigObserver> observer = observers_[i].lock();
      if (!observer) {
        observers_.erase(observers_.begin() + static_cast<ptrdiff_t>(i));
        continue;
      }
      observers.push_back(observer);
      ++i;
    }
  }
  for (size_t i = 0; i < observers.size(); ++i) {
    observers[i]->on_config_changed(snapshot);
  }
}

bool ConfigStore::get(const cxx14::string& key, cxx14::string& value) const {
  cxx14::shared_lock<cxx14::shared_timed_mutex> lock(mutex_);
  Values::const_iterator it = values_.find(key);
  if (it == values_.end()) {
    return false;
  }
  value = it->second;
  return true;
}

ConfigStore::Values ConfigStore::snapshot() const {
  cxx14::shared_lock<cxx14::shared_timed_mutex> lock(mutex_);
  return values_;
}

void ConfigStore::subscribe(cxx14::shared_ptr<IConfigObserver> observer) {
  cxx14::unique_lock<cxx14::shared_timed_mutex> lock(mutex_);
  for (size_t i = 0; i < observers_.size();) {
    if (observers_[i].expired()) {
      observers_.erase(observers_.begin() + static_cast<ptrdiff_t>(i));
    } else {
      ++i;
    }
  }
  observers_.push_back(observer);
}

size_t ConfigStore::observer_count() const {
  cxx14::shared_lock<cxx14::shared_timed_mutex> lock(mutex_);
  size_t count = 0;
  for (size_t i = 0; i < observers_.size(); ++i) {
    if (!observers_[i].expired()) {
      ++count;
    }
  }
  return count;
}

}  // namespace taskforge
