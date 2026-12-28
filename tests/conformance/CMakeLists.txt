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
  # 2.0.0 P5：macarm 实测 -j3 下 >1800s（本机 73s / win11 246s），600→1800
  # 仍超时；按最慢机 2 倍余量放宽到 3600。
  TIMEOUT 3600)
