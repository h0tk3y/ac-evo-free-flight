@echo off
setlocal
cd /d "%~dp0"
if not defined VSCMD_VER (
  for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
)
if defined VSROOT call "%VSROOT%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 -no_logo
if not exist build mkdir build
if not exist dist mkdir dist
cl /nologo /std:c++20 /EHsc /O2 /MT /W4 /WX /guard:cf /DUNICODE /D_UNICODE FreeFlight.cpp /Fo:build\FreeFlight.obj /Fe:dist\FreeFlight.exe /link /DYNAMICBASE /NXCOMPAT bcrypt.lib
exit /b %errorlevel%
