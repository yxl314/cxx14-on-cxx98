# =============================================================================
# include/CMakeLists.txt —— 公开头树聚合（模块化：每个模块目录自带 CMakeLists.txt）
#
# 结构（两级公开面，纪律由 tools/check_layout.py 机器校验）：
#   include/cxx14/cxx14.hpp                       伞头（唯一推荐入口）
#   include/cxx14/version.hpp                     版本标识声明
#   include/cxx14/<module>/<module>.hpp            17 个模块聚合头
#   include/cxx14/<module>/**.hpp                  模块细头（不承诺兼容）
#   include/cxx14/detail/**                        库内部实现（不承诺兼容）
#
# 本文件只做两件事：
#   1) 把 17 个公开模块目录逐个 add_subdirectory（每个模块目录的 CMakeLists.txt
#      调用 cxx14_add_header_module，定义接口目标 cxx14::<module>）；
#   2) 把 detail/ 内部实现层也作为模块目录引入（无导出目标，结构完整）。
#
# 注意：include/cxx14/ 根下不放 CMakeLists.txt —— 根目录只允许伞头/version.hpp
# 两个文件（check_layout.py L1），构建描述留在 include/ 这一层。
# =============================================================================

foreach(_cxx14_module ${CXX14_PUBLIC_MODULES})
  if(NOT IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/cxx14/${_cxx14_module}")
    message(FATAL_ERROR
      "公开模块目录缺失：include/cxx14/${_cxx14_module}"
      "（模块清单：${CXX14_PUBLIC_MODULES}）")
  endif()
  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/cxx14/${_cxx14_module}")
endforeach()
unset(_cxx14_module)

# 内部实现层：结构上与模块目录同构（自带 CMakeLists.txt），但不产生导出目标、
# 不单独安装（随 include/cxx14 整树随包分发）。
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/cxx14/detail")
