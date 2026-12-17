# cxx14_install.cmake —— install/export 包（可交付库形态）
#
# 由顶层 CMakeLists.txt 在 src/ 与 include/ 子目录展开之后 include（此时
# cxx14_smart_ptr 与 17 个模块接口目标均已定义）：安装头文件树 + 静态库 + 许可文件；
# 下游 find_package(cxx14 CONFIG) 得到 cxx14::cxx14 与 cxx14::<module>。
# 许可文件 COPYING3/COPYING.RUNTIME/LICENSE 缺任一 → configure 失败，不静默产出
# 非法分发包。老 CMake(< 3.1) 无 INTERFACE 导入目标：跳过并打印原因，改用
# add_subdirectory(<repo>) 集成。
if(CXX14_OLD_CMAKE)
  message(STATUS
    "cxx14 install/export：CMake < 3.1 不支持 INTERFACE 导入目标，已跳过"
    "（老环境用 add_subdirectory(<repo>) 集成）")
else()
  include(CMakePackageConfigHelpers)
  set(CXX14_INSTALL_CMAKEDIR "${CMAKE_INSTALL_LIBDIR}/cmake/cxx14")

  # ---- 目标导出清单校验 ----
  # install(TARGETS ...) 不在本文件执行：CMake < 3.13 的 install(TARGETS) 只能安装
  # 「当前目录定义」的目标，跨目录调用会报 target does not exist in this directory。
  # 库目标由 src/CMakeLists.txt 安装、模块接口目标由各模块目录安装；本文件只负责
  # 「所有目标都必须已定义」的校验 + install(EXPORT)/包配置。
  set(CXX14_INSTALL_MODULE_TARGETS "")
  foreach(_cxx14_mod ${CXX14_PUBLIC_MODULES})
    set(_cxx14_mod_target "cxx14_${_cxx14_mod}_headers")
    if(NOT TARGET ${_cxx14_mod_target})
      message(FATAL_ERROR
        "模块接口目标缺失：${_cxx14_mod_target}"
        "（应由 include/cxx14/${_cxx14_mod}/CMakeLists.txt 定义）")
    endif()
    list(APPEND CXX14_INSTALL_MODULE_TARGETS ${_cxx14_mod_target})
  endforeach()
  unset(_cxx14_mod_target)

  if(NOT TARGET cxx14_smart_ptr)
    message(FATAL_ERROR
      "库目标缺失：cxx14_smart_ptr（应由 src/CMakeLists.txt 定义）")
  endif()

  # ---- 头文件树（构建元数据不随包分发） ----
  # 源码树 include/ 下的 CMakeLists.txt 与 README.md 是**源码分发**元数据（CMake <
  # 3.13 的 install(TARGETS) 必须与目标定义同目录），不是公开头文件；安装树只允许
  # 头文件（.hpp，兼容 .h），故显式排除；机器断言见 tools/install_export_guard.py
  # （安装树 include/ 出现非头文件即 FAIL）。
  install(DIRECTORY "${CXX14_INCLUDE_DIR}/cxx14"
          DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
          PATTERN "CMakeLists.txt" EXCLUDE
          PATTERN "README.md" EXCLUDE)

  # ---- 许可文件（缺任一 → configure 失败） ----
  foreach(_cxx14_license COPYING3 COPYING.RUNTIME LICENSE)
    if(NOT EXISTS "${CXX14_REPO_ROOT}/${_cxx14_license}")
      message(FATAL_ERROR
        "缺少许可文件 ${_cxx14_license}：再分发会丢失 GPLv3 + GCC RLE 声明，"
        "拒绝生成安装规则")
    endif()
  endforeach()
  unset(_cxx14_license)
  # ---- 逐文件许可声明（缺任一 → configure 失败） ----
  # 满足 GPLv3 §5a（每个源文件带适当许可声明）。判定口径与 tools/check_license_headers.py
  # 一致：每个 .hpp 必须带 SPDX 行，且必须要么带 FSF 派生版权段（同时含 GPLv3 + RLE），
  # 要么带自研署名；两者皆无视为未声明。
  file(GLOB_RECURSE _cxx14_hdrs
    "${CXX14_REPO_ROOT}/include/cxx14/*.hpp")
  set(_cxx14_bad_license "")
  foreach(_cxx14_h ${_cxx14_hdrs})
    file(READ "${_cxx14_h}" _cxx14_txt)
    set(_cxx14_ok FALSE)
    string(FIND "${_cxx14_txt}" "SPDX-License-Identifier:" _cxx14_spdx)
    string(FIND "${_cxx14_txt}" "Free Software Foundation" _cxx14_fsf)
    string(FIND "${_cxx14_txt}" "Copyright (C) 2026 yxl" _cxx14_self)
    if(NOT _cxx14_spdx EQUAL -1 AND (NOT _cxx14_fsf EQUAL -1 OR NOT _cxx14_self EQUAL -1))
      set(_cxx14_ok TRUE)
      if(NOT _cxx14_fsf EQUAL -1)
        string(FIND "${_cxx14_txt}" "Runtime Library" _cxx14_rle)
        if(_cxx14_rle EQUAL -1)
          set(_cxx14_ok FALSE)
        endif()
      endif()
    endif()
    if(NOT _cxx14_ok)
      list(APPEND _cxx14_bad_license ${_cxx14_h})
    endif()
  endforeach()
  if(_cxx14_bad_license)
    list(LENGTH _cxx14_bad_license _cxx14_bad_n)
    list(GET _cxx14_bad_license 0 _cxx14_bad_first)
    message(FATAL_ERROR
      "${_cxx14_bad_n} 个头文件缺逐文件许可声明（首批：${_cxx14_bad_first}）："
      "按 GPLv3 §5a 必须在每个源文件内署名与声明许可；"
      "先跑 python3 tools/check_license_headers.py 检查，补齐逐文件声明后再 configure")
  endif()
  unset(_cxx14_hdrs)
  install(FILES
    "${CXX14_REPO_ROOT}/COPYING3"
    "${CXX14_REPO_ROOT}/COPYING.RUNTIME"
    "${CXX14_REPO_ROOT}/LICENSE"
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/cxx14")

  # ---- CMake 包配置（find_package(cxx14)） ----
  install(EXPORT cxx14Targets
    FILE cxx14Targets.cmake
    NAMESPACE cxx14::
    DESTINATION "${CXX14_INSTALL_CMAKEDIR}")
  configure_package_config_file(
    "${CXX14_REPO_ROOT}/cmake/cxx14-config.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/cxx14-config.cmake"
    INSTALL_DESTINATION "${CXX14_INSTALL_CMAKEDIR}")
  write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/cxx14-config-version.cmake"
    VERSION "${CXX14_VERSION}"
    COMPATIBILITY SameMajorVersion)
  install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/cxx14-config.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/cxx14-config-version.cmake"
    DESTINATION "${CXX14_INSTALL_CMAKEDIR}")
  message(STATUS
    "cxx14 install/export：find_package(cxx14 ${CXX14_VERSION}) + "
    "cxx14::cxx14 / cxx14::<module> 已启用（安装前缀 ${CMAKE_INSTALL_PREFIX}）")
endif()
