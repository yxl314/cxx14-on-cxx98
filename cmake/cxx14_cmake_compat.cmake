if(CMAKE_VERSION VERSION_LESS "3.1")
  set(CXX14_OLD_CMAKE TRUE)
else()
  set(CXX14_OLD_CMAKE FALSE)
endif()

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

function(cxx14_target_compile_options target)
  if(CXX14_OLD_CMAKE)
    cxx14_append_compile_flags(${target} ${ARGN})
  else()
    target_compile_options(${target} PRIVATE ${ARGN})
  endif()
endfunction()

function(cxx14_link_threads target)
  get_target_property(_cxx14_target_type ${target} TYPE)
  if(_cxx14_target_type MATCHES "STATIC_LIBRARY|SHARED_LIBRARY|MODULE_LIBRARY")
    set(_cxx14_thread_scope PUBLIC)
  else()
    set(_cxx14_thread_scope PRIVATE)
  endif()
  if(CXX14_OLD_CMAKE)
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

function(cxx14_add_test_target name target)
  if(CXX14_OLD_CMAKE)
    add_test(${name} ${target})
  else()
    add_test(NAME ${name} COMMAND ${target})
  endif()
endfunction()

function(cxx14_add_test_command name)
  if(CXX14_OLD_CMAKE)
    add_test(${name} ${ARGN})
  else()
    add_test(NAME ${name} COMMAND ${ARGN})
  endif()
endfunction()

function(cxx14_set_test_labels name labels)
  if(NOT CXX14_OLD_CMAKE)
    set_tests_properties(${name} PROPERTIES LABELS "${labels}")
  endif()
endfunction()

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
