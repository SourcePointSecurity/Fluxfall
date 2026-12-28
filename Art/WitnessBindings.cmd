@echo off
setlocal
set "BASE=%~f1"
pushd "%~dp0"
if not defined BASE set "BASE=%CD%\..\Source\Flux"
if not exist "..\QA" mkdir "..\QA"
pushd "..\QA"
set "TMP=%CD%"
set "TEMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
python -B ..\Art\WitnessBindings.py "%BASE%"
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /I"..\Source\Flux" /I"%BASE%" /Fe:WitnessBindings.exe WitnessBindings.cpp
if errorlevel 1 exit /b 1
WitnessBindings.exe
if errorlevel 1 exit /b 1
for %%f in (classic _iris _lid _hood) do (
    WitnessBindings.exe %%f
    if errorlevel 1 exit /b 1
)
popd
popd
endlocal
