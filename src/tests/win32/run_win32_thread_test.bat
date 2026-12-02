@echo off
rem ===========================================================================
rem cxx14 Win32 thread backend standalone test (MSVC x64/x86)
rem
rem Usage:
rem   run_win32_thread_test.bat x64
rem   run_win32_thread_test.bat x86
rem
rem Requires VS2022+ MSVC (cl 19.51+). vcvarsall.bat is located in this order:
rem   1) %VCVARSALL% (explicit override)
rem   2) %ProgramFiles%\Microsoft Visual Studio\20*\VC\Auxiliary\Build\vcvarsall.bat
rem   3) %ProgramFiles(x86)%\Microsoft Visual Studio\20*\VC\Auxiliary\Build\vcvarsall.bat
rem   4) D:\Program Files\Microsoft Visual Studio\VC\Auxiliary\Build\vcvarsall.bat
rem Flags: /W4 /WX -- the library header must compile warning-free at the
rem highest warning level.
rem Output: win32_thread_test_<arch>.exe; exit code = number of failed checks
rem (0 = all passed).
rem ===========================================================================
setlocal

set ARCH=%~1
if "%ARCH%"=="" set ARCH=x64
if /i not "%ARCH%"=="x64" if /i not "%ARCH%"=="x86" (
  echo usage: %~nx0 [x64^|x86]
  exit /b 2
)
if /i "%ARCH%"=="x64" set VCVARS_ARCH=amd64
if /i "%ARCH%"=="x86" set VCVARS_ARCH=x86

cd /d "%~dp0"
rem include/ may be a copied header tree next to this script, or fall back
rem to the repository src/include (when running inside the worktree).
if exist "%~dp0include\cxx14\cxx14.hpp" (
  set "INC=%~dp0include"
) else (
  set "INC=%~dp0..\..\include"
)

rem ---- locate vcvarsall ----
set "VCVARS_FOUND="
if defined VCVARSALL if exist "%VCVARSALL%" set "VCVARS_FOUND=%VCVARSALL%"
if not defined VCVARS_FOUND for /d %%d in ("%ProgramFiles%\Microsoft Visual Studio\20*") do (
  if exist "%%~d\VC\Auxiliary\Build\vcvarsall.bat" set "VCVARS_FOUND=%%~d\VC\Auxiliary\Build\vcvarsall.bat"
)
if not defined VCVARS_FOUND for /d %%d in ("%ProgramFiles(x86)%\Microsoft Visual Studio\20*") do (
  if exist "%%~d\VC\Auxiliary\Build\vcvarsall.bat" set "VCVARS_FOUND=%%~d\VC\Auxiliary\Build\vcvarsall.bat"
)
if not defined VCVARS_FOUND if exist "D:\Program Files\Microsoft Visual Studio\VC\Auxiliary\Build\vcvarsall.bat" (
  set "VCVARS_FOUND=D:\Program Files\Microsoft Visual Studio\VC\Auxiliary\Build\vcvarsall.bat"
)
if not defined VCVARS_FOUND (
  echo ERROR: vcvarsall.bat not found; set VCVARSALL to its full path and retry.
  exit /b 3
)

echo === vcvarsall %VCVARS_ARCH% ===
echo "%VCVARS_FOUND%"
call "%VCVARS_FOUND%" %VCVARS_ARCH% >nul
if errorlevel 1 (
  echo ERROR: vcvarsall failed
  exit /b 3
)

echo === compiler ===
cl 2>&1 | findstr /C:"Version"

set OBJDIR=%~dp0obj_%ARCH%
if not exist "%OBJDIR%" mkdir "%OBJDIR%"

echo === compile win32_thread_test.cpp (%ARCH%) ===
cl /nologo /std:c++14 /EHsc /utf-8 /W4 /WX /I"%INC%" ^
   /Fe:"%~dp0win32_thread_test_%ARCH%.exe" /Fo:"%OBJDIR%\\" ^
   "%~dp0win32_thread_test.cpp"
if errorlevel 1 (
  echo COMPILE_FAILED
  exit /b 4
)

echo === run win32_thread_test_%ARCH%.exe ===
"%~dp0win32_thread_test_%ARCH%.exe"
set RC=%ERRORLEVEL%
echo.
echo RESULT_%ARCH%: exitcode=%RC%
exit /b %RC%
