// -*- C++ -*-
// 跨 TU 类别单例身份探针（与 hunt_error_code.cpp 链接）。
#include <cxx14/error/error.hpp>

extern "C" const void* hunt_cxx14_generic_addr_tu2()
{ return static_cast<const void*>(&cxx14::generic_category()); }

extern "C" const void* hunt_cxx14_system_addr_tu2()
{ return static_cast<const void*>(&cxx14::system_category()); }
