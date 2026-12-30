@echo off
setlocal
cd /d "%~dp0"
rem Run from an x86 Native Tools Command Prompt (MSVC + Windows SDK).
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x86" (
  echo Use the x86 Native Tools Command Prompt for Visual Studio.
  exit /b 1
)
set "IMGUI_DIR=%CD%\third_party\imgui"
if not exist "%IMGUI_DIR%\imgui.h" (
  echo Bundled ImGui sources are missing. Re-extract the archive.
  exit /b 1
)
findstr /r /c:"^#define IMGUI_VERSION_NUM *19312 *$" "%IMGUI_DIR%\imgui.h" >nul || (
  echo ERROR: Expected bundled ImGui version 19312.
  exit /b 1
)
python quality\verify_install_plan.py || exit /b 1
set "NATIVE_SHARED_FLAGS="
if "%PSU_NATIVE_SHARED_CANDIDATE%"=="1" (
  python graphics\tools\embed_native_shared.py --check || exit /b 1
  set "NATIVE_SHARED_FLAGS=/DPSU_NATIVE_SHARED_CANDIDATE=1"
)
if not exist build-imgui mkdir build-imgui
set "PERF_FLAGS="
if "%PSU_PERF_TRACE%"=="1" set "PERF_FLAGS=/DPSU_PERF_TRACE=1"
if "%PSU_DOF_TEST_STARTUP%"=="1" set "PERF_FLAGS=%PERF_FLAGS% /DPSU_DOF_TEST_STARTUP=1"
pushd build-imgui
set "UI_TRACE_FLAGS="
if "%PSU_UI_RESEARCH_TRACE%"=="1" set "UI_TRACE_FLAGS=/DPSU_UI_RESEARCH_TRACE=1"
set "PSU_BUILD_ID=unknown"
for /f %%i in ('git rev-parse --short HEAD 2^>nul') do set "PSU_BUILD_ID=%%i"
set "PSU_COMMIT_FLAG=/DPSU_BUILD_COMMIT=\"%PSU_BUILD_ID%\""
cl /nologo /c /O2 /GS- /MT /TC /DPSU_WITH_IMGUI %PERF_FLAGS% %PSU_COMMIT_FLAG% %UI_TRACE_FLAGS% %NATIVE_SHARED_FLAGS% /DEXPERIMENT=13 /DWORLD_LABELS=1 /DWORLD_REFINEMENT=1 /DWORLD_DIALOGUE=1 /DRADAR_REFINEMENT=1 ..\trace.c /Fotrace.obj || goto fail
cl /nologo /c /O2 /GS- /MT /TC /DPSU_WITH_IMGUI ..\modules\controller_direct.c /Focontroller_direct.obj || goto fail
cl /nologo /c /O2 /GS- /MT /TC /DPSU_WITH_IMGUI ..\core\config_parse.c /Foconfig_parse.obj || goto fail
cl /nologo /c /O2 /GS- /MT /TC /DPSU_WITH_IMGUI ..\core\patch_plan.c /Fopatch_plan.obj || goto fail
cl /nologo /c /O2 /GS- /MT /TC /DPSU_WITH_IMGUI ..\modules\input_lifecycle.c /Foinput_lifecycle.obj || goto fail
cl /nologo /c /O2 /MT /EHsc /std:c++17 /I"%IMGUI_DIR%" /I"%IMGUI_DIR%\backends" ..\debug\imgui_overlay.cpp ..\debug\safe_memory_win32.cpp ..\debug\debug_socket.cpp "%IMGUI_DIR%\imgui.cpp" "%IMGUI_DIR%\imgui_draw.cpp" "%IMGUI_DIR%\imgui_tables.cpp" "%IMGUI_DIR%\imgui_widgets.cpp" "%IMGUI_DIR%\backends\imgui_impl_dx9.cpp" || goto fail
rem CRT startup is intentional for the C++ dependency. Output replaces the single root DLL.
link /nologo /dll /machine:x86 /export:DirectInput8Create=_ProxyDirectInput8Create@20 /out:dinput8.dll trace.obj controller_direct.obj config_parse.obj patch_plan.obj input_lifecycle.obj imgui_overlay.obj safe_memory_win32.obj debug_socket.obj imgui.obj imgui_draw.obj imgui_tables.obj imgui_widgets.obj imgui_impl_dx9.obj kernel32.lib user32.lib d3d9.lib imm32.lib gdi32.lib ws2_32.lib || goto fail
copy /y dinput8.dll ..\dinput8.dll >nul || goto fail
del /q dinput8.dll
popd
echo SUCCESS: ImGui-enabled x86 dinput8.dll built at "%CD%\dinput8.dll".
echo Copy that DLL and psu-fix.ini beside PsuIlluminusOff.exe. DebugOverlay=1 opens automatically; F10 hides it.
exit /b 0
:fail
popd
echo ERROR: ImGui build failed. The root DLL was not intentionally replaced by a failed compile or link.
exit /b 1
