#ifndef TASKFORGE_PIPELINE_HPP
#define TASKFORGE_PIPELINE_HPP

#include "taskforge/compat.hpp"

namespace taskforge {

template <class Context>
class Pipeline {
 public:
  typedef cxx14::function<void(Context&)> Stage;

  Pipeline() {}

  void add_stage(const cxx14::string& name, Stage stage) {
    NamedStage item;
    item.name = name;
    item.stage = stage;
    stages_.push_back(item);
  }

  void run(Context& context) const {
    for (typename cxx14::vector<NamedStage>::const_iterator it =
             stages_.begin();
         it != stages_.end(); ++it) {
      it->stage(context);
    }
  }

  cxx14::vector<cxx14::string> stage_names() const {
    cxx14::vector<cxx14::string> result;
    for (typename cxx14::vector<NamedStage>::const_iterator it =
             stages_.begin();
         it != stages_.end(); ++it) {
      result.push_back(it->name);
    }
    return result;
  }

  size_t size() const { return stages_.size(); }

 private:
  Pipeline(const Pipeline&);
  Pipeline& operator=(const Pipeline&);

  struct NamedStage {
    cxx14::string name;
    Stage stage;
  };

  cxx14::vector<NamedStage> stages_;
};

}  // namespace taskforge

#endif  // TASKFORGE_PIPELINE_HPP
