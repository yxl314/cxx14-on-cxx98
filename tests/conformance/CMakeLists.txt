# tests/conformance/CMakeLists.txt —— std ↔ cxx14 对照测试注册
#
# 只在 CXX14_STD14_ENABLED（现代 C++14 oracle 可用）时由 tests/CMakeLists.txt
# add_subdirectory；centos6 等无 C++14 模式的环境不注册，三机报告按设计记录 SKIP。
#
# 一个 CTest 用例驱动 runner：对每个 case 分别编译 std（-std=c++14）与
# cxx14（-std=c++98 + include/cxx14），比较 ACCEPT/REJECT、运行输出与诊断类别。
# 具体编译器由构建系统传入（GCC/Clang/AppleClang/MSVC）。

if(NOT Python3_EXECUTABLE)
  message(FATAL_ERROR "CXX14_ENABLE_CONFORMANCE=ON 需要 Python3（runner）")
endif()

add_test(
  NAME cxx14_conformance
  COMMAND "${Python3_EXECUTABLE}"
          "${CMAKE_CURRENT_SOURCE_DIR}/runner/run_conformance.py"
          --repo "${CXX14_REPO_ROOT}"
          --compiler "${CMAKE_CXX_COMPILER}"
          --work-dir "${CMAKE_CURRENT_BINARY_DIR}/work"
          --report "${CMAKE_CURRENT_BINARY_DIR}/report.md")

set_tests_properties(cxx14_conformance PROPERTIES
  LABELS "cxx14_conformance"
  TIMEOUT 600)
