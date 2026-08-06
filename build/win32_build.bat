@echo off
setlocal enabledelayedexpansion

set "PF=%ProgramFiles%"
set "PF86=%ProgramFiles(x86)%"

where cl >nul 2>nul
if errorlevel 1 (
  set "VCVARSALL="
  if defined EDITORVIEW0_VCVARS set "VCVARSALL=%EDITORVIEW0_VCVARS%"
  if not defined VCVARSALL (
    set "VSWHERE=!PF86!\Microsoft Visual Studio\Installer\vswhere.exe"
    if exist "!VSWHERE!" (
      for /f "usebackq delims=" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%I"
      if defined VSROOT set "VCVARSALL=!VSROOT!\VC\Auxiliary\Build\vcvarsall.bat"
    )
  )
  if not defined VCVARSALL if exist "!PF!\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" set "VCVARSALL=!PF!\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat"
  if not defined VCVARSALL if exist "!PF!\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvarsall.bat" set "VCVARSALL=!PF!\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvarsall.bat"
  if not defined VCVARSALL if exist "!PF!\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvarsall.bat" set "VCVARSALL=!PF!\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvarsall.bat"
  if not defined VCVARSALL if exist "!PF!\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" set "VCVARSALL=!PF!\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat"
  if not defined VCVARSALL (
    echo [win32_build] Failed to locate MSVC. Set EDITORVIEW0_VCVARS.
    exit /b 1
  )
  call "!VCVARSALL!" x64
  if errorlevel 1 exit /b 1
)

set "SCRIPT_DIR=%~dp0"
for %%I in ("%SCRIPT_DIR%..") do set "ROOT=%%~fI"
if not defined EDITORVIEW0_EDITOR0_DIR for %%I in ("%ROOT%\..\editor0-ecr15b-physical-extraction") do set "EDITORVIEW0_EDITOR0_DIR=%%~fI"
if not defined EDITORVIEW0_UI0_DIR set "EDITORVIEW0_UI0_DIR=%USERPROFILE%\workspace\projects\devze-ro\ui0"
if not defined EDITORVIEW0_GROUND0_DIR for %%I in ("%ROOT%\..\ground0-os-file-publish-no-replace-product-snapshot") do set "EDITORVIEW0_GROUND0_DIR=%%~fI"

powershell -NoProfile -ExecutionPolicy Bypass -File "%ROOT%\scripts\check_dependencies.ps1" -Editor0Dir "%EDITORVIEW0_EDITOR0_DIR%" -Ui0Dir "%EDITORVIEW0_UI0_DIR%" -Ground0Dir "%EDITORVIEW0_GROUND0_DIR%"
if errorlevel 1 exit /b 1

set "OUT_DIR=%ROOT%\build\win32"
if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"
pushd "%OUT_DIR%"
cl /nologo /std:c11 /W4 /WX /Zi /FS /Od /MD /D_CRT_SECURE_NO_WARNINGS ^
  /I "%ROOT%\code" ^
  /I "%EDITORVIEW0_EDITOR0_DIR%\code" ^
  /I "%EDITORVIEW0_UI0_DIR%\code" ^
  /I "%EDITORVIEW0_GROUND0_DIR%\code" ^
  /Fe"editorview0_tests.exe" ^
  "%EDITORVIEW0_GROUND0_DIR%\code\base\base_unicode.c" ^
  "%EDITORVIEW0_GROUND0_DIR%\code\base\base_text_edit.c" ^
  "%EDITORVIEW0_GROUND0_DIR%\code\base\base_text_history.c" ^
  "%EDITORVIEW0_UI0_DIR%\code\ui0.c" ^
  "%ROOT%\code\editorview0.c" ^
  "%ROOT%\code\tests\editorview0_tests_main.c"
if errorlevel 1 (
  popd
  exit /b 1
)
popd
echo [win32_build] Strict EditorView0 API 1 build succeeded.
if "%1"=="no_run" exit /b 0
"%OUT_DIR%\editorview0_tests.exe" %*
exit /b %ERRORLEVEL%

