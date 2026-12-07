# =============================================================================
# cxx14_install.cmake —— install/export 包（v8.1 吸收项）
#
# 由顶层 CMakeLists.txt 在 src/ 与 include/ 子目录都展开之后 include（需要
# cxx14_smart_ptr 与 17 个模块接口目标都已经定义）。目标：本仓库从「能编译的
# 测试仓库」变成「可交付库」——
#   * make install 安装头文件树 + 静态库 + 许可文件；
#   * 下游 find_package(cxx14 CONFIG) 得到 cxx14::cxx14（真实库）与
#     cxx14::<module>（17 个模块接口目标，链接同一静态库）；
#   * 许可文件 COPYING3/COPYING.RUNTIME/LICENSE 随包分发（license_guard 校验
#     本安装清单；缺文件直接 configure 失败，不静默产出非法分发包）。
#
# 老 CMake（< 3.1）没有 INTERFACE 库/生成器表达式导入目标：跳过并打印原因，
# 老环境继续用 add_subdirectory(<repo>) 集成（不静默产出一个"看似可用"
# 但 import 目标缺失的包）。
#
# 模块接口目标（cxx14::<module>）由 include/cxx14/<module>/CMakeLists.txt 定义，
# 目标名 cxx14_<module>_headers、导出名 <module>；本文件只负责安装/导出清单。
# =============================================================================
if(CXX14_OLD_CMAKE)
  message(STATUS
    "cxx14 install/export：CMake < 3.1 不支持 INTERFACE 导入目标，已跳过"
    "（老环境用 add_subdirectory(<repo>) 集成）")
else()
  include(CMakePackageConfigHelpers)
  set(CXX14_INSTALL_CMAKEDIR "${CMAKE_INSTALL_LIBDIR}/cmake/cxx14")

  # ---- 模块接口目标（cxx14::<module>） ----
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

  # ---- 目标导出：真实库目标导出名为 cxx14::cxx14 ----
  install(TARGETS cxx14_smart_ptr EXPORT cxx14Targets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
  install(TARGETS ${CXX14_INSTALL_MODULE_TARGETS} EXPORT cxx14Targets)

  # ---- 头文件树（模块目录里的 CMakeLists.txt 不随包分发） ----
  install(DIRECTORY "${CXX14_INCLUDE_DIR}/cxx14"
          DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
          PATTERN "CMakeLists.txt" EXCLUDE)

  # ---- 许可文件（缺任一 → configure 失败；license_guard 校验本清单） ----
  foreach(_cxx14_license COPYING3 COPYING.RUNTIME LICENSE)
    if(NOT EXISTS "${CXX14_REPO_ROOT}/${_cxx14_license}")
      message(FATAL_ERROR
        "缺少许可文件 ${_cxx14_license}：再分发会丢失 GPLv3 + GCC RLE 声明，"
        "拒绝生成安装规则")
    endif()
  endforeach()
  unset(_cxx14_license)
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
