#ifndef CXX14_CONFORMANCE_SHIM_HPP
#define CXX14_CONFORMANCE_SHIM_HPP 1

#if CONFORMANCE_STD
#include <algorithm>
#include <atomic>
#include <bitset>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <exception>
#include <functional>
#include <future>
#include <iterator>
#include <limits>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <new>
#include <queue>
#include <ratio>
#include <set>
#include <sstream>
#include <stdexcept>
#include <stack>
#include <string>
#include <thread>
#include <tuple>
#include <type_traits>
#include <typeinfo>
#include <typeindex>
#include <utility>
#include <vector>
namespace cf = std;
#else
#include <cxx14/cxx14.hpp>
namespace cf = cxx14;
#endif

#include <iostream>

#endif
