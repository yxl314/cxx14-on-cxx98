# =============================================================================
# tests/CMakeLists.txt —— 全部测试与门禁（唯一测试描述文件）
#
# 标准模块化布局里 tests/ 只有一个 CMakeLists.txt（不按模块再分子目录），
# 目录约定（GLOB 自动注册，加测试不需要改本文件）：
#   tests/unit/<module>/<name>_test.cpp           公开模块单元测试（-std=c++98）
#   tests/unit/<module>/oracle/<name>_stdref.cpp  双标准 oracle 参考侧（-std=c++14）
#   tests/integration/phase2/*_test.cpp           Phase 2 集成测试（cxx14_integration）
#   tests/integration/composite/**               旧语料/对抗探针（infra 单列）
#   tests/negative/<module>/*.cpp                「必须编译失败」负向用例
#   tests/gcc/fail_lib_repros/*.cpp              GCC 6.4 缺陷最小复现
#   tests/msvc/、tests/win32/                    平台专用资产（不参与通用编译）
#
# 依赖变量（顶层 CMakeLists.txt 定义）：
#   CXX14_REPO_ROOT / CXX14_INCLUDE_DIR / CXX14_TESTS_DIR / CXX14_TOOLS_DIR /
#   CXX14_THIRD_PARTY_DIR / CXX14_PUBLIC_MODULES / CXX14_UMBRELLA_MODULE
#
# 门禁脚本统一用 --repo ${CXX14_REPO_ROOT}（脚本内部约定 repo 下有
# include/cxx14、tests、tools 三个入口，与新的顶层布局一致）。
# =============================================================================

enable_testing()

# ---------------------------------------------------------------------------
# GoogleTest 1.8.1 —— 最后一个支持 C++98 的版本（third_party/googletest）
#
# 以源码形式编译为两个静态库：
#   cxx14_gtest      gtest-all.cc
#   cxx14_gtest_main gtest_main.cc（提供 main，测试 TU 只写 TEST()）
# 第三方头按 SYSTEM 引入，避免 -Wall/-Wextra/-pedantic 噪声；gtest 自身用 -w
# 编译（1.8.1 在 C++98 下仍有 anonymous variadic macro 扩展警告）。
# ---------------------------------------------------------------------------
set(CXX14_GTEST_DIR "${CXX14_THIRD_PARTY_DIR}/googletest")
if(NOT EXISTS "${CXX14_GTEST_DIR}/src/gtest-all.cc")
  message(FATAL_ERROR "缺少 C++98 版 GoogleTest：${CXX14_GTEST_DIR}")
endif()

# MSVC 测试目录级口径（task-55，documented 平台限制，非缺陷放行）：
#   * _CRT_SECURE_NO_WARNINGS：测试刻意用可移植 C89 fopen/getenv（integration
#     composite 用例），MSVC 的"建议 fopen_s"属 CRT 弃用策略，不是缺陷；
#   * /wd4290：C++98 替换 operator new 必须写 throw(std::bad_alloc)（标准
#     [new.delete] 要求与 <new> 声明同异常规格，g++4.4 不写直接硬错）；MSVC
#     忽略非空异常规范并给信息性 C4290，属平台限制。
if(MSVC)
  add_definitions(-D_CRT_SECURE_NO_WARNINGS)
  add_compile_options(/wd4290)
endif()

# 32 位 i386 等目标：8 字节 __atomic_* 需 libatomic（顶层探测结果；内联可用时为空）
if(CXX14_ATOMIC_LIBRARY)
  link_libraries(${CXX14_ATOMIC_LIBRARY})
  # i386 ABI 下 8 字节对象对齐为 4，clang 会对 8 字节原子给
  # -Watomic-alignment（性能提示，平台事实而非缺陷）；仅在"需 libatomic"的
  # 32 位目标上关闭该提示（64 位/i686+ 内联时不触发，不受影响）。
  if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-Wno-atomic-alignment)
  endif()
endif()

# 旧 GCC（4.4/4.5）交叉编译 gtest 1.8 头时 -Warray-bounds 在 gtest.h:1444 产生
# 假阳性（third_party 头不可改，SYSTEM 包含在 gcc4.4 上仍报）；仅旧 GCC 的
# 测试目标关闭该单类告警（现代编译器不受影响）。
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
   AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 4.6)
  add_compile_options(-Wno-array-bounds)
endif()

# 显式 SKIP 占位用例（task-55）：平台不可运行的校验仍注册同名 CTest，
# 运行时打印可审计原因并以退出码 77 标记 CTest `Skipped`（不伪造 Passed，
# 也不是 Failed；反假绿门禁可看到"该门禁已被显式登记"）。仅由平台条件分支
# 调用（如 if(MSVC)），原因集中在调用点、不进 allowlist 文件。
function(cxx14_add_skip_test name reason)
  cxx14_add_test_command(${name} ${Python3_EXECUTABLE}
    "${CXX14_TOOLS_DIR}/gate_skip.py" --gate "${name}" --reason "${reason}")
  set_tests_properties(${name} PROPERTIES TIMEOUT 60 SKIP_RETURN_CODE 77)
endfunction()

add_library(cxx14_gtest STATIC "${CXX14_GTEST_DIR}/src/gtest-all.cc")
cxx14_set_cxx_standard(cxx14_gtest 98)
target_include_directories(cxx14_gtest SYSTEM PUBLIC
  "${CXX14_GTEST_DIR}/include" "${CXX14_GTEST_DIR}")
cxx14_link_threads(cxx14_gtest)
if(MSVC)
  cxx14_target_compile_options(cxx14_gtest /w)
else()
  cxx14_target_compile_options(cxx14_gtest -w)
