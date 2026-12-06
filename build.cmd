@echo off
setlocal
set "REQUIEM_VS_INSTALL="
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "REQUIEM_VS_INSTALL=%%i"
if not defined REQUIEM_VS_INSTALL exit /b 1
call "%REQUIEM_VS_INSTALL%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\FetchDependencies.ps1"
if errorlevel 1 exit /b 1
cmake -S "%~dp0." -B "%~dp0build" -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=RelWithDebInfo -DBUILD_TESTING=ON
if errorlevel 1 exit /b 1
cmake --build "%~dp0build" %*
