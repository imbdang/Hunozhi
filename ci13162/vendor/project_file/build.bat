@echo off
setlocal enabledelayedexpansion
rem =====================================================================
rem  Clean build for Offline_voice_control
rem  Replaces the CI-Tool extension build button (which expects the old
rem  projects/<name>/ layout and doesn't detect this flat project).
rem  Run it from a terminal:  vendor\project_file\build.bat
rem  If your RISC-V toolchain moves, edit COMPILER_PATH below.
rem =====================================================================

set "COMPILER_PATH=D:\Compiler\riscv-nuclei-elf-gcc-9.2.0\gcc_fix_raissrc\bin"
set "TOOLS_BIN=%~dp0..\sdk\tools\build-tools\bin"
set "PATH=%TOOLS_BIN%;%COMPILER_PATH%;%PATH%"
set "PROJECT_NAME=Offline_voice_control"

pushd "%~dp0"

echo [build] cleaning ...
make clean

echo [build] compiling ...
make
set "RC=%ERRORLEVEL%"

popd

if "%RC%"=="0" (
    echo [build] DONE  -^>  vendor\project_file\build\Offline_voice_control.elf  ^&  vendor\firmware\user_code\[0]code.bin
) else (
    echo [build] FAILED ^(exit %RC%^)
)

endlocal & exit /b %RC%
