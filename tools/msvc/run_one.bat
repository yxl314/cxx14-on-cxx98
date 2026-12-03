@echo off
rem ===========================================================================
rem run_one.bat -- MSVC 19.51 (VS2022) single-architecture compile+run matrix.
rem
rem Runs on Windows. Invoked by tools/msvc/run_matrix.sh through ssh, but it
rem can also be called by hand from a cmd.exe prompt.
rem
rem Usage:
rem   run_one.bat ^<x64^|x86^> ^<src-root^> ^<out-root^> [run-timeout-seconds]
rem
rem ^<src-root^> layout (mirrored by run_matrix.sh):
rem   include\cxx14\cxx14.hpp   public headers
rem   src\libs.cpp              library translation unit
rem   third_party\googletest\   vendored GoogleTest 1.8.1 (built from source)
rem   tests\unit\**\*_test.cpp  GoogleTest unit tests
rem   tests\integration\**\*_test.cpp  integration tests (_cxx14_diff excluded)
rem   tests\manifest.txt        optional; ^<test path^>^|^<layer^> per line (no
rem                             .cpp, relative to tests\, e.g.
rem                             unit\concurrency\mutex_test^|win32-emulation).
rem                             layer = native ^| win32-emulation; a bare
rem                             ^<test path^> line (old style) makes run_one.bat
rem                             derive the layer from the source includes.
rem   tests\msvc\pthread.h      test-only pthread/sys-time shim for cl.exe.
rem                             Only a test TU whose source includes
rem                             ^<pthread.h^>/^<sys/time.h^>/^<unistd.h^> is compiled
rem                             with /I "^<src^>\tests\msvc" and reported as
rem                             layer=win32-emulation; every other test is
rem                             layer=native and never sees the shim. The
rem                             library TU (libs.cpp) is always native.
rem
rem ^<out-root^>\^<arch^>\ receives:
rem   build_results.txt   arch^|test^|compile_rc^|link_rc^|status^|layer^|log
rem   run_results.txt     arch^|test^|rc^|status^|layer^|log
rem   summary.txt         machine-readable counters + compiler banner (combined
rem                       totals AND native / win32-emulation split, see below)
rem   logs\               per-test compiler/linker/run logs (raw bytes, UTF-8
rem                       after `chcp 65001` + `/utf-8`; analyze.py still has a
rem                       GB18030 fallback decoder)
rem   bin\ obj\ tmp\ run\ work directories
rem
rem Test layers (zero tolerance: every test really compiles/links/runs, nothing
rem is skipped; the layer only records HOW it was compiled):
rem   native          -^> compiled WITHOUT ^<src^>\tests\msvc on the include path.
rem                     The library under test runs its own Win32 backend
rem                     (cxx14/detail/platform/os/win32/).
rem   win32-emulation -^> test source itself does `#include ^<pthread.h^>` /
rem                     `^<sys/time.h^>`; MSVC has no such headers, so the TU is
rem                     compiled with the test-only POSIX shim in
rem                     src/tests/msvc/ (see its README). A PASS here means only
rem                     "behaves on the Win32 emulation shim"; it is reported
rem                     separately and never counts as POSIX / public-matrix pass.
rem
rem Result semantics:
rem   BUILD_OK      -^> compiled and linked; a run row must exist
rem   COMPILE_FAIL  -^> compiler returned non-zero  (a result, NOT a pass)
rem   LINK_FAIL     -^> compiler ok, linker returned non-zero
rem   LINK_SKIP     -^> compiler ok, but the library TU (libs.cpp) failed, so
rem                    linking "test + libs" is impossible; not counted as pass
rem   run PASS      -^> exe exists and returned 0; FAIL -^> non-zero; TIMEOUT -^>
rem                    killed after ^<run-timeout-seconds^>
rem   layer         -^> "native" or "win32-emulation" (see above); "-" for the
rem                    __libs__ / __gtest__ bookkeeping rows
rem
rem Exit codes (harness health only, test failures never change it):
rem   0 = matrix completed and result files were written
rem   2 = usage error
rem   3 = missing source input / invalid output root
rem   4 = toolchain failure (vcvarsall / cl / link not usable)
rem
rem Environment overrides:
rem   VCVARSALL         vcvarsall.bat path
rem   MSVC_CL_FLAGS     default "/nologo /std:c++14 /EHsc /utf-8"
rem   MSVC_RUN_TIMEOUT  default per-test timeout seconds
rem   VSLANG            diagnostics language (default 1033)
rem ===========================================================================
setlocal EnableExtensions EnableDelayedExpansion
chcp 65001 >nul
set "CL="
set "LINK="
set "HERE=%~dp0"

