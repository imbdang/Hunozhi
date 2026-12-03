@echo off
rem =====================================================================
rem  BUILD_ALL: build code + every partition bin + open PACK_UPDATE_TOOL.
rem    1. vendor\project_file\build.bat         -> user_code\[0]code.bin
rem    2. vendor\tools\pack_firmware.py --gen-only
rem         asr / dnn / user_code / user_file / voice bins; voice wav are
rem         silence-trimmed (the SDK bat does not trim, voice.bin then
rem         overflows into NV); then checks that everything fits before NV
rem    3. opens PACK_UPDATE_TOOL: press Refresh, then Packaging
rem  Double-click it, or run vendor\firmware\BUILD_ALL.bat
rem =====================================================================
setlocal
chcp 65001 >nul
set "PYTHONIOENCODING=utf-8"
pushd "%~dp0"

echo [1/3] build code
call "..\project_file\build.bat"
if errorlevel 1 goto fail

echo [2/3] partition bins + flash check
python "..\tools\pack_firmware.py" --gen-only
if errorlevel 1 goto fail

echo [3/3] PACK_UPDATE_TOOL: Refresh, then Packaging
start "" "..\sdk\tools\PACK_UPDATE_TOOL.exe"
popd
endlocal
exit /b 0

:fail
echo.
echo BUILD_ALL FAILED - see the message above
popd
pause
endlocal
exit /b 1
