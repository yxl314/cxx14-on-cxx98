# cxx14_cmake_compat.cmake —— CMake 2.8.12+ 与现代 CMake 的兼容层
#
# 同一套 CMakeLists 需在 CMake 2.8.12（CentOS6/Ubuntu14）与 3.x/4.x 上都能
# configure/build，这里只封装构建系统差异：
#   * 2.8.12 已有 target_include_directories 与 keyword 形式 target_link_libraries，
#     故最低定在 2.8.12；
#   * < 3.1 无 CXX_STANDARD / target_compile_options / Threads::Threads，分别退回
#     -std=c++98、COMPILE_FLAGS、CMAKE_THREAD_LIBS_INIT；
#   * < 3.0 无 add_test(NAME ...)，退回旧 add_test 签名；
#   * 纯 C++98 单一口径：所有目标统一 98；oracle 参考侧的 C++14 由
#     CXX14_ORACLE_STDREF_FLAG 显式旗标编译，不经本兼容层的标准属性接口。

if(CMAKE_VERSION VERSION_LESS "3.1")
  set(CXX14_OLD_CMAKE TRUE)
else()
  set(CXX14_OLD_CMAKE FALSE)
endif()

# 2.8 的 COMPILE_FLAGS/LINK_FLAGS 是字符串属性；APPEND 多个值会生成
# 分号分隔列表，最终进入 flags.make 时被 make 当成 shell 命令分隔符。
# 这里统一读出旧值、把分号转空格、写入完整字符串。
function(cxx14_append_compile_flags target)
  get_target_property(_cxx14_cur ${target} COMPILE_FLAGS)
  if(NOT _cxx14_cur)
    set(_cxx14_cur "")
  endif()
  string(REPLACE ";" " " _cxx14_cur "${_cxx14_cur}")
  set(_cxx14_new "${ARGN}")
  string(REPLACE ";" " " _cxx14_new "${_cxx14_new}")
  set_property(TARGET ${target} PROPERTY COMPILE_FLAGS "${_cxx14_cur} ${_cxx14_new}")
  unset(_cxx14_cur)
  unset(_cxx14_new)
endfunction()

function(cxx14_append_link_flags target)
  get_target_property(_cxx14_cur ${target} LINK_FLAGS)
  if(NOT _cxx14_cur)
    set(_cxx14_cur "")
  endif()
  string(REPLACE ";" " " _cxx14_cur "${_cxx14_cur}")
  set(_cxx14_new "${ARGN}")
  string(REPLACE ";" " " _cxx14_new "${_cxx14_new}")
  set_property(TARGET ${target} PROPERTY LINK_FLAGS "${_cxx14_cur} ${_cxx14_new}")
  unset(_cxx14_cur)
  unset(_cxx14_new)
endfunction()

# cxx14_set_cxx_standard(<target> 98)
# 纯 C++98 单一口径：只接受 98（C++14 差分目标已删除）。
function(cxx14_set_cxx_standard target standard)
  if(NOT "${standard}" STREQUAL "98")
    message(FATAL_ERROR
      "cxx14_set_cxx_standard 只接受 98（纯 C++98 单一口径）：${target}=${standard}")
  endif()
  if(CXX14_OLD_CMAKE)
    if(NOT MSVC AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
      cxx14_append_compile_flags(${target} -std=c++98)
    endif()
  else()
    set_target_properties(${target} PROPERTIES
      CXX_STANDARD ${standard}
      CXX_STANDARD_REQUIRED ON
      CXX_EXTENSIONS OFF)
  endif()
endfunction()

# cxx14_target_compile_options(<target> <flags...>)
# 2.8 没有 target_compile_options，用 COMPILE_FLAGS 追加；现代版本用 PRIVATE
# target_compile_options（编译告警/编码选项，不向外传播）。
function(cxx14_target_compile_options target)
  if(CXX14_OLD_CMAKE)
    cxx14_append_compile_flags(${target} ${ARGN})
  else()
    target_compile_options(${target} PRIVATE ${ARGN})
  endif()
endfunction()

# cxx14_link_threads(<target>)
# 2.8 没有 Threads::Threads imported target；退回变量并显式补 -pthread。
function(cxx14_link_threads target)
  get_target_property(_cxx14_target_type ${target} TYPE)
  if(_cxx14_target_type MATCHES "STATIC_LIBRARY|SHARED_LIBRARY|MODULE_LIBRARY")
    set(_cxx14_thread_scope PUBLIC)
  else()
    set(_cxx14_thread_scope PRIVATE)
  endif()
  if(CXX14_OLD_CMAKE)
    # CMP0023：同一 target 不能混用 plain/keyword 签名，这里统一用 keyword。
    if(CMAKE_THREAD_LIBS_INIT)
      target_link_libraries(${target} ${_cxx14_thread_scope} ${CMAKE_THREAD_LIBS_INIT})
    endif()
    if(CMAKE_USE_PTHREADS_INIT AND NOT WIN32)
      cxx14_append_compile_flags(${target} -pthread)
      cxx14_append_link_flags(${target} -pthread)
    endif()
  else()
    target_link_libraries(${target} ${_cxx14_thread_scope} Threads::Threads)
  endif()
  unset(_cxx14_target_type)
  unset(_cxx14_thread_scope)
endfunction()

# cxx14_add_test_target(<name> <target>)
function(cxx14_add_test_target name target)
  if(CXX14_OLD_CMAKE)
    # 2.8 的 add_test 只接受命令路径，且**不展开生成器表达式**：写成
    # `add_test(${name} "$<TARGET_FILE:${target}>")` 会生成字面量，ctest -N 报
    # "Could not find executable"。旧签名在同一构建目录内把可执行目标名解析成
    # 其二进制路径，因此这里直接传目标名。
    add_test(${name} ${target})
  else()
    add_test(NAME ${name} COMMAND ${target})
  endif()
endfunction()

# cxx14_add_test_command(<name> <command> [args...])
function(cxx14_add_test_command name)
  if(CXX14_OLD_CMAKE)
    add_test(${name} ${ARGN})
  else()
    add_test(NAME ${name} COMMAND ${ARGN})
  endif()
endfunction()

# cxx14_set_test_labels(<name> <labels>)
# 2.8 的 ctest 没有 LABELS 属性；老版本不设置（不影响构建/执行）。
function(cxx14_set_test_labels name labels)
  if(NOT CXX14_OLD_CMAKE)
    set_tests_properties(${name} PROPERTIES LABELS "${labels}")
  endif()
endfunction()
