#ifndef TASKFORGE_RESOURCE_POOL_HPP
#define TASKFORGE_RESOURCE_POOL_HPP

#include "taskforge/compat.hpp"

namespace taskforge {

template <class T>
class ResourcePool;

template <class T>
struct ResourceDeleter {
  cxx14::weak_ptr<ResourcePool<T> > pool;

  explicit ResourceDeleter(const cxx14::weak_ptr<ResourcePool<T> >& p)
      : pool(p) {}

  void operator()(T* ptr) const;
};

template <class T>
class ResourcePool : public cxx14::enable_shared_from_this<ResourcePool<T> > {
 public:
  static cxx14::shared_ptr<ResourcePool<T> > create(size_t max_free = 16) {
    return cxx14::shared_ptr<ResourcePool<T> >(new ResourcePool<T>(max_free));
  }

  ~ResourcePool() {
    for (size_t i = 0; i < free_.size(); ++i) {
      delete free_[i];
    }
  }

  cxx14::shared_ptr<T> acquire() {
    T* raw = NULL;
    {
      cxx14::unique_lock<cxx14::mutex> lock(mutex_);
      if (!free_.empty()) {
        raw = free_.back();
        free_.pop_back();
      } else {
        raw = new T();
        ++created_;
      }
    }

    cxx14::weak_ptr<ResourcePool<T> > weak_self = this->shared_from_this();
    return cxx14::shared_ptr<T>(raw, ResourceDeleter<T>(weak_self));
  }

  size_t free_count() const {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    return free_.size();
  }

  size_t created_count() const {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    return created_;
  }

  size_t destroyed_count() const {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    return destroyed_;
  }

  void release(T* raw) {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    if (free_.size() < max_free_) {
      free_.push_back(raw);
    } else {
      delete raw;
      ++destroyed_;
    }
  }

 private:
  explicit ResourcePool(size_t max_free)
      : max_free_(max_free == 0 ? 1 : max_free), created_(0), destroyed_(0) {}

  ResourcePool(const ResourcePool&);
  ResourcePool& operator=(const ResourcePool&);

  mutable cxx14::mutex mutex_;
  cxx14::vector<T*> free_;
  size_t max_free_;
  size_t created_;
  size_t destroyed_;
};

template <class T>
void ResourceDeleter<T>::operator()(T* ptr) const {
  cxx14::shared_ptr<ResourcePool<T> > owner = pool.lock();
  if (owner) {
    owner->release(ptr);
  } else {
    delete ptr;
  }
}

template <class Key, class Value>
class WeakCache {
 public:
  WeakCache() {}

  cxx14::shared_ptr<Value> get(const Key& key) const {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    typename cxx14::map<Key, cxx14::weak_ptr<Value> >::iterator it =
        cache_.find(key);
    if (it == cache_.end()) {
      return cxx14::shared_ptr<Value>();
    }
    cxx14::shared_ptr<Value> value = it->second.lock();
    if (!value) {
      cache_.erase(it);
    }
    return value;
  }

  void put(const Key& key, const cxx14::shared_ptr<Value>& value) {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    cache_[key] = value;
  }

  size_t size() const {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    return cache_.size();
  }

  void purge() {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    typename cxx14::map<Key, cxx14::weak_ptr<Value> >::iterator it =
        cache_.begin();
    while (it != cache_.end()) {
      if (it->second.expired()) {
        cache_.erase(it++);
      } else {
        ++it;
      }
    }
  }

 private:
  WeakCache(const WeakCache&);
  WeakCache& operator=(const WeakCache&);

  mutable cxx14::mutex mutex_;
  mutable cxx14::map<Key, cxx14::weak_ptr<Value> > cache_;
};

}  // namespace taskforge

#endif  // TASKFORGE_RESOURCE_POOL_HPP