endif()
# task-43：-fno-rtti 消费 TU 与带 RTTI 的 gtest 库混链时，UBSan vptr 检查会在
# gtest 工厂对象上误报 invalid vptr（vtable 无 RTTI 元数据）；仅第三方 gtest
# 关闭 vptr 粒度检查，ASan/UBSan 其余检查与被测库/测试代码保持开启。
if(NOT MSVC AND CMAKE_CXX_FLAGS MATCHES "sanitize"
   AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  cxx14_target_compile_options(cxx14_gtest -fno-sanitize=vptr)
endif()

add_library(cxx14_gtest_main STATIC "${CXX14_GTEST_DIR}/src/gtest_main.cc")
cxx14_set_cxx_standard(cxx14_gtest_main 98)
target_link_libraries(cxx14_gtest_main PUBLIC cxx14_gtest)

# ---------------------------------------------------------------------------
# 测试专用 POSIX 兼容层（仅 MSVC）：tests/msvc/{pthread.h,sys/time.h}
#
# 库本体在 MSVC 上走自身 Win32 concurrency backend（detail/platform/os/win32/），
# 不经过该兼容层；兼容层只给“测试源码自己用 pthread / sys-time 起线程做握手”
# 的用例提供最小 cl.exe 可编译实现（11 个受影响用例，逐项语义边界见
# tests/msvc/README.md「掩盖的平台差异」表）。
#
# 处理规则（零跳过、零白名单）：
#   * 只有 MSVC 且测试源码确实 `#include <pthread.h>/<sys/time.h>/<unistd.h>`
#     时，才把 tests/msvc 加进该测试 TU 的 include 路径；非 MSVC 走真实系统头；
#   * 这些用例显式标 `win32-emulation`（LABELS=cxx14_win32_emulation），在
#     MSVC 上不再带 `cxx14_public`：其 PASS 只代表“在 Win32 模拟层上的行为”，
#     不得计入 POSIX/公开矩阵通过；测试照常注册、照常真实执行，不跳过；
#   * 分类按源码 include 自动推导（不是放行名单）：新用例只要 include 这些头
#     就自动进入 emulation 单列；漏标会表现为该用例编译失败（MSVC 无系统头），
#     不会被静默放过。
# ---------------------------------------------------------------------------
set(CXX14_MSVC_TEST_COMPAT_DIR "${CXX14_TESTS_DIR}/msvc")

function(cxx14_test_uses_win32_emulation src out_var)
  set(${out_var} FALSE PARENT_SCOPE)
  if(NOT MSVC)
    return()
  endif()
  # 除测试 TU 本身外，还要沿「本地 #include "x.hpp"」递归扫描它引用的 helper 头：
  # 真实用例把 POSIX 依赖封装在 *.hpp/*.inc 里（例如
  # tests/unit/atomic/oracle/atomic_contention_matrix.hpp 直接 include
  # <pthread.h>），只扫 .cpp 会漏判 → C1083（win11 实测）。
  # 注意：只沿**实际 include 链**走，不能按目录 GLOB —— 同目录的共享 helper 会被
  # 无关 TU 误判成 win32-emulation（win11 实测 public 数从 226 掉到 178）。
  get_filename_component(_cxx14_compat_dir "${src}" DIRECTORY)
  set(_cxx14_compat_oracle "${_cxx14_compat_dir}/oracle")
  set(_cxx14_compat_queue "${src}")
  set(_cxx14_compat_seen "")
  while(_cxx14_compat_queue)
    list(GET _cxx14_compat_queue 0 _cxx14_compat_cur)
    list(REMOVE_AT _cxx14_compat_queue 0)
    list(APPEND _cxx14_compat_seen "${_cxx14_compat_cur}")
    file(STRINGS "${_cxx14_compat_cur}" _cxx14_compat_include_lines REGEX
         "#[ \t]*include[ \t]*[<\"](pthread|sys/time|unistd)\\.h[>\"]")
    if(_cxx14_compat_include_lines)
      set(${out_var} TRUE PARENT_SCOPE)
      return()
    endif()
    file(STRINGS "${_cxx14_compat_cur}" _cxx14_compat_local_incs REGEX
         "#[ \t]*include[ \t]*\"[^\"]+\"")
    foreach(_cxx14_compat_inc ${_cxx14_compat_local_incs})
      string(REGEX REPLACE ".*\"([^\"]+)\".*" "\\1" _cxx14_compat_name
             "${_cxx14_compat_inc}")
      foreach(_cxx14_compat_root "${_cxx14_compat_dir}" "${_cxx14_compat_oracle}")
        if(EXISTS "${_cxx14_compat_root}/${_cxx14_compat_name}")
          list(FIND _cxx14_compat_seen "${_cxx14_compat_root}/${_cxx14_compat_name}"
               _cxx14_compat_seen_idx)
          list(FIND _cxx14_compat_queue "${_cxx14_compat_root}/${_cxx14_compat_name}"
               _cxx14_compat_queue_idx)
          if(_cxx14_compat_seen_idx EQUAL -1 AND _cxx14_compat_queue_idx EQUAL -1)
            list(APPEND _cxx14_compat_queue
                 "${_cxx14_compat_root}/${_cxx14_compat_name}")
          endif()
        endif()
      endforeach()
    endforeach()
  endwhile()
endfunction()

# ---------------------------------------------------------------------------
# P0-1（task-121）：双标准 oracle 参考侧的 C++14 能力探测（R18 修复）
#
# 旧实现用 `list(FIND CMAKE_CXX_COMPILE_FEATURES cxx_std_14 ...)` 判断编译器
# 是否支持 C++14：`cxx_std_14` 元特性是 CMake 3.8 才引入的，CMake 2.8–3.7 的
# CMAKE_CXX_COMPILE_FEATURES 里**没有**它；同时 `cxx14_set_cxx_standard(target
# 14)` 在 CMake 2.8 上直接 FATAL_ERROR。于是 ubuntu16（CMake 3.5 + g++5.4，
# 编译器明明支持 `-std=c++14`）与 centos6（CMake 2.8/3.6 + g++-9）上 35 个
# stdref 参考侧被全部 SKIP，而被测 TU 无条件引用 `*_oracle_std_cases()` →
# 36 个 undefined reference（ubuntu16 public 165/203）。
#
# 修复：改为**编译器能力探测**（真实 try_compile 一段 C++14 代码，不猜 CMake
# 版本）；老 CMake 也用手动标准旗标构建参考侧。只有编译器真的没有 C++14 模式
# （如 centos6 系统 g++4.4.7）才明确 SKIP，且 SKIP 时整测试不注册（避免悬空
# extern 链接失败；此前的“SKIP 参考侧但注册被测 TU”是 bug 根因）。
# ---------------------------------------------------------------------------
include(CheckCXXSourceCompiles)
unset(CXX14_ORACLE_STDREF_SUPPORTED CACHE)
if(MSVC)
  # task-168：MSVC 在 /std:c++14 下 __cplusplus 仍是 199711L（除非 /Zc:__cplusplus）。
  # 共享 oracle 用例头用 `#if __cplusplus >= 201103L` 切换 cxx14/C++98 与 std/C++14
  # 两侧；缺 /Zc:__cplusplus 时参考侧（stdref TU）误走 C++98 分支 → 引用
  # <cxx14/...>（参考侧无 repo include → C1083）或两侧都跑 cxx14 实现（oracle 语义
  # 失效）。/Zc:__cplusplus 让参考侧真正走 C++14 `std::` 分支。
  # 注意：必须是 **CMake 列表**（分号分隔），否则 target_compile_options 会把
  # 整串当一个选项 → flags.make 里写成 "/std:c++14 /Zc:__cplusplus" 单参数，
  # cl 不认、/Zc:__cplusplus 不生效（win11 实测 C1083 依旧）。
  set(_cxx14_oracle_flags /std:c++14 /Zc:__cplusplus)
  # task-167：MSVC 的 cl 默认按本地代码页（936/GBK）解码源文件；oracle 用例表/
  # 资产含中文注释。CMAKE_REQUIRED_FLAGS 不继承 CMAKE_CXX_FLAGS（全局 /utf-8
  # 只在正式目标上），探测命令必须与正式构建同口径显式带 /utf-8，否则 GBK
  # 解码中文产生 C4819/C2143 → 探测误判失败 → oracle 测试被静默 SKIP
  # （win11 v4 实测：public 注册数 219→217，unique_ptr/weak_ptr 两个 oracle 测试消失）。
else()
  set(_cxx14_oracle_flags -std=c++14)
endif()
# 供 CMAKE_REQUIRED_FLAGS / 资产探测 / 日志用的字符串形式（空格分隔）；
# CXX14_ORACLE_STDREF_FLAG 保持列表形式供 target_compile_options 逐项传给 cl。
string(REPLACE ";" " " _cxx14_oracle_flag "${_cxx14_oracle_flags}")
if(MSVC)
  set(_cxx14_oracle_required_flags "${_cxx14_oracle_flag} /utf-8")
else()
  set(_cxx14_oracle_required_flags "${_cxx14_oracle_flag}")
endif()
# 保存/恢复原 CMAKE_REQUIRED_FLAGS（不污染后续 check_* / try_compile 探测）。
set(_cxx14_saved_required_flags "${CMAKE_REQUIRED_FLAGS}")
set(CMAKE_REQUIRED_FLAGS "${_cxx14_oracle_required_flags}")
# 泛型 lambda 是 C++14 语言特性：能编过即说明编译器真实进入 C++14 模式
# （也顺带验证标准旗标被接受；g++4.4.7 的 `-std=c++14` 会直接报错）。
check_cxx_source_compiles("
int main()
{
  auto __f = [](auto __x) { return __x; };
  return __f(0);
}" CXX14_ORACLE_STDREF_SUPPORTED)
set(CMAKE_REQUIRED_FLAGS "${_cxx14_saved_required_flags}")
unset(_cxx14_saved_required_flags)
if(CXX14_ORACLE_STDREF_SUPPORTED)
  set(CXX14_ORACLE_STDREF_FLAG "${_cxx14_oracle_flags}")
  message(STATUS "oracle stdref：C++14 参考侧启用（${_cxx14_oracle_flag}，不依赖 CMake 版本）")
else()
  set(CXX14_ORACLE_STDREF_FLAG "")
  message(STATUS "oracle stdref：编译器无可用 C++14 模式，参考侧明确 SKIP（不注册 oracle 用例，见下）")
endif()

# ---------------------------------------------------------------------------
# task-76（v8.3.1）：C++11「消费方言」测试能力探测
#
# 库自身测试按 -std=c++98 交付（centos6 gcc4.4.7/clang3.4.2 基线）；但真实消
# 费方按 C++11/14 编译本库头，需要 1 个真实 C++11 模式的守卫 TU。这里与 oracle
# stdref 同样用**编译器能力探测**（真实 try_compile，不猜 CMake 版本）：编译器
# 无可用 C++11 模式时明确 SKIP 且**不注册** consumer 用例；tools/fake_green_guard.py
# 对同名源做同口径按能力跳过（否则 centos6 上会误判「源未登记」为假绿）。
# MSVC 无 /std:c++11：按其第一个含 C++11 语义的档位 /std:c++14（与 oracle 同口径）。
# ---------------------------------------------------------------------------
unset(CXX14_CONSUMER_CXX11_SUPPORTED CACHE)
if(MSVC)
  set(_cxx14_consumer11_flags /std:c++14 /Zc:__cplusplus)
else()
  set(_cxx14_consumer11_flags -std=c++11)
endif()
string(REPLACE ";" " " _cxx14_consumer11_flag "${_cxx14_consumer11_flags}")
set(_cxx14_saved_required_flags "${CMAKE_REQUIRED_FLAGS}")
if(MSVC)
  set(CMAKE_REQUIRED_FLAGS "${_cxx14_consumer11_flag} /utf-8")
else()
  set(CMAKE_REQUIRED_FLAGS "${_cxx14_consumer11_flag}")
endif()
# 探测代码同时使用 C++11 的：trailing-return type、char16_t/char32_t、static_assert
# （这正是消费方言守卫要验证的三类语言设施；g++4.4.7 的 -std=c++11 直接被拒）。
check_cxx_source_compiles("
int main()
{
  auto __f = [](int __x) -> decltype(__x) { return __x; };
  char16_t __c16 = u'A';
  char32_t __c32 = U'A';
  static_assert(sizeof(__c16) == 2, \"char16_t\");
  static_assert(sizeof(__c32) == 4, \"char32_t\");
  return __f(0) + static_cast<int>(__c16) + static_cast<int>(__c32);
}" CXX14_CONSUMER_CXX11_SUPPORTED)
set(CMAKE_REQUIRED_FLAGS "${_cxx14_saved_required_flags}")
unset(_cxx14_saved_required_flags)
if(CXX14_CONSUMER_CXX11_SUPPORTED)
  set(CXX14_CONSUMER_CXX11_FLAG "${_cxx14_consumer11_flags}")
  message(STATUS "consumer dialect：C++11 消费方言测试启用（${_cxx14_consumer11_flag}）")
else()
  set(CXX14_CONSUMER_CXX11_FLAG "")
  message(STATUS "consumer dialect：编译器无可用 C++11 模式，消费方言测试明确 SKIP（不注册 consumer_dialect_test.cpp）")
endif()
set(CXX14_CONSUMER_SKIPPED_COUNT 0)
set(CXX14_ORACLE_SKIPPED_COUNT 0)
# task-143：POSIX/__sync_* 专属用例在 MSVC 上不注册（MSVC 无 __sync_* 内建，
# 平台后端选择是文档化 #error）。逐条打印 SKIP 行 + 末尾汇总，不静默。
set(CXX14_POSIX_ONLY_SKIPPED_COUNT 0)

# 注册一个 gtest 测试 TU：scope=public（18 公开模块矩阵）/ infra（legacy 语料/门禁）。
#
# Phase 0 测试重写（task-45）约定 —— 模块任务只往目录丢文件，不改 CMakeLists：
#   tests/unit/<模块>/<name>_test.cpp           gtest 用例（-std=c++98 编译）
#   tests/unit/<模块>/oracle/<name>_stdref.cpp  可选 std:: 参考侧：自动生成
#       STATIC 库并用 -std=c++14 编译，再链接进同名测试目标 → 双标准 oracle
#       差分（被测 cxx14 侧 C++98、参考侧 C++14，运行期比对）
#   tests/unit/<模块>/oracle/**                 整目录自动加入被测 TU 的 include
#       路径；允许任意 .hpp/.inc（oracle 子目录是路径白名单，不需要人工清单）
# 命名约定：<name>_test.cpp <-> oracle/<name>_stdref.cpp（<name> 去掉 _test 后缀）。
# 老环境（CMake 2.8 / 编译器不支持 C++14）自动跳过参考侧并打印 SKIP；被测 TU
# 仍按 C++98 注册，保持 C++98 交付口径。
function(cxx14_add_gtest_test src scope)
  file(RELATIVE_PATH rel "${CXX14_TESTS_DIR}" "${src}")
  string(REGEX REPLACE "/" "_" name "${rel}")
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  set(target "cxx14_test_${name}")

  # ---- POSIX/__sync_* 专属用例（task-143） ----
  # 强制 sync 后端的 TU 在 MSVC 上没有可用的 __sync_* 内建（atomic_backend.hpp 的
  # 文档化 #error），源文件已按平台编译为空 TU；CMake 侧同时明确 SKIP 注册，
  # 避免“空测试”被误计入公开矩阵（MSVC 的 _Interlocked* 后端等价覆盖见
  # atomic_backend_default_test.cpp 的 MsvcInterlockedBackendContract）。
  if(MSVC)
    file(STRINGS "${src}" _cxx14_force_sync_lines REGEX
         "#[ \t]*define[ \t]+CXX14_FORCE_SYNC_BACKEND")
    if(_cxx14_force_sync_lines)
      math(EXPR _posix_skipped "${CXX14_POSIX_ONLY_SKIPPED_COUNT} + 1")
      set(CXX14_POSIX_ONLY_SKIPPED_COUNT "${_posix_skipped}" PARENT_SCOPE)
      message(STATUS "SKIP POSIX 专属用例（MSVC 无 __sync_* 内建）：${target}")
      return()
    endif()
  endif()

  # ---- 双标准 oracle 差分参考侧（Phase 0 通用机制） ----
  get_filename_component(_src_dir "${src}" DIRECTORY)
  get_filename_component(_src_stem "${src}" NAME_WE)

  # ---- task-76：C++11 消费方言用例（仅编译器支持 C++11 模式时注册） ----
  # centos6 gcc4.4.7 / clang3.4.2 无 -std=c++11 → 明确 SKIP 且整测试不注册；
  # tools/fake_green_guard.py 按同一能力跳过对账，不判「源被静默丢弃」。
  if(_src_stem MATCHES "consumer_dialect")
    if(NOT CXX14_CONSUMER_CXX11_SUPPORTED)
      math(EXPR _skipped "${CXX14_CONSUMER_SKIPPED_COUNT} + 1")
      set(CXX14_CONSUMER_SKIPPED_COUNT "${_skipped}" PARENT_SCOPE)
      message(STATUS "SKIP 消费方言用例（编译器无 C++11 模式）：${target}")
      return()
    endif()
  endif()

  string(REGEX REPLACE "_test$" "" _oracle_base "${_src_stem}")
  set(_oracle_dir "${_src_dir}/oracle")
  set(_oracle_stdref "")
  if(IS_DIRECTORY "${_oracle_dir}")
    set(_oracle_candidate "${_oracle_dir}/${_oracle_base}_stdref.cpp")
    if(EXISTS "${_oracle_candidate}")
      set(_oracle_stdref "${_oracle_candidate}")
    endif()
  endif()
  # clang + libstdc++ 的 std::atomic::is_lock_free() 在 C++14 参考侧会降级为
  # libatomic 调用（__atomic_is_lock_free）——32 位目标与部分 -O 配置必然触发，
  # 表现为 oracle stdref 静态库链接时 undefined reference（task-51 实测：
  # clang14/18 -O2 x86_64 阻断全部 clang 64 位配置）。用真实编译+链接探测
  # 判定当前工具链是否自足（gcc/g++ 内联 → 不加多余依赖），不自足时给
  # oracle 参考侧测试目标链接 libatomic。不按编译器名/架构硬编码。
  set(CXX14_ORACLE_ATOMIC_LIBS "")
  if(NOT MSVC)
    include(CheckCXXSourceCompiles)
    unset(CXX14_ORACLE_ATOMIC_LINKS CACHE)
    set(CMAKE_REQUIRED_FLAGS "-std=c++14")
    check_cxx_source_compiles("#include <atomic>
int main() { std::atomic<long long> __a(0); return __a.is_lock_free() ? 0 : 1; }"
      CXX14_ORACLE_ATOMIC_LINKS)
    unset(CMAKE_REQUIRED_FLAGS)
    if(NOT CXX14_ORACLE_ATOMIC_LINKS)
      find_library(CXX14_ORACLE_ATOMIC_LIB atomic)
      if(CXX14_ORACLE_ATOMIC_LIB)
        set(CXX14_ORACLE_ATOMIC_LIBS "${CXX14_ORACLE_ATOMIC_LIB}")
        message(STATUS "oracle stdref：std::atomic 需 libatomic（${CXX14_ORACLE_ATOMIC_LIB}），已为参考侧测试目标链接")
      else()
        message(WARNING "oracle stdref：std::atomic 链接不自足且未找到 libatomic（clang + libstdc++ 需 -latomic）")
      endif()
    endif()
  endif()

  set(_oracle_lib "")
  if(_oracle_stdref)
    if(NOT CXX14_ORACLE_STDREF_SUPPORTED)
      # 编译器没有 C++14 模式：参考侧无法构建，任何 *_stdref 配对用例都可能
      # 悬空链接（C-API 符号名可能由 token-pasting 宏生成，文本扫描不可靠）。
      # 按「明确 SKIP」处理：该 oracle 用例整测试不注册，逐条打印可审计原因。
      math(EXPR _skipped "${CXX14_ORACLE_SKIPPED_COUNT} + 1")
      set(CXX14_ORACLE_SKIPPED_COUNT "${_skipped}" PARENT_SCOPE)
      message(STATUS "SKIP oracle 用例（编译器无 C++14 参考侧）：${target}")
      return()
    else()
      # ---- 资产级 C++14 可编译性探测 ----
      # 参考侧用例表可能用到比本机 std 实现更新的库设施（真实例：C++17 的
      # shared_ptr<T[]> 与 allocator_traits::is_always_equal 在 GCC 5.4 的
      # libstdc++ 上不可用；libc++ 的 shared_ptr<T[]> 也仅 C++17 提供）。
      # 这里逐资产真实语法检查：不兼容时明确 SKIP 整个 oracle 用例并打印
      # 诊断首行，避免“一个资产编译失败打断全量 build”（旧行为）。
      set(_oracle_probe_ok TRUE)
      set(_oracle_diag "")
      if(MSVC)
        # 注意：cl 的 /Zs 只是“语法检查”，不在模板实例化阶段做语义检查，
        # 会漏掉 C2440 一类的真实错误（win11 实测）。必须真实编译成 .obj。
        set(_oracle_probe_obj
            "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/oracle_probe_${name}.obj")
        execute_process(
          # task-167：/utf-8 必须与正式构建同口径（资产含中文注释；cl 默认
          # GBK 解码会 C4819/C2143 → 资产探测误判失败 → oracle 测试被 SKIP）。
          # 注意 execute_process 同样不继承 CMAKE_CXX_FLAGS，必须显式给。
          COMMAND ${CMAKE_CXX_COMPILER} /nologo /std:c++14 /Zc:__cplusplus /utf-8 /c
                  /I "${_oracle_dir}"
                  /Fo${_oracle_probe_obj} "${_oracle_stdref}"
          RESULT_VARIABLE _oracle_probe_rc
          OUTPUT_VARIABLE _oracle_probe_out
          ERROR_VARIABLE _oracle_probe_err)
        file(REMOVE "${_oracle_probe_obj}")
      else()
        execute_process(
          COMMAND ${CMAKE_CXX_COMPILER} ${CXX14_ORACLE_STDREF_FLAG} -fsyntax-only
                  -I "${_oracle_dir}"
                  "${_oracle_stdref}"
          RESULT_VARIABLE _oracle_probe_rc
          OUTPUT_VARIABLE _oracle_probe_out
          ERROR_VARIABLE _oracle_probe_err)
      endif()
      if(NOT _oracle_probe_rc EQUAL 0)
        set(_oracle_probe_ok FALSE)
        string(REGEX MATCH "[^\n]*error[^\n]*" _oracle_diag "${_oracle_probe_err}")
        string(SUBSTRING "${_oracle_diag}" 0 200 _oracle_diag)
      endif()
      if(NOT _oracle_probe_ok)
        math(EXPR _skipped "${CXX14_ORACLE_SKIPPED_COUNT} + 1")
        set(CXX14_ORACLE_SKIPPED_COUNT "${_skipped}" PARENT_SCOPE)
        message(STATUS "SKIP oracle 用例（参考侧资产在本机 std 实现上不可编）：${target} :: ${_oracle_diag}")
        return()
      endif()
      set(_oracle_lib "cxx14_oracle_${name}_std")
      add_library(${_oracle_lib} STATIC "${_oracle_stdref}")
      if(CXX14_ORACLE_ATOMIC_LIBS)
        target_link_libraries(${_oracle_lib} PUBLIC ${CXX14_ORACLE_ATOMIC_LIBS})
      endif()
      # 标准旗标用上面探测得到的那一个：CMake 2.8 没有 CXX_STANDARD 支持，
      # CMake 3.5 的 cxx_std_14 元特性检测不可用；统一用编译器旗标保证
      # 2.8/3.5/3.22/4.x 行为一致（GNU/Clang `-std=c++14`，MSVC `/std:c++14`）。
      cxx14_target_compile_options(${_oracle_lib} ${CXX14_ORACLE_STDREF_FLAG})
      target_include_directories(${_oracle_lib} PRIVATE "${_oracle_dir}")
      if(MSVC)
        cxx14_target_compile_options(${_oracle_lib} /W4 /utf-8)
      else()
        cxx14_target_compile_options(${_oracle_lib} -Wall -Wextra -pedantic)
      endif()
    endif()
  endif()

  # ---- task-43：跨 TU 编译档回归（只按文件名后缀生效，其他模块零影响） ----
  #   <base>_no_rtti_test.cpp + 同目录 <base>_rtti_tu*.cpp
  #       主 TU 用 -fno-rtti（MSVC /GR-）编译；伴生 TU 按默认（RTTI 开）编成
  #       静态库后链接 → 真实覆盖“RTTI TU 产 type_info、-fno-rtti TU 消费”。
  #   <base>_mixed_std_test.cpp + 同目录 <base>_std_tu*.cpp
  #       主 TU 保持 C++98；伴生 TU 用 CXX14_ORACLE_STDREF_FLAG（C++14）编译
  #       后链接 → TYPEINDEX-002 混合标准 ODR 回归入口（编译器无 C++14 模式
  #       时整用例明确 SKIP，与 oracle 参考侧同口径）。
  set(_cxx14_xtu_libs "")
  if(_src_stem MATCHES "^(.+)_fno_rtti_test$")
    # 伴生 TU 以 .inc 资产存放于 oracle/（test_scope_matrix 白名单：oracle/ 内
    # .cpp 只允许 <name>_stdref.cpp），configure_file 复制到构建目录后编库，
    # 不往公开模块顶层新增未登记资产。
    set(_cxx14_xtu_gen "")
    file(GLOB _cxx14_xtu_tpls "${_src_dir}/oracle/${_oracle_base}_rtti_tu*.inc")
    foreach(_cxx14_tpl ${_cxx14_xtu_tpls})
      get_filename_component(_cxx14_tpl_name "${_cxx14_tpl}" NAME_WE)
      set(_cxx14_gen_cpp
        "${CMAKE_CURRENT_BINARY_DIR}/cxx14_xtu_${name}_${_cxx14_tpl_name}.cpp")
      configure_file("${_cxx14_tpl}" "${_cxx14_gen_cpp}" COPYONLY)
      list(APPEND _cxx14_xtu_gen "${_cxx14_gen_cpp}")
    endforeach()
    if(_cxx14_xtu_gen)
      set(_cxx14_xtu_lib "cxx14_xtu_${name}_rtti")
      add_library(${_cxx14_xtu_lib} STATIC ${_cxx14_xtu_gen})
      cxx14_set_cxx_standard(${_cxx14_xtu_lib} 98)
      target_include_directories(${_cxx14_xtu_lib} PRIVATE
        "${_src_dir}/oracle" "${CXX14_INCLUDE_DIR}")
      if(NOT MSVC)
        cxx14_target_compile_options(${_cxx14_xtu_lib} -Wall -Wextra -pedantic)
      endif()
      list(APPEND _cxx14_xtu_libs ${_cxx14_xtu_lib})
    endif()
  elseif(_src_stem MATCHES "^(.+)_mixed_std_test$")
    if(NOT CXX14_ORACLE_STDREF_SUPPORTED)
      math(EXPR _skipped "${CXX14_ORACLE_SKIPPED_COUNT} + 1")
      set(CXX14_ORACLE_SKIPPED_COUNT "${_skipped}" PARENT_SCOPE)
      message(STATUS "SKIP 混合标准链接用例（编译器无 C++14 模式）：${target}")
      return()
    endif()
    set(_cxx14_xtu_gen "")
    file(GLOB _cxx14_xtu_tpls "${_src_dir}/oracle/${_oracle_base}_std_tu*.inc")
    foreach(_cxx14_tpl ${_cxx14_xtu_tpls})
      get_filename_component(_cxx14_tpl_name "${_cxx14_tpl}" NAME_WE)
      set(_cxx14_gen_cpp
        "${CMAKE_CURRENT_BINARY_DIR}/cxx14_xtu_${name}_${_cxx14_tpl_name}.cpp")
      configure_file("${_cxx14_tpl}" "${_cxx14_gen_cpp}" COPYONLY)
      list(APPEND _cxx14_xtu_gen "${_cxx14_gen_cpp}")
    endforeach()
    if(_cxx14_xtu_gen)
      set(_cxx14_xtu_lib "cxx14_xtu_${name}_std")
      add_library(${_cxx14_xtu_lib} STATIC ${_cxx14_xtu_gen})
      cxx14_target_compile_options(${_cxx14_xtu_lib} ${CXX14_ORACLE_STDREF_FLAG})
      target_include_directories(${_cxx14_xtu_lib} PRIVATE
        "${_src_dir}/oracle" "${CXX14_INCLUDE_DIR}")
      if(MSVC)
        cxx14_target_compile_options(${_cxx14_xtu_lib} /utf-8)
      else()
        cxx14_target_compile_options(${_cxx14_xtu_lib} -Wall -Wextra -pedantic)
      endif()
      list(APPEND _cxx14_xtu_libs ${_cxx14_xtu_lib})
    endif()
  endif()

  add_executable(${target} "${src}")
  # 签名级接口一致性探针（tests/api_probe/conformance.hpp，v8.3）：
  # 公开测试 TU 统一把 tests/ 加入 include 路径，探针文件用
  # `#include "api_probe/conformance.hpp"`；不影响被测库头路径。
  target_include_directories(${target} PRIVATE "${CXX14_TESTS_DIR}")
  if(_src_stem MATCHES "consumer_dialect")
    # C++11 消费方言 TU：用能力探测得到的旗标编译（不走 CXX_STANDARD 属性，
    # 与 oracle stdref 同口径，兼容 CMake 2.8）；C++98 交付基线不受影响。
    cxx14_target_compile_options(${target} ${CXX14_CONSUMER_CXX11_FLAG})
  else()
    cxx14_set_cxx_standard(${target} 98)
  endif()
  # 全量 warning 矩阵（v8.1 未来改进清单 #9 / 参考项目吸收）：测试 TU 不再
  # 豁免 -Wall -Wextra -pedantic —— 「全量构建 0 warning」覆盖公开测试、
  # oracle 参考侧、infra 语料，而不是只覆盖库本体。MSVC 口径不变（/W4 只给
  # 库目标；cl 的告警面与本项要求无关）。
  if(NOT MSVC)
    cxx14_target_compile_options(${target} -Wall -Wextra -pedantic)
    # task-50：老 clang（实测 3.8）`__has_warning` 对未知组误报为真 → 测试内
    # pragma 触发 -Wunknown-pragmas。根 CMakeLists 的真实 pragma 能力探测为
    # 不支持时，仅测试 TU 关闭该诊断（库头与真实代码告警不受影响）。
    if(NOT CXX14_PRAGMA_SELF_ASSIGN_SUPPORTED
       AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
      cxx14_target_compile_options(${target} -Wno-unknown-pragmas)
    endif()
  endif()
  # 已知测试假设告警（-O0/-O1 现代 gcc 静态分析误报）逐 TU 定点抑制：
  #   * 分配失败注入 TU 用 malloc 覆写全局 operator new（与 free 配对），
  #     gcc11 报 -Wmismatched-new-delete（测试刻意为之，非真实缺陷）；
  #   * Counted 析构里的 live 计数在容器销毁循环中被判定可能无符号回绕，
  #     gcc 报 -Waggressive-loop-optimizations（静态分析误报）。
  # 先探测编译器是否支持该诊断名，避免老工具链 -Wunknown-option；不全局关
  # 告警、不影响库头与真实代码告警面（仅这 4 个测试 TU）。
  if(NOT MSVC)
    include(CheckCXXCompilerFlag)
    if(_src_stem MATCHES "^(coverage_alloc_fail_test|smart_ptr_exception_paths_test|edge_cases_test|assoc_multimap_test)$")
      # assoc_multimap_test 额外命中 gcc 对 pair 比较（树节点内联）的
      # -Warray-bounds 静态分析假阳性（GCC PR；运行期 0 越界，ASan 干净）。
      check_cxx_compiler_flag("-Wno-array-bounds" CXX14_HAS_WNO_ARRAY_BOUNDS)
      if(CXX14_HAS_WNO_ARRAY_BOUNDS)
        cxx14_target_compile_options(${target} -Wno-array-bounds)
      endif()
      check_cxx_compiler_flag("-Wno-mismatched-new-delete" CXX14_HAS_WNO_MISMATCHED_NEW_DELETE)
      if(CXX14_HAS_WNO_MISMATCHED_NEW_DELETE)
        cxx14_target_compile_options(${target} -Wno-mismatched-new-delete)
      endif()
    endif()
    if(_src_stem STREQUAL "sequence_vector_extra_test")
      check_cxx_compiler_flag("-Wno-aggressive-loop-optimizations" CXX14_HAS_WNO_AGGRESSIVE_LOOP)
      if(CXX14_HAS_WNO_AGGRESSIVE_LOOP)
        cxx14_target_compile_options(${target} -Wno-aggressive-loop-optimizations)
      endif()
    endif()
  endif()
  if(_src_stem MATCHES "_fno_rtti_test$")
    # task-43：主 TU 必须真正关闭 RTTI（测试源码内 #error 二次固化）。
    if(MSVC)
      cxx14_target_compile_options(${target} /GR-)
    else()
      cxx14_target_compile_options(${target} -fno-rtti)
      # UBSan vptr 检查依赖 RTTI 元数据；-fno-rtti 的 TU 内 gtest 工厂
      # （gtest 库带 RTTI）会触发已知误报 invalid vptr。仅该目标关闭 vptr，
      # ASan/UBSan 其余检查保持开启（sanitizer 构建才加，普通构建不引入旗标）。
      if(CMAKE_CXX_FLAGS MATCHES "sanitize")
        cxx14_target_compile_options(${target} -fno-sanitize=vptr)
      endif()
    endif()
  endif()
  # type_traits 测试 TU 的「头文件 0 告警」硬门禁（task-41 FIND-TT-001 收口）：
  # GCC 5.4 上本头的 11 处 long long 拼写曾产生 -Wlong-long（pragma 无效、
  # __extension__ 不覆盖模板实参/typedef），修复为平台别名后，所有包含本头的
  # 测试 TU 在 gcc 4.4.7/5.4/11/15、clang 3.4/3.8/18/22 下都必须
  # -Wall -Wextra -pedantic 0 告警。这里用 -Werror 固化为构建期门禁（矩阵每
  # 平台自动复核），不全局关告警、不放宽其它模块；MSVC /W4 口径不同不并入。
  if(NOT MSVC)
    string(FIND "${rel}" "unit/type_traits/" _cxx14_tt_pos)
    if(_cxx14_tt_pos GREATER -1)
      cxx14_target_compile_options(${target} -Werror)
    endif()
  endif()
  # variadic 测试宏 TU 的「0 告警」硬门禁（task-47 V-01 收口）：
  # variadic_construct_test.cpp 的 0~8 元矩阵曾用匿名变参宏 + 空 __VA_ARGS__，
  # GCC ≤11 产生 -Wvariadic-macros/-Wpedantic（GCC 4.4.7 用 C99 措辞）；
  # 改固定元数宏族后本 TU 在 gcc 4.4.7/5.4/11/15、clang 3.4/3.8/22 下
  # -Wall -Wextra -pedantic 必须 0 告警，这里用 -Werror 固化进构建（矩阵每
  # 平台自动复核），不全局关告警、不放宽其它模块/TU。
  # 仅约束本 TU：variadic 其它 TU（tag/forward）会牵出库头在 clang 3.4 上的
  # 既有告警（detail/platform/arch/cache_line.hpp 的 -Wconstant-logical-operand，
  # 非本次变参宏面），按仓库既有「库头告警由库/矩阵 owner 收口」口径不并入本门禁。
  if(NOT MSVC)
    if(_src_stem STREQUAL "variadic_construct_test")
      cxx14_target_compile_options(${target} -Werror)
    endif()
  endif()
  target_link_libraries(${target} PRIVATE cxx14_smart_ptr cxx14_gtest_main)
  if(_cxx14_xtu_libs)
    target_link_libraries(${target} PRIVATE ${_cxx14_xtu_libs})
  endif()
  if(_oracle_lib)
    target_link_libraries(${target} PRIVATE ${_oracle_lib})
    # task-50：C++14 std::atomic 参考侧在无 __atomic_is_lock_free 内建的
    # 编译器（实测 clang 3.8）上需要 libatomic；根 CMakeLists 的
    # CXX14_STD_ATOMIC_LIBRARY 探测为“无需”时为空，避免多余链接。
    if(CXX14_STD_ATOMIC_LIBRARY)
      target_link_libraries(${target} PRIVATE ${CXX14_STD_ATOMIC_LIBRARY})
    endif()
  endif()
  if(IS_DIRECTORY "${_oracle_dir}")
    target_include_directories(${target} PRIVATE "${_oracle_dir}")
  endif()
  cxx14_link_threads(${target})
  # MSVC 上真正使用测试专用 POSIX 兼容层的用例：单独加该 include 路径并打
  # win32-emulation 单列标记（详见上面的说明块）。测试仍然 add_test 真实执行。
  cxx14_test_uses_win32_emulation("${src}" _win32_emulation)
  if(_win32_emulation)
    target_include_directories(${target} PRIVATE "${CXX14_MSVC_TEST_COMPAT_DIR}")
    message(STATUS "WIN32 win32-emulation: ${target}（测试专用 POSIX 兼容层，结果不计入公开矩阵）")
  endif()
  cxx14_add_test_target(${target} ${target})
  # 测试范围标签（Phase 0）：
  #   cxx14_public          18 公开模块矩阵（ctest -L cxx14_public）
  #   cxx14_module_<模块>   目录映射到的公开模块（伞头目录为 cxx14）
  #   cxx14_infra           非公开模块/infra 门禁（需显式开启）
  #   cxx14_legacy_corpus   旧语料（composite/cross/gcc；Phase 2 重写或外部语料，
  #                         不计入覆盖率分母与契约完成度）
  #   cxx14_win32_emulation 仅 MSVC：测试专用 POSIX 兼容层用例，不计入公开矩阵
  string(REGEX MATCH "^(unit|integration)/([^/]+)/" _scope_match "${rel}")
  if(_scope_match)
    set(_module "${CMAKE_MATCH_2}")
  else()
    set(_module "infra")
  endif()
  set_tests_properties(${target} PROPERTIES TIMEOUT 300)
  if(scope STREQUAL "public")
    if(_win32_emulation)
      cxx14_set_test_labels(${target} "cxx14_win32_emulation;cxx14_module_${_module}")
    else()
      cxx14_set_test_labels(${target} "cxx14_public;cxx14_module_${_module}")
    endif()
  elseif(scope STREQUAL "integration")
    # Phase 2 集成测试（复合日常调用线）：独立标签，不计入 18 单模块矩阵。
    cxx14_set_test_labels(${target} "cxx14_integration")
  else()
    set(_infra_labels "cxx14_infra")
    if(rel MATCHES "^integration/(composite|cross)/")
      set(_infra_labels "${_infra_labels};cxx14_legacy_corpus")
    endif()
    if(_win32_emulation)
      set(_infra_labels "${_infra_labels};cxx14_win32_emulation")
    endif()
    cxx14_set_test_labels(${target} "${_infra_labels}")
  endif()
endfunction()

  # -------------------------------------------------------------------------
  # 公开模块测试（Phase 0 测试重写，task-45）：GLOB 自动发现，模块任务永远
  # 不需要改 CMakeLists —— 往 tests/unit/<模块>/ 丢 <name>_test.cpp 即可。
  # 目录即映射：tests/unit/<模块>/；伞头 cxx14.hpp 的映射目录为 unit/cxx14/。
  # 全部公开目标带 LABELS=cxx14_public（+ cxx14_module_<模块>）；
  # oracle/ 子目录（双标准 std:: 差分参考侧）按命名约定自动识别并链接。
  # Phase 0 空测试集必须仍然 configure/build 通过：这里只打印计数，不做
  # 「每模块必须有测试」的硬失败；严格模式由
  # tools/test_scope_matrix.py --require-tests（CMake 选项
  # CXX14_REQUIRE_MODULE_TESTS=ON）在模块任务陆续交付后开启。
  # -------------------------------------------------------------------------
  set(CXX14_PUBLIC_TEST_DIRS ${CXX14_PUBLIC_MODULES} cxx14)
  set(CXX14_PUBLIC_TEST_SOURCES "")
  foreach(mod ${CXX14_PUBLIC_TEST_DIRS})
    file(GLOB _unit "${CXX14_TESTS_DIR}/unit/${mod}/*_test.cpp")
    list(APPEND CXX14_PUBLIC_TEST_SOURCES ${_unit})
  endforeach()
  list(SORT CXX14_PUBLIC_TEST_SOURCES)
  foreach(src ${CXX14_PUBLIC_TEST_SOURCES})
    cxx14_add_gtest_test("${src}" public)
  endforeach()
  list(LENGTH CXX14_PUBLIC_TEST_SOURCES CXX14_PUBLIC_TEST_COUNT)
  message(STATUS "公开模块 CTest 测试：${CXX14_PUBLIC_TEST_COUNT} 个（LABELS=cxx14_public；GLOB 自动注册，加测试无需改 CMakeLists）")
  if(CXX14_PUBLIC_TEST_COUNT EQUAL 0)
    message(STATUS "Phase 0 空测试集：仅骨架/门禁可用，18 模块任务将按目录约定自动注册测试。")
  endif()
  # -------------------------------------------------------------------------
  # Phase 2 集成测试（task-64）：复合日常调用线（多个模块组合的真实用法）。
  # 目录：tests/integration/phase2/<name>_test.cpp；标签 cxx14_integration。
  # 与 unit/ 一样 GLOB 注册，加测试只需重建（re-run cmake）不需要改本文件。
  # -------------------------------------------------------------------------
  file(GLOB CXX14_INTEGRATION_TEST_SOURCES
       "${CXX14_TESTS_DIR}/integration/phase2/*_test.cpp")
  list(SORT CXX14_INTEGRATION_TEST_SOURCES)
  foreach(src ${CXX14_INTEGRATION_TEST_SOURCES})
    cxx14_add_gtest_test("${src}" integration)
  endforeach()
  list(LENGTH CXX14_INTEGRATION_TEST_SOURCES CXX14_INTEGRATION_TEST_COUNT)
  message(STATUS "Phase 2 集成测试：${CXX14_INTEGRATION_TEST_COUNT} 个（LABELS=cxx14_integration）")

  # P0-1：无 C++14 参考侧时被明确 SKIP 的 oracle 用例数（不静默：逐条 SKIP 行
  # 在上面注册时打印，这里再给一行汇总，方便 CI 日志核对“public 数为何变小”）。
  if(CXX14_ORACLE_SKIPPED_COUNT GREATER 0)
    message(STATUS "oracle SKIP 汇总：${CXX14_ORACLE_SKIPPED_COUNT} 个 oracle 用例因编译器无 C++14 参考侧未注册（明确 SKIP，不计入公开矩阵）")
  endif()
  if(CXX14_POSIX_ONLY_SKIPPED_COUNT GREATER 0)
    message(STATUS "POSIX 专属用例 SKIP 汇总：${CXX14_POSIX_ONLY_SKIPPED_COUNT} 个 force-sync 后端用例在 MSVC 上不注册（MSVC 用 _Interlocked* 后端，等价覆盖见 default 后端用例）")
  endif()
  if(CXX14_CONSUMER_SKIPPED_COUNT GREATER 0)
    message(STATUS "consumer dialect SKIP 汇总：${CXX14_CONSUMER_SKIPPED_COUNT} 个消费方言用例因编译器无 C++11 模式未注册（明确 SKIP，不计入公开矩阵）")
  endif()

  if(MSVC)
    # 公开模块里使用测试专用 POSIX 兼容层的用例单列计数：它们已在注册时去掉
    # cxx14_public、改标 cxx14_win32_emulation，PASS 不计入 POSIX/公开矩阵。
    set(CXX14_WIN32_EMULATION_PUBLIC_COUNT 0)
    foreach(src ${CXX14_PUBLIC_TEST_SOURCES})
      cxx14_test_uses_win32_emulation("${src}" _is_win32_emulation)
      if(_is_win32_emulation)
        math(EXPR CXX14_WIN32_EMULATION_PUBLIC_COUNT
             "${CXX14_WIN32_EMULATION_PUBLIC_COUNT} + 1")
      endif()
    endforeach()
    math(EXPR CXX14_NATIVE_PUBLIC_COUNT
         "${CXX14_PUBLIC_TEST_COUNT} - ${CXX14_WIN32_EMULATION_PUBLIC_COUNT}")
    message(STATUS "WIN32 公开模块矩阵分列：原生 Win32 后端 ${CXX14_NATIVE_PUBLIC_COUNT} 个（LABELS=cxx14_public）；win32-emulation ${CXX14_WIN32_EMULATION_PUBLIC_COUNT} 个（LABELS=cxx14_win32_emulation，不计入公开矩阵）")
    unset(CXX14_WIN32_EMULATION_PUBLIC_COUNT)
    unset(CXX14_NATIVE_PUBLIC_COUNT)
  endif()

  # -------------------------------------------------------------------------
  # infra 单列组（task-27，默认 OFF）：不属于 18 公开模块矩阵的测试与门禁。
  # 打开后全部 LABELS=cxx14_infra，不计入公开模块测试数：
  #   numeric/smoke、integration/composite、composite/cross 对抗探针、
  #   gcc_tests/negative_tests、布局/分层/平台/依赖/测试范围等脚本门禁。
  # -------------------------------------------------------------------------
  if(CXX14_ENABLE_INFRA_TESTS)
    # 旧语料（Phase 0 保留、Phase 2 重写）：tests/integration/composite/*_test.cpp
    # 不映射到单一公开模块，统一 LABELS=cxx14_infra;cxx14_legacy_corpus；
    # 不计入覆盖率分母与契约完成度。
    file(GLOB _c "${CXX14_TESTS_DIR}/integration/composite/*_test.cpp")
    list(SORT _c)
    foreach(src ${_c})
      cxx14_add_gtest_test("${src}" infra)
    endforeach()
    unset(_c)

    # ---- 库差异回归用例（tests/gcc/fail_lib_repros/*.cpp，真实测试） ----
    # 每个 .cpp 是普通 main() 可执行（非 gtest）：作为 infra CTest 真实注册，
    # 任一失败即库缺陷，不配置 SKIP/白名单，也不承认"已知失败"放行口径。
    file(GLOB _repro_sources
      "${CXX14_TESTS_DIR}/gcc/fail_lib_repros/*.cpp")
    list(SORT _repro_sources)
    foreach(src ${_repro_sources})
      get_filename_component(_repro_name "${src}" NAME_WE)
      set(_repro_target "cxx14_repro_${_repro_name}")
      add_executable(${_repro_target} "${src}")
      cxx14_set_cxx_standard(${_repro_target} 98)
      target_link_libraries(${_repro_target} PRIVATE cxx14_smart_ptr)
      if(NOT MSVC)
        cxx14_target_compile_options(${_repro_target} -Wall -Wextra -pedantic)
      endif()
      if(MSVC)
        cxx14_target_compile_options(${_repro_target} /GR-)
      else()
        cxx14_target_compile_options(${_repro_target} -fno-rtti)
      endif()
      cxx14_add_test_target(${_repro_target} ${_repro_target})
      set_tests_properties(${_repro_target} PROPERTIES TIMEOUT 120)
      cxx14_set_test_labels(${_repro_target} "cxx14_infra;cxx14_legacy_corpus")
    endforeach()
    unset(_repro_sources)
    unset(_repro_name)
    unset(_repro_target)

  # -------------------------------------------------------------------------
  # 跨模块 adversarial 探针（tests/integration/composite/cross，原 tests/cross/）
  #
  # 这些文件不是普通单元测试，不能改写成 gtest TEST()：语义在多 TU 链接、
  # 「必须编译成功 / 必须编译失败」的编译门禁、宏作用域证据上。这里按原语义
  # 分别注册：可执行 + 运行型 CTest、编译门禁型 CTest（失败用例断言诊断正则，
  # 避免「因其它原因失败」被当成通过）。同一批源码仍被
  # tools/probe/probe_odr.py 直接编译使用（可脱离 CMake 复跑）。
  # 统一 TIMEOUT=300：防 CTest 在异常编译器/挂死场景无限等待。
  # -------------------------------------------------------------------------
  set(CXX14_CROSS_DIR "${CXX14_TESTS_DIR}/integration/composite/cross")
  set(CXX14_CROSS_TIMEOUT 300)
  set(CXX14_CROSS_INCLUDE "${CXX14_INCLUDE_DIR}")

  # 编译型门禁只需要编译器 + 公共头，不链接库（-fsyntax-only / /c）。
  if(MSVC)
    # /utf-8：头/测试源为 UTF-8（中文注释、#error 文案）；cl 默认按系统代码页
    # (cp936) 解码会在字符串字面量处报 C2001/C4819 → 编译门禁假红。
    # /Zc:__cplusplus：让 __cplusplus 反映 /std:c++14（否则恒 199711L）。
    set(CXX14_CROSS_COMPILE_ONLY_FLAGS
        /nologo /EHsc /utf-8 /Zc:__cplusplus /I "${CXX14_CROSS_INCLUDE}" /c)
  else()
    set(CXX14_CROSS_COMPILE_ONLY_FLAGS
        -std=c++98 -Wall -Wextra -pedantic -I "${CXX14_CROSS_INCLUDE}" -fsyntax-only)
  endif()

  # 可执行 + 运行型 CTest：断言进程退出码 0（odr/probe 的 main 自带断言）。
  function(cxx14_cross_add_run_test name)
    add_executable(${name} ${ARGN})
    cxx14_set_cxx_standard(${name} 98)
    target_link_libraries(${name} PRIVATE cxx14_smart_ptr)
    if(NOT MSVC)
      cxx14_target_compile_options(${name} -Wall -Wextra -pedantic)
    endif()
    cxx14_link_threads(${name})
    if(NOT MSVC)
      # 与原探针命令口径一致：显式 -pthread（编译 + 链接两段）。
      # 注意 glibc>=2.34 上 Threads::Threads 只查 libc、不再带 -pthread，
      # 而 probe_odr.py 的手工编译命令是 `... -pthread`，这里保持同口径。
      cxx14_target_compile_options(${name} -pthread)
      cxx14_append_link_flags(${name} -pthread)
    endif()
    cxx14_add_test_target(${name} ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT ${CXX14_CROSS_TIMEOUT})
    cxx14_set_test_labels(${name} "cxx14_infra;cxx14_legacy_corpus")
  endfunction()

  # 编译成功门禁：源文件必须编译通过（退出码 0）。
  function(cxx14_cross_add_compile_ok_test name src)
    cxx14_add_test_command(${name} ${CMAKE_CXX_COMPILER} ${CXX14_CROSS_COMPILE_ONLY_FLAGS} "${src}")
    set_tests_properties(${name} PROPERTIES TIMEOUT ${CXX14_CROSS_TIMEOUT})
    cxx14_set_test_labels(${name} "cxx14_infra;cxx14_legacy_corpus")
  endfunction()

  # 编译失败门禁：必须失败，且输出命中 expected_regex（只认预期诊断）。
  function(cxx14_cross_add_compile_fail_test name src expected_regex)
    cxx14_add_test_command(${name} ${CMAKE_CXX_COMPILER} ${CXX14_CROSS_COMPILE_ONLY_FLAGS} "${src}")
    set_tests_properties(${name} PROPERTIES
      PASS_REGULAR_EXPRESSION "${expected_regex}"
      TIMEOUT ${CXX14_CROSS_TIMEOUT})
    cxx14_set_test_labels(${name} "cxx14_infra;cxx14_legacy_corpus")
  endfunction()

  # 1) ODR 多 TU：4 TU 全链接（main + tu1/2/3）与最小 2 TU（main_min + tu1）。
  #    -pthread 在 helper 里显式加（编译 + 链接）；Threads::Threads 由
  #    cxx14_smart_ptr 的 PUBLIC 依赖另行带入。
  cxx14_cross_add_run_test(cxx14_cross_odr_4tu
    "${CXX14_CROSS_DIR}/odr_main.cpp"
    "${CXX14_CROSS_DIR}/odr_tu1.cpp"
    "${CXX14_CROSS_DIR}/odr_tu2.cpp"
    "${CXX14_CROSS_DIR}/odr_tu3.cpp")
  cxx14_cross_add_run_test(cxx14_cross_odr_2tu
    "${CXX14_CROSS_DIR}/odr_main_min.cpp"
    "${CXX14_CROSS_DIR}/odr_tu1.cpp")

  # 1b) exception_ptr「唯一公开类型 / 跨 TU ODR」：2 TU 不同 include 顺序 +
  #     main，链接后断言 sizeof/内联函数地址/成员函数指针/static 局部变量一致、
  #     exception_ptr 可跨 TU 传递/拷贝/重抛（P17 收口 MSVC 重复公开类后锁住）。
  cxx14_cross_add_run_test(cxx14_cross_odr_exception_ptr
    "${CXX14_CROSS_DIR}/odr_exception_ptr_main.cpp"
    "${CXX14_CROSS_DIR}/odr_exception_ptr_tu1.cpp"
    "${CXX14_CROSS_DIR}/odr_exception_ptr_tu2.cpp")

  # 2) 宏作用域证据：伞头包含后 ext_shim 临时宏不得泄漏。
  cxx14_cross_add_run_test(cxx14_cross_probe_macro_scope
    "${CXX14_CROSS_DIR}/probe_macro_scope.cpp")

  # 3) 编译成功门禁：证据文件只要求「可编译」，运行退出码不是断言
  #    （probe_false_skip_dr1401 的 main 对空指针关系比较必然得 false，原样返回 1）。
  cxx14_cross_add_compile_ok_test(cxx14_cross_compile_probe_false_skip_dr1401
    "${CXX14_CROSS_DIR}/probe_false_skip_dr1401.cpp")
  cxx14_cross_add_compile_ok_test(cxx14_cross_compile_repro_new_delete_elision
    "${CXX14_CROSS_DIR}/repro_new_delete_elision.cpp")

  # ---- Python 门禁版本门控 ----
  # 门禁脚本使用 Python 3.6+ 语法（变量注解 / f-string / PEP 604）。老发行版
  # （centos6 系统 Python 3.4、ubuntu16 3.5）无法解析 → 明确 SKIP 并打印原因；
  # 现代镜像/CI 上必须真跑（不是放行：SKIP 行可审计，且 CI 用 Python 3.11+）。
  set(CXX14_PY_GUARDS_OK FALSE)
  if(Python3_Interpreter_FOUND)
    execute_process(
      COMMAND "${Python3_EXECUTABLE}" -c "import sys; print('%d.%d' % sys.version_info[:2])"
      OUTPUT_VARIABLE _cxx14_pyver OUTPUT_STRIP_TRAILING_WHITESPACE
      RESULT_VARIABLE _cxx14_pyver_rc ERROR_QUIET)
    if(_cxx14_pyver_rc EQUAL 0 AND NOT _cxx14_pyver VERSION_LESS 3.6)
      set(CXX14_PY_GUARDS_OK TRUE)
    else()
      message(STATUS
        "SKIP Python 门禁（需 Python >= 3.6，当前 ${_cxx14_pyver}）："
        "库构建与 C++ 测试不受影响；CI 请用 Python 3.11+")
    endif()
    unset(_cxx14_pyver)
    unset(_cxx14_pyver_rc)
  endif()

  # 4) 编译失败门禁：repro_void_neg 必须被编译期拒绝（void* 裸指针构造
  #    shared_ptr<void>）。原 repro_ext_shim_first（直接 include detail/ext_shim.hpp
  #    的 detail 例外）已按 task-27 删除：detail 测试不再保留，公开头包含顺序由
  #    memory_allocator_odr_forward/reverse_test 覆盖。
  # 负向契约的编译器依赖：GCC 5.4 的 libstdc++ 未对 shared_ptr<void> 的 void*
  # 裸指针构造给出 static_assert（GCC 7+ 才拒绝）。直接用编译器做语法探测
  # （不依赖 try_compile 的源文件签名，CMake 2.8.12 也可用）：
  #   * 编译被拒绝 → 注册负向门禁；
  #   * 编译通过   → 该负向契约在本编译器不适用，明确 SKIP（打印原因，不静默）。
  set(_cxx14_repro_void_rejected FALSE)
  if(MSVC)
    # /Zs 只做语法检查、不在模板实例化阶段做语义检查（win11 实测漏判），
    # 必须真实编译成 .obj（/c）；cl 不接受 -fsyntax-only。
    execute_process(
      COMMAND "${CMAKE_CXX_COMPILER}" /nologo /std:c++14 /utf-8 /Zc:__cplusplus
              /I "${CXX14_INCLUDE_DIR}"
              /c "${CXX14_CROSS_DIR}/repro_void_neg.cpp"
              /Fo"${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/repro_void_neg_probe.obj"
      RESULT_VARIABLE _cxx14_repro_void_rc OUTPUT_QUIET ERROR_QUIET)
  else()
    execute_process(
      COMMAND "${CMAKE_CXX_COMPILER}" -std=c++98 -I "${CXX14_INCLUDE_DIR}"
              -fsyntax-only "${CXX14_CROSS_DIR}/repro_void_neg.cpp"
      RESULT_VARIABLE _cxx14_repro_void_rc OUTPUT_QUIET ERROR_QUIET)
  endif()
  if(NOT _cxx14_repro_void_rc EQUAL 0)
    # MSVC 诊断文案随语言包本地化（win11 为中文），不能只匹配英文措辞；
    # 追加 MSVC 等价错误码：C2338=static_assert、C2440/C2678=类型转换/无匹配。
    cxx14_cross_add_compile_fail_test(cxx14_cross_compile_fail_repro_void_neg
      "${CXX14_CROSS_DIR}/repro_void_neg.cpp"
      "static_assertion|sp_raw_nonvoid|incomplete type|is_void|C2338|C2440|C2678|C2039|C2065")
  else()
    message(STATUS
      "SKIP 负向用例（本编译器接受 void* 裸指针构造 shared_ptr<void>，"
      "属旧 libstdc++/MSVC 实现差异）：repro_void_neg")
  endif()
  unset(_cxx14_repro_void_rc)

  # 5) 平台词汇头「零告警」门禁（R2/BUG-TT-011a、R3/BUG-TT-011b 回归）：
  #    基线在 GCC 4.4.7 / 5.4 / 11.4 上由 types.hpp 的 __extension__ long long
  #    与三处平台变参宏定义产生 -Wlong-long / -Wvariadic-macros 告警级联
  #    （module_guard 17/17、std_deps_guard 8 FAIL）。这里用 -Werror 把
  #    「零告警」固化成编译失败门禁：任何一条告警都 FAIL。
  #    MSVC 无 -std/-pedantic 口径且其 __alignof/变参宏行为不同，不注册。
  if(NOT MSVC)
    cxx14_add_test_command(platform_warn_error_guard
      ${CMAKE_CXX_COMPILER}
      -std=c++98 -Wall -Wextra -pedantic -Werror
      -I "${CXX14_CROSS_INCLUDE}" -fsyntax-only
      "${CXX14_CROSS_DIR}/platform_warn_error_probe.cpp")
    set_tests_properties(platform_warn_error_guard PROPERTIES TIMEOUT 120)
    cxx14_set_test_labels(platform_warn_error_guard "cxx14_infra")
  endif()

  # GCC 6.4 原生测试集：作为独立的 ctest 用例（FAIL-LIB>0 时有意失败）
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/run_gcc_tests.py")
    if(MSVC OR APPLE)
      # GCC testsuite 的 .exp 驱动依赖真正的 GNU g++/libstdc++/collect2：
      #   * MSVC：无对应运行环境（win11 实测 920s 超时且 20 个假 FAIL-LIB）；
      #   * macOS：默认工具链是 AppleClang（`g++` 是 clang++ 的别名，无
      #     libstdc++/collect2），Darwin 实测该用例必失败（macOS 335 矩阵 3 FAIL
      #     之一）。注册同名 CTest SKIP 占位：ctest 记 Skipped（不伪造 Passed，
      #     也不是 Failed），原因可审计；真实 GCC 套件在 GNU/Linux 平台照常真跑。
      if(MSVC)
        set(_cxx14_gcc_skip_reason
          "GCC testsuite 需要 g++/libstdc++/collect2 运行环境，MSVC 不可运行；本平台改由 C++ gtest + 其它门禁覆盖")
      else()
        set(_cxx14_gcc_skip_reason
          "macOS 默认工具链为 AppleClang（g++ 是 clang++ 别名，无 GNU libstdc++/collect2），GCC testsuite 不可运行；由 Linux/GNU 平台照常真跑")
      endif()
      cxx14_add_skip_test(gcc_tests "${_cxx14_gcc_skip_reason}")
      cxx14_set_test_labels(gcc_tests "cxx14_infra;cxx14_legacy_corpus")
    else()
      cxx14_add_test_command(gcc_tests ${Python3_EXECUTABLE} ${CXX14_TOOLS_DIR}/run_gcc_tests.py --profile cxx98 --jobs 4)
      set_tests_properties(gcc_tests PROPERTIES TIMEOUT 1800)
      cxx14_set_test_labels(gcc_tests "cxx14_infra;cxx14_legacy_corpus")
    endif()
  endif()

  # 公开面布局守卫：两级公开面（伞头 → 模块聚合头 → 细头/detail）机器校验
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/check_layout.py")
    cxx14_add_test_command(layout_guard ${Python3_EXECUTABLE} ${CXX14_TOOLS_DIR}/check_layout.py --repo ${CXX14_REPO_ROOT})
    set_tests_properties(layout_guard PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(layout_guard "cxx14_infra")
  endif()

  # 测试包含粒度守卫：测试只能 include 伞头或模块聚合头，禁止细头/detail。
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/check_test_includes.py")
    cxx14_add_test_command(test_include_guard ${Python3_EXECUTABLE} ${CXX14_TOOLS_DIR}/check_test_includes.py --repo ${CXX14_REPO_ROOT})
    set_tests_properties(test_include_guard PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(test_include_guard "cxx14_infra")
  endif()

  # 测试纯净度门禁（Phase 0，task-45）：黑盒铁律机器化 —— ①include detail
  # ②恒真断言 ③自带 main ④运行时跳过 ⑤相对路径 include；并校验负向用例的
  # NEG-EXPECT 不得绑定编译器文案（措辞无关的正则）。
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/test_purity.py")
    cxx14_add_test_command(test_purity_guard ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/test_purity.py" --repo "${CXX14_REPO_ROOT}" --gate)
    set_tests_properties(test_purity_guard PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(test_purity_guard "cxx14_infra")
  endif()

  # 契约文档引用门禁（task-128/129）：docs/test-contract/** 不得残留
  # {rows_txt} 等模板占位符；所有 `file_test.cpp:TestName` 测试证据引用必须
  # 能解析到 src/tests 下真实文件与测试名；声明计数（A/B/C/D）必须与 §1
  # 表行数一致（默认 G4 五模块，--all-counts 全量）。防 2026-12-03 期间发现的
  # 「type_traits 123 行契约整表缺失 / chrono 67.6% 引用陈旧」类文档漂移复发。
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/check_contract_refs.py")
    cxx14_add_test_command(contract_refs ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/check_contract_refs.py" --repo "${CXX14_REPO_ROOT}")
    # macOS 冷启动/并发负载下实测 ~20s（AppleClang 17/CMake 4.5）；原 120s 在
    # 共享宿主全量 ctest 并发时不够稳定 → 放宽到 600s（仍远小于"卡死"量级，
    # 真卡死会明确 Timeout 而不是静默跳过）。
    set_tests_properties(contract_refs PROPERTIES TIMEOUT 600)
  cxx14_set_test_labels(contract_refs "cxx14_infra")
  endif()

  # variadic 模块测试：variadic_construct_test.cpp 刻意用 C++11 匿名变参宏实现
  # 0~8 元矩阵（C++98 无变参模板，属测试设施而非库 API）。GCC 的 preprocessor
  # 告警（-Wvariadic-macros；-Wpedantic 的 C++98 空宏实参）不受文件内
  # #pragma GCC diagnostic 抑制（gcc5.4/11 实测），故在**该目标**局部关闭这两条
  # 告警（非全局；其余告警仍生效；clang 走文件内 clang pragma）。
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
     AND TARGET cxx14_test_unit_variadic_variadic_construct_test)
    target_compile_options(cxx14_test_unit_variadic_variadic_construct_test
                           PRIVATE -Wno-variadic-macros -Wno-pedantic)
  endif()

  # 模块级公开面烟测：17 个模块聚合头「单独 include 即可用」+ 代表性 API 运行。
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/probe/probe_modules.py")
    cxx14_add_test_command(module_guard ${Python3_EXECUTABLE} ${CXX14_TOOLS_DIR}/probe/probe_modules.py --repo ${CXX14_REPO_ROOT} --cxx ${CMAKE_CXX_COMPILER} --jobs 4)
    set_tests_properties(module_guard PROPERTIES TIMEOUT 300)
  cxx14_set_test_labels(module_guard "cxx14_infra")
  endif()

  # 测试范围/模块覆盖守卫（task-27）：公开测试源码 → 18 公开模块映射，
  # 每模块必须 ≥1 目标；detail/非公开目录不得混入公开注册。
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/test_scope_matrix.py")
    if(CXX14_REQUIRE_MODULE_TESTS)
      cxx14_add_test_command(test_scope_guard ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/test_scope_matrix.py" --repo "${CXX14_REPO_ROOT}" --gate --require-tests)
    else()
      cxx14_add_test_command(test_scope_guard ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/test_scope_matrix.py" --repo "${CXX14_REPO_ROOT}" --gate)
    endif()
    set_tests_properties(test_scope_guard PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(test_scope_guard "cxx14_infra")
  endif()

  # 负向测试：规格是「必须编译失败」，每个用例自带 NEG-EXPECT 诊断正则。
  # 与 gcc_tests 一样是独立 gate：用例编译通过（约束失效）或失败原因不符都判失败。
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/run_negative_tests.py")
    if(MSVC)
      # cl 诊断文案随 VS 语言包本地化（win11=中文），NEG-EXPECT 的英文措辞
      # 无法跨语言包匹配；负向契约在 MSVC 上改由 cross_compile_fail_repro_void_neg
      # （C2338/C2440 错误码正则）覆盖。注册同名 CTest SKIP 占位（Skipped，可审计）。
      cxx14_add_skip_test(negative_tests
        "cl 诊断经 VS 语言包本地化（中文），NEG-EXPECT 英文措辞不可移植；MSVC 负向契约由 cross repro 错误码门禁覆盖")
      cxx14_set_test_labels(negative_tests "cxx14_infra")
    else()
      cxx14_add_test_command(negative_tests ${Python3_EXECUTABLE} ${CXX14_TOOLS_DIR}/run_negative_tests.py --repo ${CXX14_REPO_ROOT} --cxx ${CMAKE_CXX_COMPILER} --jobs 4)
      set_tests_properties(negative_tests PROPERTIES TIMEOUT 600)
      cxx14_set_test_labels(negative_tests "cxx14_infra")
    endif()
  endif()

  # MSVC 原子后端差异（task-55，反假绿对账显式化）：atomic_backend_sync_* /
  # atomic_raw_sync_fallback / atomic_sync_cas_contention 依赖 GCC/clang 的
  # __sync_* / __atomic_* 内建后端；MSVC 走 Interlocked 后端，这些源文件按
  # 设计不注册。为消除"源在树里但 CTest 无登记=被静默丢弃"的假红，注册同名
  # CTest SKIP 占位（Skipped + 可审计原因）。
  if(MSVC AND CXX14_ENABLE_INFRA_TESTS)
    foreach(_msvc_atomic_skip
        cxx14_test_unit_atomic_atomic_backend_sync_test
        cxx14_test_unit_atomic_atomic_backend_sync_contention_test
        cxx14_test_unit_atomic_atomic_raw_sync_fallback_test
        cxx14_test_unit_atomic_atomic_sync_cas_contention_test)
      cxx14_add_skip_test(${_msvc_atomic_skip}
        "该用例验证 GCC/clang 的 __sync_*/__atomic_* 内建原子后端；MSVC 无此后端（走 Interlocked），按平台设计不注册")
      cxx14_set_test_labels(${_msvc_atomic_skip} "cxx14_module_atomic")
    endforeach()
  endif()

  # 平台差异边界守卫（方案 §门禁 platform_guard）：detail/platform/ 之外不得出现
  # 原始平台宏、平台系统头、裸 __attribute__/__declspec、内联汇编，业务头也不得
  # 用 CXX14_PLATFORM_*/CXX14_HAS_* 做能力分支；select/ 与 platform.hpp 同样
  # 只允许消费归一化宏/ID。零白名单/零豁免：任何违规直接 FAIL，必须改到
  # detail/platform/，不存在登记放行通道。
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/platform_guard.py")
    cxx14_add_test_command(platform_guard ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/platform_guard.py" --repo "${CXX14_REPO_ROOT}" --gate)
    set_tests_properties(platform_guard PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(platform_guard "cxx14_infra")

    # 合成违规自检：证明 scanner 对业务头/select 违规判 FAIL，同时不误伤
    # detect.hpp 的原始宏与 compiler/os/arch/abi 后端的系统头/属性/asm。
    cxx14_add_test_command(platform_guard_selftest ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/platform_guard.py" --selftest --gate)
    set_tests_properties(platform_guard_selftest PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(platform_guard_selftest "cxx14_infra")
  endif()

  # include 层叠方向守卫（方案 §门禁 layer_guard）：公共模块头不得直接 include
  # 平台内部实现（os/abi/select），平台 facade/select 不得反包含具体后端；
  # 规则在 config/layer_rules.json。零白名单/零豁免：任何违规直接 FAIL，
  # 不得登记转发层或接口白名单。纯 Python、无编译依赖，默认常驻。
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/layer_guard.py")
    cxx14_add_test_command(layer_guard ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/layer_guard.py" --repo "${CXX14_REPO_ROOT}" --gate)
    set_tests_properties(layer_guard PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(layer_guard "cxx14_infra")

    # 合成 include 树自检：公共头 include abi 必 FAIL、include platform.hpp PASS、
    # 薄转发层放行、注释/字符串里的 include 不误报。
    cxx14_add_test_command(layer_guard_selftest ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/layer_guard.py" --selftest --gate)
    set_tests_properties(layer_guard_selftest PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(layer_guard_selftest "cxx14_infra")
  endif()

  # 工作区合规守卫（宪法规则 1）：唯一合法工作区 /home/wpx/桌面/tmp/cxx14/**。
  # 硬规则：git 跟踪路径不得绝对化/越界、符号链接不得逃出仓库、worktree 不得
  # 逃出工作区、include|tests|cross 与 CMake 不得出现 /tmp 绝对路径引用。
  # src/tools 的 CLI 默认输出目录（R17 基线项）与 docs/reports 历史 /tmp 引用
  # 记为 WARN（迁移清单见 git 历史归档（workspace-guard.md）；--strict-docs 可升级 FAIL）。
  # 沙箱副本（仓库根本身位于 /tmp，规则 1 例外条款）worktree 检查降级 WARN。
  if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/workspace_guard.py")
    cxx14_add_test_command(workspace_guard ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/workspace_guard.py" --repo "${CXX14_REPO_ROOT}" --gate)
    set_tests_properties(workspace_guard PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(workspace_guard "cxx14_infra")

    # 合成用例自检：证明绝对路径/../越界/源码 /tmp 引用判 FAIL，docs 引用记
    # WARN、干净文件与 mytmp/foo 不误报。
    cxx14_add_test_command(workspace_guard_selftest ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/workspace_guard.py" --selftest --gate)
    set_tests_properties(workspace_guard_selftest PROPERTIES TIMEOUT 120)
  cxx14_set_test_labels(workspace_guard_selftest "cxx14_infra")
  endif()

  # 底层 API 调用层守卫（方案 §门禁 api_guard）：Clang AST/clang-query。
  # 默认 OFF（CXX14_ENABLE_API_GUARD=ON 显式开启；需要 clang-query）；
  # 缺 clang-query 时脚本明确 SKIP（不静默通过），CI 严格模式可加 --require-tool。
  if(CXX14_ENABLE_API_GUARD)
    find_program(CXX14_CLANG_QUERY NAMES clang-query clang-query-22 clang-query-21)
    set(CXX14_API_GUARD_TOOL_ARGS --repo "${CXX14_REPO_ROOT}" --gate)
    if(CXX14_CLANG_QUERY)
      list(APPEND CXX14_API_GUARD_TOOL_ARGS --clang-query "${CXX14_CLANG_QUERY}")
    endif()
    if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/api_guard.py")
      cxx14_add_test_command(api_guard ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/api_guard.py" ${CXX14_API_GUARD_TOOL_ARGS})
      set_tests_properties(api_guard PROPERTIES TIMEOUT 300)
  cxx14_set_test_labels(api_guard "cxx14_infra")
      cxx14_add_test_command(api_guard_selftest ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/api_guard.py" --selftest)
      set_tests_properties(api_guard_selftest PROPERTIES TIMEOUT 300)
  cxx14_set_test_labels(api_guard_selftest "cxx14_infra")
    endif()
  endif()

    # 标准库依赖门禁：仅依赖 C++98 标准库 + 编译器内建（静态扫描 + nm 链接级
    # + 与宿主 libstdc++ 内部头双向共存编译）。
    if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/probe_std_deps.py")
      if(MSVC)
        # 标准库依赖门禁的 S5-S12 以 GCC/libstdc++ 口径实现（nm -u、-fsyntax-only、
        # -pedantic、-fno-rtti、<bits/gthr.h> 等宿主内部头）；MSVC 无 nm 且宿主是
        # MSVC STL，这些口径不可运行。注册同名 CTest SKIP 占位（Skipped，可审计）；
        # MSVC 平台由 /W4 全量构建 + oracle 双标准差分（C++14 std 参考侧）覆盖。
        cxx14_add_skip_test(std_deps_guard
          "GCC/libstdc++ 口径依赖 nm/-fsyntax-only/-pedantic/-fno-rtti/<bits/*> 宿主头，MSVC 不可运行；由 /W4 构建与 oracle 差分覆盖")
        cxx14_set_test_labels(std_deps_guard "cxx14_infra")
      else()
        # hostile 模式要真实编译/链接 S1-S12 探针，macOS（AppleClang 17）实测
        # real 582s（含 S10/S11b/S11c 三个"未验证"项的 FAIL 证据输出）；并行
        # 全量 ctest 下留 6x 余量 → 3600s。不放行：超时仍是明确 FAIL。
        cxx14_add_test_command(std_deps_guard ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/probe_std_deps.py" --repo "${CXX14_REPO_ROOT}" --cxx "${CMAKE_CXX_COMPILER}" --link-check --hostile --gate)
        set_tests_properties(std_deps_guard PROPERTIES TIMEOUT 3600)
        cxx14_set_test_labels(std_deps_guard "cxx14_infra")
      endif()
    endif()

    # ---------------------------------------------------------------------
    # v8.1 吸收项门禁组（参考项目 CXX14 评估 §3 排期吸收）
    #   license_guard        许可合规：分发文件不得丢失 GPLv3 + GCC RLE 声明
    #   fake_green_guard     反假绿：ctest 登记数/测试源数/CTestTestfile 三检查
    #   doc_block_guard      docs/*.md 代码块可编译（含 must-fail/fragment 标记）
    #   install_export_guard install/export 包 + 下游 find_package(cxx14) 消费者真编译/运行
    # 全部零白名单、带 --selftest 合成自检（证明门禁能真实判 FAIL）。
    # ---------------------------------------------------------------------
    if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/license_guard.py")
      cxx14_add_test_command(license_guard ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/license_guard.py" --repo "${CXX14_REPO_ROOT}" --gate)
      set_tests_properties(license_guard PROPERTIES TIMEOUT 120)
      cxx14_set_test_labels(license_guard "cxx14_infra")
      cxx14_add_test_command(license_guard_selftest ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/license_guard.py" --selftest)
      set_tests_properties(license_guard_selftest PROPERTIES TIMEOUT 120)
      cxx14_set_test_labels(license_guard_selftest "cxx14_infra")
    endif()

    if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/fake_green_guard.py")
      cxx14_add_test_command(fake_green_guard ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/fake_green_guard.py" --repo "${CXX14_REPO_ROOT}" --build-dir "${CMAKE_BINARY_DIR}" --gate)
      set_tests_properties(fake_green_guard PROPERTIES TIMEOUT 1800)
      cxx14_set_test_labels(fake_green_guard "cxx14_infra")
      cxx14_add_test_command(fake_green_guard_selftest ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/fake_green_guard.py" --selftest)
      set_tests_properties(fake_green_guard_selftest PROPERTIES TIMEOUT 120)
      cxx14_set_test_labels(fake_green_guard_selftest "cxx14_infra")
    endif()

    if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/doc_block_guard.py")
      cxx14_add_test_command(doc_block_guard ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/doc_block_guard.py" --repo "${CXX14_REPO_ROOT}" --cxx "${CMAKE_CXX_COMPILER}" --gate)
      set_tests_properties(doc_block_guard PROPERTIES TIMEOUT 300)
      cxx14_set_test_labels(doc_block_guard "cxx14_infra")
      cxx14_add_test_command(doc_block_guard_selftest ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/doc_block_guard.py" --selftest)
      set_tests_properties(doc_block_guard_selftest PROPERTIES TIMEOUT 120)
      cxx14_set_test_labels(doc_block_guard_selftest "cxx14_infra")
    endif()

    # install/export 需要 CMake >= 3.1（INTERFACE 导入目标）；老 CMake 明确
    # 不注册该用例（打印 SKIP 原因，不静默当通过）。
    if(NOT CXX14_OLD_CMAKE AND CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/install_export_guard.py")
      cxx14_add_test_command(install_export_guard ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/install_export_guard.py" --repo "${CXX14_REPO_ROOT}" --build-dir "${CMAKE_BINARY_DIR}" --cxx "${CMAKE_CXX_COMPILER}" --gate)
      set_tests_properties(install_export_guard PROPERTIES TIMEOUT 600)
      cxx14_set_test_labels(install_export_guard "cxx14_infra")
      cxx14_add_test_command(install_export_guard_selftest ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/install_export_guard.py" --selftest)
      set_tests_properties(install_export_guard_selftest PROPERTIES TIMEOUT 120)
      cxx14_set_test_labels(install_export_guard_selftest "cxx14_infra")
    endif()
  endif() # CXX14_ENABLE_INFRA_TESTS

  # -------------------------------------------------------------------------
  # 覆盖率门禁（Phase 0，task-45）：先跑公开测试产 .gcda，再判 100%。
  #   cmake -S . -B build-cov -DCXX14_ENABLE_COVERAGE=ON && cmake --build build-cov
  #   ctest --test-dir build-cov -L cxx14_public         # 产覆盖率数据
  #   ctest --test-dir build-cov -L cxx14_coverage       # 判定 18 模块 100%
  # 单模块自查（模块任务常用，无需全库）：
  #   python3 tools/coverage_report.py --build-dir build-cov --module <m> --gate
  # -------------------------------------------------------------------------
  if(CXX14_ENABLE_COVERAGE AND Python3_Interpreter_FOUND
     AND EXISTS "${CXX14_TOOLS_DIR}/coverage_report.py")
    cxx14_add_test_command(coverage_gate
      ${Python3_EXECUTABLE} "${CXX14_TOOLS_DIR}/coverage_report.py"
      --repo "${CXX14_REPO_ROOT}" --build-dir "${CMAKE_BINARY_DIR}" --gate)
    set_tests_properties(coverage_gate PROPERTIES TIMEOUT 600)
    cxx14_set_test_labels(coverage_gate "cxx14_coverage;cxx14_infra")
  endif()


# ---------------------------------------------------------------------------
# GCC 6.4 自带智能指针测试集运行器（可选入口）
#
# 运行器自己生成"适配副本"、调用编译器并链接 testsuite/util 辅助实现，
# 不依赖 CMake 的编译参数，因此也可以脱离 CMake 直接运行（便于切换 profile）：
#   python3 tools/run_gcc_tests.py --profile cxx98 --list
# ---------------------------------------------------------------------------
if(CXX14_PY_GUARDS_OK AND EXISTS "${CXX14_TOOLS_DIR}/run_gcc_tests.py")
  add_custom_target(gcc_tests
    COMMAND ${Python3_EXECUTABLE} ${CXX14_TOOLS_DIR}/run_gcc_tests.py --profile cxx98
    WORKING_DIRECTORY ${CXX14_REPO_ROOT}
    COMMENT "运行 GCC 6.4 智能指针测试集（profile=cxx98）")
endif()