set "ARCH=%~1"
set "SRC=%~2"
set "OUTROOT=%~3"
set "RUN_TIMEOUT=%~4"

if "%ARCH%"=="" goto :usage
if "%SRC%"=="" goto :usage
if "%OUTROOT%"=="" goto :usage
if "%RUN_TIMEOUT%"=="" if defined MSVC_RUN_TIMEOUT set "RUN_TIMEOUT=%MSVC_RUN_TIMEOUT%"
if "%RUN_TIMEOUT%"=="" set "RUN_TIMEOUT=300"
if not defined VCVARSALL set "VCVARSALL=D:\Program Files\Microsoft Visual Studio\VC\Tools\MSVC\14.51.36231\..\..\..\Auxiliary\Build\vcvarsall.bat"
if not defined VSLANG set "VSLANG=1033"
if not defined MSVC_CL_FLAGS set "MSVC_CL_FLAGS=/nologo /std:c++14 /EHsc /utf-8"

rem validate run timeout: any non-digit character (or "0") falls back to 300.
rem (findstr /r with ^...$ anchors is unreliable on piped input on Windows.)
for /f "delims=0123456789" %%a in ("%RUN_TIMEOUT%") do set "RUN_TIMEOUT=300"
if "%RUN_TIMEOUT%"=="0" set "RUN_TIMEOUT=300"

if /i "%ARCH%"=="x64" goto :arch_ok
if /i "%ARCH%"=="x86" goto :arch_ok
echo [run_one] FATAL: unsupported arch "%ARCH%" (expected x64 or x86)
exit /b 2
:arch_ok

for %%p in ("%SRC%") do set "SRC=%%~fp"
for %%p in ("%OUTROOT%") do set "OUTROOT=%%~fp"
set "OUT=%OUTROOT%\%ARCH%"
if "%OUTROOT%"=="" goto :bad_out
if "%OUT%"=="%OUTROOT%" goto :bad_out

if not exist "%VCVARSALL%" goto :bad_vcvarsall
if not exist "%SRC%\include\cxx14\cxx14.hpp" goto :bad_src
if not exist "%SRC%\src\libs.cpp" goto :bad_src
if not exist "%SRC%\tests" goto :bad_src

rem ---- clean per-arch work tree, then create it --------------------------
if exist "%OUT%" rmdir /s /q "%OUT%"
mkdir "%OUT%\logs" 2>nul
mkdir "%OUT%\obj" 2>nul
mkdir "%OUT%\bin" 2>nul
mkdir "%OUT%\tmp" 2>nul
mkdir "%OUT%\run" 2>nul
set "LOGDIR=%OUT%\logs"
set "OBJDIR=%OUT%\obj"
set "BINDIR=%OUT%\bin"
set "TMPDIR=%OUT%\tmp"
set TEST_INCLUDES=/I"%SRC%\tests\msvc"
set "BUILD_RESULTS=%OUT%\build_results.txt"
set "RUN_RESULTS=%OUT%\run_results.txt"
> "%BUILD_RESULTS%" echo arch^|test^|compile_rc^|link_rc^|status^|layer^|log
> "%RUN_RESULTS%" echo arch^|test^|rc^|status^|layer^|log

