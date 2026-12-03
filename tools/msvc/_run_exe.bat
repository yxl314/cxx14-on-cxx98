@echo off
rem ===========================================================================
rem _run_exe.bat -- internal helper for run_one.bat (do not call directly).
rem
rem Runs one test executable asynchronously (the caller starts this script in a
rem background cmd), records its exit code, then removes the "running" marker
rem file that the caller polls. Keeping this in a separate script lets the
rem caller implement a portable per-test timeout without GNU `timeout`.
rem
rem %1 = exe path, %2 = run log, %3 = rc file, %4 = running marker
rem ===========================================================================
"%~1" > "%~2" 2>&1
rem NOTE: write via (echo ...)^>file so a leading "0" cannot be parsed as a
rem lhredirect of stdin (the classic "echo 0^>file" batch pitfall).
(echo %ERRORLEVEL%)> "%~3"
del /q "%~4" >nul 2>&1
exit /b 0
