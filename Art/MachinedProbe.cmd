@echo off
setlocal
pushd "%~dp0"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O1 /EHsc /std:c++17 /I"..\Source\Flux" /Fe:MachinedProbe.exe MachinedProbe.cpp
if errorlevel 1 exit /b 1
MachinedProbe.exe > MachinedTrace.txt
if errorlevel 1 exit /b 1
popd
endlocal
