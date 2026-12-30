@echo off
setlocal
set "STAGE=%~dp0..\Saved\Release13\RainfrontStudy"
set "SRC=%~dp0..\Source\Flux"

if not exist "%SRC%\RainfrontPlans.h" exit /b 1
if not exist "%STAGE%" mkdir "%STAGE%"
pushd "%STAGE%"
if errorlevel 1 exit /b 1
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I"%SRC%" /Fe:RainfrontStudy.exe "%~dp0RainfrontStudy.cpp"
if errorlevel 1 exit /b 1
RainfrontStudy.exe
if errorlevel 1 exit /b 1
popd
endlocal
