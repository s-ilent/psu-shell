@echo off
setlocal
cd /d "%~dp0"
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x86" (
  echo Use an x86 Native Tools Command Prompt for Visual Studio.
  exit /b 1
)
if not exist build-settings mkdir build-settings
pushd settings
rc /nologo /fo ..\build-settings\schema.res schema.rc
if errorlevel 1 (popd & exit /b 1)
popd
pushd build-settings
set "IMGUI=..\third_party\imgui"
set "EXTRA=..\settings\imgui"
cl /nologo /O2 /MT /EHsc /std:c++17 /utf-8 /DUNICODE /D_UNICODE /I"%IMGUI%" /I"%IMGUI%\backends" /I"%EXTRA%" /I"%EXTRA%\backends" ..\settings\app.cpp "%IMGUI%\imgui.cpp" "%IMGUI%\imgui_draw.cpp" "%IMGUI%\imgui_tables.cpp" "%IMGUI%\imgui_widgets.cpp" "%IMGUI%\backends\imgui_impl_dx9.cpp" "%EXTRA%\backends\imgui_impl_win32.cpp" "%EXTRA%\misc\cpp\imgui_stdlib.cpp" schema.res /link /SUBSYSTEM:WINDOWS /OUT:PSUSettings.exe d3d9.lib user32.lib gdi32.lib imm32.lib dwmapi.lib shell32.lib ole32.lib uuid.lib bcrypt.lib comdlg32.lib
if errorlevel 1 (popd & exit /b 1)
copy /y PSUSettings.exe ..\PSUSettings.exe >nul
popd
echo Built PSUSettings.exe
