#ifndef TASKFORGE_COMPAT_HPP
#define TASKFORGE_COMPAT_HPP

// ---------------------------------------------------------------------------
// 标准库 / cxx14_on_cxx98 适配入口。
//
// 默认（未定义 TASKFORGE_USE_CXX14_LIB）：直接用 std 作为 cxx14 别名。
// 定义 TASKFORGE_USE_CXX14_LIB：引入最新版 cxx14_on_cxx98 的公开伞头。
//
// 注意：cxx14_on_cxx98 的公开命名空间没有覆盖 C++98 已有的 std 设施
// （string / 异常类型等），因此这里只补必要的别名；不假装它是完整 std。
// ---------------------------------------------------------------------------
#if defined(TASKFORGE_USE_CXX14_LIB)
#include <cxx14/cxx14.hpp>

#include <sstream>
#include <stdexcept>
#include <string>

namespace cxx14 {
using ::std::string;
using ::std::invalid_argument;
using ::std::logic_error;
using ::std::out_of_range;
using ::std::runtime_error;
}  // namespace cxx14

#else
#include <algorithm>
#include <atomic>
#include <bitset>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <exception>
#include <functional>
#include <future>
#include <iterator>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <queue>
#include <random>
#include <shared_mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <tuple>
#include <typeindex>
#include <typeinfo>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace cxx14 = std;
#endif

namespace taskforge {

// C++11 的 std::to_string/std::stoll 在 C++98 不存在；这里提供项目内
// 可移植实现。返回类型使用 cxx14 定宽类型，保持两套构建一致。
inline cxx14::string to_string(cxx14::int64_t value) {
  std::ostringstream stream;
  stream << value;
  return stream.str();
}

inline cxx14::int64_t stoll(const cxx14::string& text) {
  std::istringstream stream(text);
  cxx14::int64_t value = 0;
  stream >> value;
  if (!stream) {
    throw cxx14::invalid_argument("taskforge: invalid integer: " + text);
  }
  return value;
}

}  // namespace taskforge

#endif  // TASKFORGE_COMPAT_HPP
