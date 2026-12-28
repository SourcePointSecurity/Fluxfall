@echo off
setlocal
set "BASE=%~f1"
pushd "%~dp0"
if not defined BASE set "BASE=%CD%\..\Source\Flux"
if not exist "..\QA" mkdir "..\QA"
pushd "..\QA"
set "TMP=%CD%"
set "TEMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\vc\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
python -B ..\Art\AirwareNative.py "%BASE%"
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /Fe:AirwareTest.exe AirwareTest.cpp
if errorlevel 1 exit /b 1
AirwareTest.exe
if errorlevel 1 exit /b 1
AirwareTest.exe classic
if errorlevel 1 exit /b 1
popd
popd
endlocal
