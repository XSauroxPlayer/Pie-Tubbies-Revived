@echo off
rem Builds wrapper\bin\winmm.dll (32-bit, Visual Studio 2022 C++ tools). tools\build.py then makes the game folder.
setlocal
set VSCMD_SKIP_SENDTELEMETRY=1
for %%e in (Community Professional Enterprise BuildTools) do if not defined VC if exist "%ProgramFiles%\Microsoft Visual Studio\2022\%%e\VC\Auxiliary\Build\vcvars32.bat" set "VC=%ProgramFiles%\Microsoft Visual Studio\2022\%%e\VC\Auxiliary\Build\vcvars32.bat"
if not defined VC echo Visual Studio 2022 C++ tools not found & exit /b 1
call "%VC%" >nul 2>nul
if not exist "%~dp0wrapper\bin" mkdir "%~dp0wrapper\bin"
cd /d "%~dp0wrapper\bin"
cl /nologo /LD /MT /O2 /W4 /wd4152 /utf-8 /DWIN32_LEAN_AND_MEAN /D_CRT_SECURE_NO_WARNINGS /D_WIN32_WINNT=0x0A00 ^
  ..\src\main.c ..\src\files.c ..\src\audio.c ..\src\window.c ..\src\log.c ..\src\winmm_fwd.c ^
  /Fe:winmm.dll /link /DEF:..\src\winmm.def /MANIFEST:NO user32.lib gdi32.lib shell32.lib
