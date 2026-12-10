# cxx14_module.cmake —— 公开模块接口目标的标准化构建描述（由各模块 CMakeLists 调用）
#
# 目录即模块：include/cxx14/<module>/CMakeLists.txt 自带构建描述，聚合头
# <module>.hpp 为公开面，其余为细头 / 模块内 detail 实现头。
#
# 用法：
#   cxx14_add_header_module(<module>)            导出接口目标 cxx14::<module>
#   cxx14_add_header_module(detail INTERNAL)     内部实现层：不导出、不单独安装
#
# 模块接口目标是「单库多模块头」：链接 cxx14::cxx14（构建树里是 cxx14_smart_ptr），
# 只表达「该模块公开头可用」，不拆二进制。CMake >= 3.1 用 INTERFACE 库 +
# install/export；2.8.12 无 INTERFACE 库 / target_sources，只登记头文件清单后返回，
# 构建口径由 cxx14_smart_ptr 的 PUBLIC include 路径覆盖。头文件清单 configure 期
# GLOB_RECURSE，新增头文件重新 configure 即可。

# cxx14_add_header_module(<module> [INTERNAL])
function(cxx14_add_header_module module)
  set(_cxx14_internal FALSE)
  if(ARGC GREATER 1 AND "${ARGV1}" STREQUAL "INTERNAL")
    set(_cxx14_internal TRUE)
  endif()

  set(_cxx14_module_dir "${CXX14_INCLUDE_DIR}/cxx14/${module}")
  if(NOT IS_DIRECTORY "${_cxx14_module_dir}")
    message(FATAL_ERROR "cxx14 模块目录不存在：${_cxx14_module_dir}")
  endif()

  # 模块头文件清单（递归；含模块内 detail/ 子目录的实现头）
  file(GLOB_RECURSE _cxx14_module_headers
       "${_cxx14_module_dir}/*.hpp" "${_cxx14_module_dir}/*.h")
  list(SORT _cxx14_module_headers)
  set(CXX14_MODULE_HEADERS_${module} "${_cxx14_module_headers}" PARENT_SCOPE)

  # CMake 2.8.12：无 INTERFACE 库 / target_sources，登记头文件清单后返回。
  if(CXX14_OLD_CMAKE)
    return()
  endif()

  # 目标名 cxx14_<module>_headers，导出名 cxx14::<module>（EXPORT_NAME <module>）。
  set(_cxx14_target "cxx14_${module}_headers")
  if(TARGET ${_cxx14_target})
    return()
  endif()

  add_library(${_cxx14_target} INTERFACE)
  target_include_directories(${_cxx14_target} INTERFACE
    $<BUILD_INTERFACE:${CXX14_INCLUDE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
  # 模块头依赖库本体（单库多模块头）。cxx14_smart_ptr 由 CMakeLists.txt
  # 先行定义（顶层 add_subdirectory 顺序：src → include）。
  target_link_libraries(${_cxx14_target} INTERFACE cxx14_smart_ptr)
  # 不把头文件清单挂到 INTERFACE_SOURCES：导出目标记录构建树绝对路径会污染安装包。
  set_target_properties(${_cxx14_target} PROPERTIES EXPORT_NAME ${module})

  # install(TARGETS) 必须由**目标定义目录**发起（CMake < 3.13 只认本目录的目标），
  # 因此每个模块在自己的目录安装自己的接口目标；导出集合 cxx14Targets 由各模块目录
  # + src/ 共同填充，顶层 install(EXPORT) 一次性生成 cxx14Targets.cmake。
  # INTERNAL（detail/）不导出、不安装；CMake 2.8.12 无 INTERFACE 导入目标 → 跳过。
  if(CXX14_ENABLE_INSTALL AND NOT CXX14_OLD_CMAKE AND NOT _cxx14_internal)
    install(TARGETS ${_cxx14_target} EXPORT cxx14Targets)
  endif()

  # 构建树内也提供 cxx14::<module> 别名（与安装包目标名一致）。
  if(NOT TARGET cxx14::${module})
    add_library(cxx14::${module} ALIAS ${_cxx14_target})
  endif()

  set(CXX14_MODULE_TARGET_${module} "${_cxx14_target}" PARENT_SCOPE)
endfunction()
