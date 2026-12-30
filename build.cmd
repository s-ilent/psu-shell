@echo off
setlocal
cd /d "%~dp0"
python quality\verify_install_plan.py || exit /b 1
set "NATIVE_SHARED_FLAGS="
if "%PSU_NATIVE_SHARED_CANDIDATE%"=="1" (
  python graphics\tools\embed_native_shared.py --check || exit /b 1
  set "NATIVE_SHARED_FLAGS=/DPSU_NATIVE_SHARED_CANDIDATE=1"
)
rem x86 Native Tools Command Prompt for Visual Studio
set "UI_TRACE_FLAGS="
if "%PSU_UI_RESEARCH_TRACE%"=="1" set "UI_TRACE_FLAGS=/DPSU_UI_RESEARCH_TRACE=1"
if "%PSU_DOF_TEST_STARTUP%"=="1" set "UI_TRACE_FLAGS=%UI_TRACE_FLAGS% /DPSU_DOF_TEST_STARTUP=1"
set "PSU_BUILD_ID=unknown"
for /f %%i in ('git rev-parse --short HEAD 2^>nul') do set "PSU_BUILD_ID=%%i"
set "PSU_COMMIT_FLAG=/DPSU_BUILD_COMMIT=\"%PSU_BUILD_ID%\""
cl /nologo /c /O2 /GS- /TC /Zl %PSU_COMMIT_FLAG% %UI_TRACE_FLAGS% %NATIVE_SHARED_FLAGS% /DEXPERIMENT=13 /DWORLD_LABELS=1 /DWORLD_REFINEMENT=1 /DWORLD_DIALOGUE=1 /DRADAR_REFINEMENT=1 trace.c /Fotrace.obj || exit /b 1
cl /nologo /c /O2 /GS- /TC /Zl modules\controller_direct.c /Focontroller_direct.obj || exit /b 1
cl /nologo /c /O2 /GS- /TC /Zl core\config_parse.c /Foconfig_parse.obj || exit /b 1
cl /nologo /c /O2 /GS- /TC /Zl core\patch_plan.c /Fopatch_plan.obj || exit /b 1
cl /nologo /c /O2 /GS- /TC /Zl modules\input_lifecycle.c /Foinput_lifecycle.obj || exit /b 1
link /nologo /dll /machine:x86 /entry:DllMain@12 /nodefaultlib /export:DirectInput8Create=_ProxyDirectInput8Create@20 /out:dinput8.dll trace.obj controller_direct.obj config_parse.obj patch_plan.obj input_lifecycle.obj kernel32.lib || exit /b 1
exit /b 0
