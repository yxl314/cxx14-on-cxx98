foreach(_cxx14_module ${CXX14_PUBLIC_MODULES})
  if(NOT IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/cxx14/${_cxx14_module}")
    message(FATAL_ERROR
      "公开模块目录缺失：include/cxx14/${_cxx14_module}"
      "（模块清单：${CXX14_PUBLIC_MODULES}）")
  endif()
  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/cxx14/${_cxx14_module}")
endforeach()
unset(_cxx14_module)

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/cxx14/detail")
