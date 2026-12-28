@echo off
setlocal
pushd "%~dp0"
if not exist "..\QA" mkdir "..\QA"
pushd "..\QA"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /Fe:FineryProbe.exe ..\Art\FineryProbe.cpp
if errorlevel 1 exit /b 1
FineryProbe.exe "..\Content\Models" > Finery.csv
if errorlevel 1 exit /b 1
popd
popd
endlocal
