function(cxx14_add_header_module module)
  set(_cxx14_internal FALSE)
  if(ARGC GREATER 1 AND "${ARGV1}" STREQUAL "INTERNAL")
    set(_cxx14_internal TRUE)
  endif()

  set(_cxx14_module_dir "${CXX14_INCLUDE_DIR}/cxx14/${module}")
  if(NOT IS_DIRECTORY "${_cxx14_module_dir}")
    message(FATAL_ERROR "cxx14 模块目录不存在：${_cxx14_module_dir}")
  endif()

  file(GLOB_RECURSE _cxx14_module_headers
       "${_cxx14_module_dir}/*.hpp" "${_cxx14_module_dir}/*.h")
  list(SORT _cxx14_module_headers)
  set(CXX14_MODULE_HEADERS_${module} "${_cxx14_module_headers}" PARENT_SCOPE)

  if(CXX14_OLD_CMAKE)
    return()
  endif()

  set(_cxx14_target "cxx14_${module}_headers")
  if(TARGET ${_cxx14_target})
    return()
  endif()

  add_library(${_cxx14_target} INTERFACE)
  target_include_directories(${_cxx14_target} INTERFACE
    $<BUILD_INTERFACE:${CXX14_INCLUDE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
  target_link_libraries(${_cxx14_target} INTERFACE cxx14_smart_ptr)
  set_target_properties(${_cxx14_target} PROPERTIES EXPORT_NAME ${module})

  if(CXX14_ENABLE_INSTALL AND NOT CXX14_OLD_CMAKE AND NOT _cxx14_internal)
    install(TARGETS ${_cxx14_target} EXPORT cxx14Targets)
  endif()

  if(NOT TARGET cxx14::${module})
    add_library(cxx14::${module} ALIAS ${_cxx14_target})
  endif()

  set(CXX14_MODULE_TARGET_${module} "${_cxx14_target}" PARENT_SCOPE)
endfunction()
