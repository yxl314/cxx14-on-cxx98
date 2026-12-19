# cxx14_cmake_compat.cmake —— CMake 2.8.12+ 与现代 CMake 的兼容层
#
# 同一套 CMakeLists 需在 CMake 2.8.12（CentOS6/Ubuntu14）与 3.x/4.x 上都能
# configure/build，这里只封装构建系统差异：
#   * 2.8.12 已有 target_include_directories 与 keyword 形式 target_link_libraries，
#     故最低定在 2.8.12；
#   * < 3.1 无 CXX_STANDARD / target_compile_options / Threads::Threads，分别退回
#     -std=c++98、COMPILE_FLAGS、CMAKE_THREAD_LIBS_INIT；
#   * < 3.0 无 add_test(NAME ...)，退回旧 add_test 签名；
#   * 纯 C++98 单一口径：库与测试目标默认统一 98；唯一例外是 tests/cxx14/
#     的 C++14 标准模式测试（type_traits 的标准版本分支），由
#     cxx14_force_source_cxx14() 在源文件级显式 -std=c++14 覆盖，不经本兼容层
#     的标准属性接口。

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
# C++98 单一口径：库与普通测试目标只接受 98。tests/cxx14/ 的 C++14 标准模式
# 测试不调用本函数，改由 cxx14_force_source_cxx14() 源文件级覆盖。
function(cxx14_set_cxx_standard target standard)
  if(NOT "${standard}" STREQUAL "98")
    message(FATAL_ERROR
      "cxx14_set_cxx_standard 只接受 98（C++14 标准模式测试走源文件级旗标）："
      "${target}=${standard}")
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

# cxx14_force_source_cxx14(<src>...)
# C++14 标准模式测试（tests/cxx14/**）的 TU：**源文件级** COMPILE_FLAGS
# "-std=c++14"。Makefile/Ninja 生成器把源文件级旗标追加在全局旗标与目标级旗标
# 之后（同一条编译命令里 `-std=c++98 ... -std=c++14`，最后者生效），因此可覆盖
# 构建矩阵的全局 -std=c++98（实测 GCC/Clang 的 Makefiles 与 Ninja）。
# MSVC 无 -std 旗标：/std:c++14 由顶层 CMakeLists 统一给（见顶层 MSVC 段），
# 这里不加旗标。2.8.12 即支持 set_source_files_properties 的 COMPILE_FLAGS。
function(cxx14_force_source_cxx14)
  if(MSVC)
    return()
  endif()
  foreach(_cxx14_src ${ARGN})
    get_source_file_property(_cxx14_src_flags "${_cxx14_src}" COMPILE_FLAGS)
    if(NOT _cxx14_src_flags)
      set(_cxx14_src_flags "")
    endif()
    string(REPLACE ";" " " _cxx14_src_flags "${_cxx14_src_flags}")
    set_source_files_properties("${_cxx14_src}" PROPERTIES
      COMPILE_FLAGS "${_cxx14_src_flags} -std=c++14")
  endforeach()
  unset(_cxx14_src_flags)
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

# ---------------------------------------------------------------------------
# 构建层基线（铁面测试规则：测试源码与 tests/CMakeLists.txt 不得写编译器/平台
# 条件、测试专用旗标或宏注入；必要的基线旗标/能力探测集中在构建层 helper）。
# ---------------------------------------------------------------------------

