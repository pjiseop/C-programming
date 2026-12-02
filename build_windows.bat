@echo off
setlocal
pushd "%~dp0" || exit /b 1

where cl.exe >nul 2>&1
if not errorlevel 1 goto msvc

where gcc.exe >nul 2>&1
if errorlevel 1 goto no_compiler
gcc -dumpmachine | findstr /i /c:"mingw" >nul
if errorlevel 1 goto no_compiler

:mingw
gcc -std=c11 -O2 -Wall -Wextra -finput-charset=UTF-8 omok.c ui.c -o omok.exe -mwindows -static-libgcc -luser32 -lgdi32 -lwinmm
if errorlevel 1 goto failed
goto built

:msvc
cl /nologo /TC /std:c11 /utf-8 /O2 /MT /Fe:omok.exe omok.c ui.c /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
if errorlevel 1 goto failed

:built
echo Build complete. Double-click omok.exe to play.
popd
pause
exit /b 0

:no_compiler
echo Windows C compiler not found. Use MinGW-w64 or run this from a Visual Studio Developer Command Prompt.
goto end_error

:failed
echo Build failed. See the compiler output above.

:end_error
popd
pause
exit /b 1
