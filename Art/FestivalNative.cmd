@echo off
setlocal
pushd "%~dp0"
if not exist "..\QA" mkdir "..\QA"
pushd "..\QA"
set "TMP=%CD%"
set "TEMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
python -B ..\Art\FestivalNative.py
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /Fe:FestivalTest.exe FestivalTest.cpp
if errorlevel 1 exit /b 1
FestivalTest.exe > FestivalCommands.log
if errorlevel 1 exit /b 1
findstr PASS FestivalCommands.log
for %%s in (1 2 3) do (
    FestivalTest.exe %%s
    if errorlevel 1 exit /b 1
)
popd
popd
endlocal