# cxx14_apply_test_baseline(<test-target>)
# 测试目标级编译器基线（只影响测试 TU，不改变库/测试源码、不按测试内容分支）：
#   * MSVC：C++98 动态异常规范（operator new(...) throw(std::bad_alloc)）在
#     /std:c++14 下被忽略 → C4290，/WX 升级为 C2220；C++98 标准语义是测试输入，
#     故基线关 C4290；
#   * GNU < 4.6：-O2 下旧 GCC 对测试里的 std::list 节点指针强转 + 库算法内联误报
#     strict-aliasing，基线关该优化（GCC 4.9+/Clang/MSVC 不复现）；
#   * Clang（含 Windows LLP64 目标）：C99 定宽 64 位宏在 C++98 严格档下展开
#     long long 触发 -Wc++11-long-long；基线关该告警；
#   * Clang >= 16：用户提供拷贝赋值 + 隐式拷贝构造触发
#     -Wdeprecated-copy-with-user-provided-copy（库头以私有 operator= 近似 C++11
#     =delete，属既有 C++98 表达边界）；基线关该告警。
# 这些是构建层基线，与测试内容/断言无关；记录见 docs/验证 1.1.5 与 tests/README。
function(cxx14_apply_test_baseline target)
  if(MSVC)
    cxx14_target_compile_options(${target} /wd4290)
  elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
         AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 4.6)
    cxx14_target_compile_options(${target} -fno-strict-aliasing)
  elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    cxx14_target_compile_options(${target} -Wno-c++11-long-long)
    if(NOT CMAKE_CXX_COMPILER_VERSION VERSION_LESS 16)
      cxx14_target_compile_options(${target}
        -Wno-deprecated-copy-with-user-provided-copy)
    endif()
  endif()
endfunction()

# cxx14_detect_cxx14_language(<outvar>)
# C++14 语法能力探测（唯一的测试注册能力门）：真编译 C++14 语法片段，
# 非 MSVC 走 -std=c++14 且要求 __cplusplus >= 201402L；MSVC 无 -std 旗标
#（/std:c++14 由顶层统一给）。探测失败不报错，只决定是否注册 tests/cxx14/。
# 本函数属构建层；tests/CMakeLists.txt 只读取结果做语言模式注册。
function(cxx14_detect_cxx14_language outvar)
  set(_ok FALSE)
  include(CheckCXXSourceCompiles)
  set(_saved_required_flags "${CMAKE_REQUIRED_FLAGS}")
  set(_saved_quiet "${CMAKE_REQUIRED_QUIET}")
  set(CMAKE_REQUIRED_QUIET TRUE)
  if(MSVC)
    set(_probe "
template <typename T>
constexpr T std14_probe_value = T(3);
int main()
{
    auto identity = [](auto value) { return value; };
    return identity(std14_probe_value<int>) - 3;
}
")
  else()
    set(CMAKE_REQUIRED_FLAGS "-std=c++14")
    set(_probe "
#if __cplusplus < 201402L
#error \"C++14 standard mode required\"
#endif
template <typename T>
constexpr T std14_probe_value = T(3);
int main()
{
    auto identity = [](auto value) { return value; };
    return identity(std14_probe_value<int>) - 3;
}
")
  endif()
  check_cxx_source_compiles("${_probe}" CXX14_STD14_LANGUAGE_PROBE_RESULT)
  if(CXX14_STD14_LANGUAGE_PROBE_RESULT)
    set(_ok TRUE)
  endif()
  set(CMAKE_REQUIRED_FLAGS "${_saved_required_flags}")
  set(CMAKE_REQUIRED_QUIET "${_saved_quiet}")
  unset(_probe)
  set(${outvar} ${_ok} PARENT_SCOPE)
endfunction()

# cxx14_python_gate_env(<outvar>)
# 门禁测试子进程的 UTF-8 环境（仓库路径含中文 / CTest 默认 LC_CTYPE=C 时，
# Python 3 文件系统编码退化为 ascii 会在临时 TU 路径上抛 UnicodeEncodeError）。
# 逐个候选 locale 用真实 Python 实测 sys.getfilesystemencoding()，只采用真
# UTF-8；不修改构建产物，只设置门禁测试进程环境。
function(cxx14_python_gate_env outvar)
  set(_env "PYTHONIOENCODING=utf-8")
  if(UNIX AND Python3_EXECUTABLE)
    foreach(_loc C.UTF-8 C.utf8 en_US.utf8 en_US.UTF-8)
      execute_process(
        COMMAND sh -c "LC_ALL=${_loc} '${Python3_EXECUTABLE}' -c 'import sys;sys.stdout.write(sys.getfilesystemencoding())'"
        OUTPUT_VARIABLE _fsenc ERROR_QUIET RESULT_VARIABLE _fsenc_rc)
      if(_fsenc MATCHES "^[Uu][Tt][Ff]-8$")
        list(APPEND _env "LC_ALL=${_loc}")
        break()
      endif()
    endforeach()
  endif()
  set(${outvar} "${_env}" PARENT_SCOPE)
endfunction()
