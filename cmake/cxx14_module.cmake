# =============================================================================
# cxx14_module.cmake —— 公开模块接口目标的标准化构建描述（由各模块 CMakeLists 调用）
#
# 标准模块化约定（本仓库的目录即模块）：
#   include/cxx14/<module>/CMakeLists.txt     每个模块目录自带构建描述
#   include/cxx14/<module>/<module>.hpp       模块聚合头（公开面）
#   include/cxx14/<module>/**/*.hpp           模块细头 / 模块内 detail/ 实现头
#
# 模块 CMakeLists 用法：
#   cxx14_add_header_module(<module>)            公开模块：导出接口目标 cxx14::<module>
#   cxx14_add_header_module(detail INTERNAL)     内部实现层：不导出、不单独安装
#
# 口径与旧的一体化 CMakeLists.txt 保持一致（重构只改结构，不改语义）：
#   * 模块接口目标是「单库多模块头」：链接 cxx14::cxx14（构建树里是
#     cxx14_smart_ptr 目标），只表达「该模块公开头可用」，不拆二进制；
#   * CMake >= 3.1：INTERFACE 库 + 头文件清单 + include 目录 + install/export；
#   * CMake 2.8.12（CentOS6/老环境）没有 INTERFACE 库与 target_sources：
#     模块 CMakeLists 仍然保留并被执行，只是登记头文件清单（变量）后返回；
#     老环境的构建/测试口径由 cxx14_smart_ptr 的 PUBLIC include 路径覆盖，
#     与重构前完全一致；
#   * 头文件清单在 configure 期 GLOB_RECURSE（含模块内 detail/ 子目录）：
#     新增头文件后重新 configure 即可，不手工维护清单（与 tests/ 的 GLOB
#     自动注册口径一致）。
# =============================================================================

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

  # CMake 2.8.12：无 INTERFACE 库 / 无 target_sources / 无生成器表达式导入目标。
  # 模块 CMakeLists 仍存在并被执行（结构规范不因老 CMake 退化），构建口径由
  # cxx14_smart_ptr 的 PUBLIC include 路径覆盖。
  if(CXX14_OLD_CMAKE)
    return()
  endif()

  # 模块接口目标名与旧 install/export 清单一致：cxx14_<module>_headers，
  # 导出名 cxx14::<module>（EXPORT_NAME <module>）。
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
  # 注意：不把 CXX14_MODULE_HEADERS_<module> 挂到 INTERFACE_SOURCES —— 导出目标
  # 里记录构建树绝对路径会污染安装包；头文件清单只供 configure 期统计/自检。
  set_target_properties(${_cxx14_target} PROPERTIES EXPORT_NAME ${module})

  # install/export（P0 修复）：install(TARGETS) 必须由**目标定义目录**发起
  # （CMake < 3.13 只认识本目录的目标），因此每个模块在自己的目录安装自己的
  # 接口目标（本函数即在该目录的 CMakeLists.txt 里被调用）。导出集合
  # cxx14Targets 由所有公开模块目录 + src/ 共同填充，顶层 install(EXPORT)
  # 一次性生成 cxx14Targets.cmake。
  # INTERNAL（detail/ 内部实现层）不导出、不安装（随 include/cxx14 整树随包
  # 分发），保持重构前「只导出 17 个公开模块 + 库目标」的口径。
  # CMake 2.8.12 没有 INTERFACE 导入目标 → 跳过。
  if(CXX14_ENABLE_INSTALL AND NOT CXX14_OLD_CMAKE AND NOT _cxx14_internal)
    install(TARGETS ${_cxx14_target} EXPORT cxx14Targets)
  endif()

  # 构建树内也提供 cxx14::<module> 别名（与安装包 find_package 后的目标名一致，
  # add_subdirectory 集成的消费方可以按模块链接）。
  if(NOT TARGET cxx14::${module})
    add_library(cxx14::${module} ALIAS ${_cxx14_target})
  endif()

  set(CXX14_MODULE_TARGET_${module} "${_cxx14_target}" PARENT_SCOPE)
endfunction()
