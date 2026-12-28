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
python -B ..\Art\PursuitBindings.py "%BASE%"
if errorlevel 1 exit /b 1
copy /Y "%BASE%\RailSoles.h" ".\RailSoles.h" >nul
if errorlevel 1 exit /b 1
cl /nologo /I"." /W4 /WX /O2 /EHsc /std:c++17 /I"." /I"..\Source\Flux" /I"%BASE%" /Fe:PursuitBindings.exe PursuitBindings.cpp
if errorlevel 1 exit /b 1
PursuitBindings.exe
if errorlevel 1 exit /b 1
for %%f in (classic missing _near_head _mid_upper _far_torso) do (
    PursuitBindings.exe %%f
    if errorlevel 1 exit /b 1
)
popd
popd
endlocal
