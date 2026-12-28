@echo off
setlocal
pushd "%~dp0"
set "TEMP=%CD%"
set "TMP=%CD%"
python -B MillsNative.py
if errorlevel 1 exit /b 1
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /W4 /WX /O1 /Fe:MillsProbe.exe MillsProbe.cpp
if errorlevel 1 exit /b 1
MillsProbe.exe
if errorlevel 1 exit /b 1
MillsProbe.exe BasicRailArt
if errorlevel 1 exit /b 1
popd
endlocal