set /a N_TESTS=0
set /a N_COMPILE_PASS=0
set /a N_COMPILE_FAIL=0
set /a N_LINK_OK=0
set /a N_LINK_FAIL=0
set /a N_LINK_SKIP=0
set /a N_RUN_PASS=0
set /a N_RUN_FAIL=0
set /a N_RUN_TIMEOUT=0
rem per-layer counters: layer=native (the library's own Win32 backend) and
rem layer=win32-emulation (test-only src/tests/msvc POSIX shim). Both layers are
rem really compiled/linked/run; only the reported evidence class differs, and a
rem win32-emulation PASS is never counted as a POSIX/public-matrix pass.
set /a N_NATIVE_TESTS=0
set /a N_NATIVE_COMPILE_PASS=0
set /a N_NATIVE_COMPILE_FAIL=0
set /a N_NATIVE_LINK_OK=0
set /a N_NATIVE_LINK_FAIL=0
set /a N_NATIVE_LINK_SKIP=0
set /a N_NATIVE_RUN_PASS=0
set /a N_NATIVE_RUN_FAIL=0
set /a N_NATIVE_RUN_TIMEOUT=0
set /a N_EMU_TESTS=0
set /a N_EMU_COMPILE_PASS=0
set /a N_EMU_COMPILE_FAIL=0
set /a N_EMU_LINK_OK=0
set /a N_EMU_LINK_FAIL=0
set /a N_EMU_LINK_SKIP=0
set /a N_EMU_RUN_PASS=0
set /a N_EMU_RUN_FAIL=0
set /a N_EMU_RUN_TIMEOUT=0
set /a LIBS_RC=0
set "LIBS_STATUS=OK"

rem ---- toolchain: vcvarsall / cl / link --------------------------------
set "VCVARS_LOG=%LOGDIR%\vcvarsall.log"
call "%VCVARSALL%" %ARCH% > "%VCVARS_LOG%" 2>&1
set "VCVARS_RC=%ERRORLEVEL%"
where cl >nul 2>&1
if errorlevel 1 goto :bad_toolchain
where link >nul 2>&1
if errorlevel 1 goto :bad_toolchain
set "CLVER=unknown"
for /f "usebackq delims=" %%v in (`cl 2^>^&1 ^| findstr /i /c:"Compiler Version"`) do set "CLVER=%%v"
set "CLARCH=unknown"
echo %CLVER% | findstr /i /c:" for x64" >nul 2>&1 && set "CLARCH=x64"
echo %CLVER% | findstr /i /c:" for x86" >nul 2>&1 && set "CLARCH=x86"
if /i "%CLARCH%"=="%ARCH%" goto :clarch_ok
echo [run_one] FATAL: compiler target mismatch: requested %ARCH%, cl reports "%CLVER%"
goto :bad_clarch
:clarch_ok

rem ---- library TU (compile once) --------------------------------------
rem The library TU deliberately does NOT get /I tests\msvc: the library itself
rem must use its own Win32 backend, and the test-only POSIX shim must not leak
rem into library compilation (a library include of ^<pthread.h^> fails loudly).
set "LIBS_OBJ=%OBJDIR%\libs.obj"
set "LIBS_LOG=%LOGDIR%\libs.compile.log"
cl %MSVC_CL_FLAGS% /c /I"%SRC%\include" /Fo"%LIBS_OBJ%" "%SRC%\src\libs.cpp" > "%LIBS_LOG%" 2>&1
set "LIBS_RC=%ERRORLEVEL%"
if not "%LIBS_RC%"=="0" set "LIBS_STATUS=FAIL"
>> "%BUILD_RESULTS%" echo %ARCH%^|__libs__^|%LIBS_RC%^|^-^|LIBS_%LIBS_STATUS%^|-^|%LIBS_LOG%

rem ---- GoogleTest 1.8.1 (vendored source, compile once) ----------------
rem harness --selftest uses standalone main() stubs, no gtest (MSVC_NO_GTEST=1).
set "GTEST_DIR=%SRC%\third_party\googletest"
set "GTEST_OBJ=%OBJDIR%\gtest-all.obj"
set "GTEST_MAIN_OBJ=%OBJDIR%\gtest_main.obj"
set "GTEST_LOG=%LOGDIR%\gtest.compile.log"
set "GTEST_RC=0"
set "GTEST_STATUS=OK"
set GTEST_OBJ_Q="%GTEST_OBJ%" "%GTEST_MAIN_OBJ%"
if "%MSVC_NO_GTEST%"=="1" goto :gtest_skip
if not exist "%GTEST_DIR%\src\gtest-all.cc" goto :gtest_missing
cl %MSVC_CL_FLAGS% /w /c /I"%GTEST_DIR%\include" /I"%GTEST_DIR%" /Fo"%GTEST_OBJ%" "%GTEST_DIR%\src\gtest-all.cc" > "%GTEST_LOG%" 2>&1
set "GTEST_RC=%ERRORLEVEL%"
if not "%GTEST_RC%"=="0" set "GTEST_STATUS=FAIL"
if not "%GTEST_RC%"=="0" goto :gtest_done
cl %MSVC_CL_FLAGS% /w /c /I"%GTEST_DIR%\include" /I"%GTEST_DIR%" /Fo"%GTEST_MAIN_OBJ%" "%GTEST_DIR%\src\gtest_main.cc" >> "%GTEST_LOG%" 2>&1
set "GTEST_RC=%ERRORLEVEL%"
if not "%GTEST_RC%"=="0" set "GTEST_STATUS=FAIL"
goto :gtest_done
:gtest_missing
set "GTEST_RC=-"
set "GTEST_STATUS=MISSING"
set "GTEST_OBJ_Q="
goto :gtest_done
:gtest_skip
set "GTEST_RC=0"
set "GTEST_STATUS=SKIP"
set "GTEST_OBJ_Q="
:gtest_done
>> "%BUILD_RESULTS%" echo %ARCH%^|__gtest__^|%GTEST_RC%^|^-^|GTEST_%GTEST_STATUS%^|-^|%GTEST_LOG%

rem ---- compile + link one test at a time ------------------------------
cd /d "%OUT%\run"
set "MANIFEST=%SRC%\tests\manifest.txt"
if exist "%MANIFEST%" goto :manifest_ready
rem Without a manifest (manual invocation) scan the tests tree and emit
rem tests\-relative paths without a layer column; :one_test then derives the
rem layer from the source includes. Only this fallback path self-detects.
set "MANIFEST=%TMPDIR%\manifest.txt"
del /q "%MANIFEST%" >nul 2>&1
for /r "%SRC%\tests\unit" %%f in (*_test.cpp) do (
  set "REL=%%f"
  set "REL=!REL:%SRC%\tests\=!"
  set "REL=!REL:.cpp=!"
  >> "%MANIFEST%" echo !REL!
)
for /r "%SRC%\tests\integration" %%f in (*_test.cpp) do (
  set "REL=%%f"
  set "REL=!REL:%SRC%\tests\=!"
  set "REL=!REL:.cpp=!"
  >> "%MANIFEST%" echo !REL!
)
:manifest_ready
rem manifest line format: ^<test path^>^|^<layer^> (layer written by run_matrix.sh
rem after classifying the test source). Old bare ^<test path^> lines are accepted
rem and make :one_test derive the layer from the source includes.
for /f "usebackq tokens=1,2 delims=|" %%t in ("%MANIFEST%") do call :one_test "%%t" "%%u"
goto :finish

rem ===========================================================================
rem :one_test -- compile one test, link it, optionally run it.
rem The layer comes from manifest.txt (`^<test path^>^|^<layer^>`, classified by
rem run_matrix.sh from the test source). A manual run without that column falls
rem back to scanning the source. Only a win32-emulation TU gets the test-only
rem POSIX shim include path; everything else is native (the library under test
rem runs its own Win32 backend). Nothing is skipped.
rem ===========================================================================
:one_test
set "T=%~1"
if "%T%"=="" goto :eof
set "LAYER=%~2"
rem manifest entries are paths relative to tests\ (slash style free); result name joins them with _
set "T=!T:/=\!"
set "NAME=!T:\=_!"
set /a N_TESTS+=1
set "TOBJ=%OBJDIR%\%NAME%.obj"
set "TBUILD=%LOGDIR%\%NAME%.compile.log"
set "TBIN=%BINDIR%\%NAME%.exe"
set "TLINK=%LOGDIR%\%NAME%.link.log"

rem ---- layer (from manifest; derived from source includes when absent) ----
rem Classification is by the test source itself, not an allowlist, and no test
rem is skipped; win32-emulation rows are reported separately via the layer column.
if "%LAYER%"=="" (
  set "LAYER=native"
  findstr /R /C:"^[ ]*#[ ]*include[ ]*<pthread.h>" "%SRC%\tests\%T%.cpp" >nul 2>&1 && set "LAYER=win32-emulation"
  findstr /R /C:"^[ ]*#[ ]*include[ ]*<sys/time.h>" "%SRC%\tests\%T%.cpp" >nul 2>&1 && set "LAYER=win32-emulation"
  findstr /R /C:"^[ ]*#[ ]*include[ ]*<unistd.h>" "%SRC%\tests\%T%.cpp" >nul 2>&1 && set "LAYER=win32-emulation"
)
if not "%LAYER%"=="native" if not "%LAYER%"=="win32-emulation" (
  echo [run_one] FATAL: unknown test layer "%LAYER%" for %T%
  exit /b 3
)
set "TINC="
if "%LAYER%"=="win32-emulation" (
  set "TINC=%TEST_INCLUDES%"
  set /a N_EMU_TESTS+=1
) else (
  set /a N_NATIVE_TESTS+=1
)

rem ---- task-131: oracle include path (mirrors CMake target_include_directories) ----
set "TDIR=%SRC%\tests\%T%"
for %%d in ("%TDIR%") do set "TDIR=%%~dpd"
for %%f in ("%T%") do set "TSTEM=%%~nf"
set "TSTEM=%TSTEM:_test=%"
set "ORACLE_INC="
if exist "%TDIR%oracle" set ORACLE_INC=/I "%TDIR%oracle"
set "ORACLE_SRC="
if exist "%TDIR%oracle\%TSTEM%_stdref.cpp" set "ORACLE_SRC=%TDIR%oracle\%TSTEM%_stdref.cpp"
set "ORACLE_OBJ_Q="
set "ORACLE_RC=0"


cl %MSVC_CL_FLAGS% /c /I"%SRC%\include" /I"%GTEST_DIR%\include" %TINC% %ORACLE_INC% /Fo"%TOBJ%" "%SRC%\tests\%T%.cpp" > "%TBUILD%" 2>&1
set "CRC=%ERRORLEVEL%"
if not "%CRC%"=="0" goto :one_compile_fail

if not "%ORACLE_SRC%"=="" call :build_oracle_stdref
if not "%ORACLE_RC%"=="0" set "CRC=%ORACLE_RC%"
if not "%ORACLE_RC%"=="0" goto :one_compile_fail

if not "%LIBS_RC%"=="0" goto :one_link_skip
if not "%GTEST_RC%"=="0" goto :one_link_skip
link /nologo /OUT:"%TBIN%" "%TOBJ%" %ORACLE_OBJ_Q% "%LIBS_OBJ%" %GTEST_OBJ_Q% > "%TLINK%" 2>&1
set "LRC=%ERRORLEVEL%"
if not "%LRC%"=="0" goto :one_link_fail
>> "%BUILD_RESULTS%" echo %ARCH%^|%NAME%^|%CRC%^|%LRC%^|BUILD_OK^|%LAYER%^|%TBUILD%
set /a N_COMPILE_PASS+=1
set /a N_LINK_OK+=1
if /i "%LAYER%"=="win32-emulation" (
  set /a N_EMU_COMPILE_PASS+=1
  set /a N_EMU_LINK_OK+=1
) else (
  set /a N_NATIVE_COMPILE_PASS+=1
  set /a N_NATIVE_LINK_OK+=1
)
call :run_one_test "%NAME%" "%LAYER%"
goto :eof

:one_compile_fail
>> "%BUILD_RESULTS%" echo %ARCH%^|%NAME%^|%CRC%^|^-^|COMPILE_FAIL^|%LAYER%^|%TBUILD%
set /a N_COMPILE_FAIL+=1
if /i "%LAYER%"=="win32-emulation" (
  set /a N_EMU_COMPILE_FAIL+=1
) else (
  set /a N_NATIVE_COMPILE_FAIL+=1
)
goto :eof

:one_link_skip
>> "%BUILD_RESULTS%" echo %ARCH%^|%NAME%^|%CRC%^|^-^|LINK_SKIP^|%LAYER%^|%TBUILD%
set /a N_COMPILE_PASS+=1
set /a N_LINK_SKIP+=1
if /i "%LAYER%"=="win32-emulation" (
  set /a N_EMU_COMPILE_PASS+=1
  set /a N_EMU_LINK_SKIP+=1
) else (
  set /a N_NATIVE_COMPILE_PASS+=1
  set /a N_NATIVE_LINK_SKIP+=1
)
goto :eof

:one_link_fail
>> "%BUILD_RESULTS%" echo %ARCH%^|%NAME%^|%CRC%^|%LRC%^|LINK_FAIL^|%LAYER%^|%TLINK%
set /a N_COMPILE_PASS+=1
set /a N_LINK_FAIL+=1
if /i "%LAYER%"=="win32-emulation" (
  set /a N_EMU_COMPILE_PASS+=1
  set /a N_EMU_LINK_FAIL+=1
) else (
  set /a N_NATIVE_COMPILE_PASS+=1
  set /a N_NATIVE_LINK_FAIL+=1
)
goto :eof

rem ===========================================================================
rem :build_oracle_stdref -- compile oracle stdref side as C++14 object
rem inputs set by :one_test: ORACLE_SRC TDIR NAME OBJDIR LOGDIR
rem outputs: ORACLE_RC / ORACLE_OBJ_Q (quoted obj for link on success)
rem ===========================================================================
:build_oracle_stdref
set "ORACLE_OBJ=%OBJDIR%\%NAME%_stdref.obj"
set "ORACLE_LOG=%LOGDIR%\%NAME%.stdref.compile.log"
cl %MSVC_CL_FLAGS% /c /I"%SRC%\include" /I"%GTEST_DIR%\include" /I"%TDIR%oracle" /Fo"%ORACLE_OBJ%" "%ORACLE_SRC%" > "%ORACLE_LOG%" 2>&1
set "ORACLE_RC=%ERRORLEVEL%"
if not "%ORACLE_RC%"=="0" set "TBUILD=%ORACLE_LOG%"
if "%ORACLE_RC%"=="0" set ORACLE_OBJ_Q="%ORACLE_OBJ%"
exit /b 0

rem ===========================================================================
rem :run_one_test -- run one built exe with a portable polling timeout.
rem The exe is started in a detached cmd (see _run_exe.bat); a marker file is
rem removed when it finishes. If the marker is still there after RUN_TIMEOUT
rem seconds, the exe is killed with taskkill. Sleeps use ping (works in a
rem non-interactive ssh session where `timeout /t` refuses to run).
rem ===========================================================================
:run_one_test
set "RT=%~1"
set "RL=%~2"
set "REXE=%BINDIR%\%RT%.exe"
set "RLOG=%LOGDIR%\%RT%.run.log"
set "RCFILE=%TMPDIR%\%RT%.rc"
set "RMARK=%TMPDIR%\%RT%.running"
del /q "%RCFILE%" "%RMARK%" >nul 2>&1
> "%RMARK%" echo running
start "" /b cmd /c call "%HERE%_run_exe.bat" "%REXE%" "%RLOG%" "%RCFILE%" "%RMARK%"
set /a RWAITED=0
:r_poll
if not exist "%RMARK%" goto :r_done
ping -n 2 127.0.0.1 >nul 2>&1
set /a RWAITED+=1
if !RWAITED! GEQ %RUN_TIMEOUT% goto :r_timeout
goto :r_poll
:r_done
ping -n 2 127.0.0.1 >nul 2>&1
set "RRC="
if exist "%RCFILE%" for /f "usebackq tokens=1" %%r in ("%RCFILE%") do set "RRC=%%r"
if not defined RRC goto :r_norc
if "%RRC%"=="0" goto :r_pass
>> "%RUN_RESULTS%" echo %ARCH%^|%RT%^|%RRC%^|FAIL^|%RL%^|%RLOG%
set /a N_RUN_FAIL+=1
if /i "%RL%"=="win32-emulation" (
  set /a N_EMU_RUN_FAIL+=1
) else (
  set /a N_NATIVE_RUN_FAIL+=1
)
goto :eof
:r_pass
>> "%RUN_RESULTS%" echo %ARCH%^|%RT%^|0^|PASS^|%RL%^|%RLOG%
set /a N_RUN_PASS+=1
if /i "%RL%"=="win32-emulation" (
  set /a N_EMU_RUN_PASS+=1
) else (
  set /a N_NATIVE_RUN_PASS+=1
)
goto :eof
:r_timeout
taskkill /F /IM "%RT%.exe" >nul 2>&1
del /q "%RMARK%" >nul 2>&1
>> "%RUN_RESULTS%" echo %ARCH%^|%RT%^|TIMEOUT^|TIMEOUT^|%RL%^|%RLOG%
set /a N_RUN_TIMEOUT+=1
if /i "%RL%"=="win32-emulation" (
  set /a N_EMU_RUN_TIMEOUT+=1
) else (
  set /a N_NATIVE_RUN_TIMEOUT+=1
)
goto :eof
:r_norc
>> "%RUN_RESULTS%" echo %ARCH%^|%RT%^|?^|NO_RC^|%RL%^|%RLOG%
set /a N_RUN_FAIL+=1
if /i "%RL%"=="win32-emulation" (
  set /a N_EMU_RUN_FAIL+=1
) else (
  set /a N_NATIVE_RUN_FAIL+=1
)
goto :eof

rem ===========================================================================
rem :finish -- write machine-readable summary, print it, report success.
rem ===========================================================================
:finish
> "%OUT%\summary.txt" echo harness=run_one.bat
>> "%OUT%\summary.txt" echo result=complete
>> "%OUT%\summary.txt" echo arch=%ARCH%
>> "%OUT%\summary.txt" echo cl=%CLVER%
>> "%OUT%\summary.txt" echo cl_arch=%CLARCH%
>> "%OUT%\summary.txt" echo vcvarsall=%VCVARSALL%
>> "%OUT%\summary.txt" echo vcvars_rc=%VCVARS_RC%
>> "%OUT%\summary.txt" echo src=%SRC%
>> "%OUT%\summary.txt" echo out=%OUT%
>> "%OUT%\summary.txt" echo run_timeout_s=%RUN_TIMEOUT%
>> "%OUT%\summary.txt" echo libs_compile_rc=%LIBS_RC%
>> "%OUT%\summary.txt" echo libs_compile_status=%LIBS_STATUS%
>> "%OUT%\summary.txt" echo gtest_compile_rc=%GTEST_RC%
>> "%OUT%\summary.txt" echo gtest_compile_status=%GTEST_STATUS%
>> "%OUT%\summary.txt" echo tests_total=%N_TESTS%
>> "%OUT%\summary.txt" echo tests_native=%N_NATIVE_TESTS%
>> "%OUT%\summary.txt" echo tests_win32_emulation=%N_EMU_TESTS%
>> "%OUT%\summary.txt" echo compile_pass=%N_COMPILE_PASS%
>> "%OUT%\summary.txt" echo compile_fail=%N_COMPILE_FAIL%
>> "%OUT%\summary.txt" echo link_ok=%N_LINK_OK%
>> "%OUT%\summary.txt" echo link_fail=%N_LINK_FAIL%
>> "%OUT%\summary.txt" echo link_skip=%N_LINK_SKIP%
>> "%OUT%\summary.txt" echo run_pass=%N_RUN_PASS%
>> "%OUT%\summary.txt" echo run_fail=%N_RUN_FAIL%
>> "%OUT%\summary.txt" echo run_timeout=%N_RUN_TIMEOUT%
>> "%OUT%\summary.txt" echo native_compile_pass=%N_NATIVE_COMPILE_PASS%
>> "%OUT%\summary.txt" echo native_compile_fail=%N_NATIVE_COMPILE_FAIL%
>> "%OUT%\summary.txt" echo native_link_ok=%N_NATIVE_LINK_OK%
>> "%OUT%\summary.txt" echo native_link_fail=%N_NATIVE_LINK_FAIL%
>> "%OUT%\summary.txt" echo native_link_skip=%N_NATIVE_LINK_SKIP%
>> "%OUT%\summary.txt" echo native_run_pass=%N_NATIVE_RUN_PASS%
>> "%OUT%\summary.txt" echo native_run_fail=%N_NATIVE_RUN_FAIL%
>> "%OUT%\summary.txt" echo native_run_timeout=%N_NATIVE_RUN_TIMEOUT%
>> "%OUT%\summary.txt" echo win32_emulation_compile_pass=%N_EMU_COMPILE_PASS%
>> "%OUT%\summary.txt" echo win32_emulation_compile_fail=%N_EMU_COMPILE_FAIL%
>> "%OUT%\summary.txt" echo win32_emulation_link_ok=%N_EMU_LINK_OK%
>> "%OUT%\summary.txt" echo win32_emulation_link_fail=%N_EMU_LINK_FAIL%
>> "%OUT%\summary.txt" echo win32_emulation_link_skip=%N_EMU_LINK_SKIP%
>> "%OUT%\summary.txt" echo win32_emulation_run_pass=%N_EMU_RUN_PASS%
>> "%OUT%\summary.txt" echo win32_emulation_run_fail=%N_EMU_RUN_FAIL%
>> "%OUT%\summary.txt" echo win32_emulation_run_timeout=%N_EMU_RUN_TIMEOUT%
>> "%OUT%\summary.txt" echo public_matrix_pass=%N_NATIVE_RUN_PASS%
>> "%OUT%\summary.txt" echo public_matrix_scope=native-layer-only; win32-emulation single-listed and excluded
>> "%OUT%\summary.txt" echo note=compile/link/run failures are recorded as results, never as passes; exit 0 only means this harness completed
>> "%OUT%\summary.txt" echo note_win32_emulation=win32-emulation uses the test-only src/tests/msvc POSIX shim (not an equivalent); its PASS is not POSIX/public-matrix evidence
echo [run_one] %ARCH% summary:
type "%OUT%\summary.txt"
exit /b 0

rem ===========================================================================
rem fatal / usage paths
rem ===========================================================================
:bad_out
echo [run_one] FATAL: invalid output root "%OUTROOT%"
exit /b 3

:bad_vcvarsall
echo [run_one] FATAL: vcvarsall.bat not found: %VCVARSALL%
if not exist "%OUT%" mkdir "%OUT%" 2>nul
> "%OUT%\summary.txt" echo harness_error=vcvarsall_not_found
>> "%OUT%\summary.txt" echo arch=%ARCH%
>> "%OUT%\summary.txt" echo vcvarsall=%VCVARSALL%
exit /b 4

:bad_src
echo [run_one] FATAL: incomplete source tree under "%SRC%" (need include\cxx14\cxx14.hpp, src\libs.cpp, tests\)
if not exist "%OUT%" mkdir "%OUT%" 2>nul
> "%OUT%\summary.txt" echo harness_error=source_tree_incomplete
>> "%OUT%\summary.txt" echo arch=%ARCH%
>> "%OUT%\summary.txt" echo src=%SRC%
exit /b 3

:bad_toolchain
echo [run_one] FATAL: cl/link not usable after vcvarsall %ARCH% (vcvars rc=%VCVARS_RC%)
if not exist "%OUT%" mkdir "%OUT%" 2>nul
> "%OUT%\summary.txt" echo harness_error=toolchain_not_available
>> "%OUT%\summary.txt" echo arch=%ARCH%
>> "%OUT%\summary.txt" echo vcvarsall=%VCVARSALL%
>> "%OUT%\summary.txt" echo vcvars_rc=%VCVARS_RC%
>> "%OUT%\summary.txt" echo vcvars_log=%VCVARS_LOG%
exit /b 4

:bad_clarch
if not exist "%OUT%" mkdir "%OUT%" 2>nul
> "%OUT%\summary.txt" echo harness_error=compiler_arch_mismatch
>> "%OUT%\summary.txt" echo arch=%ARCH%
>> "%OUT%\summary.txt" echo cl=%CLVER%
>> "%OUT%\summary.txt" echo cl_arch=%CLARCH%
>> "%OUT%\summary.txt" echo vcvarsall=%VCVARSALL%
>> "%OUT%\summary.txt" echo vcvars_rc=%VCVARS_RC%
>> "%OUT%\summary.txt" echo vcvars_log=%VCVARS_LOG%
exit /b 4

:usage
echo Usage: run_one.bat ^<x64^|x86^> ^<src-root^> ^<out-root^> [run-timeout-seconds]
echo Example: run_one.bat x64 src out 300
exit /b 2
