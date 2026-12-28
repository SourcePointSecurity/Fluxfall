@echo off
setlocal
pushd "%~dp0"
if not exist "..\QA" mkdir "..\QA"
if "%~1"=="" (set "READER=..\Source\Flux\RailArt.cpp") else (set "READER=%~f1")
python -B RedoubtNative.py "..\Source\Flux" "%READER%"
if errorlevel 1 exit /b 1
pushd "..\QA"
set "TMP=%CD%"
set "TEMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
for %%s in (0 1) do (
    cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /DUE_BUILD_SHIPPING=%%s /I"..\Source\Flux" /Fe:RedoubtNative.exe RedoubtNative.cpp
    if errorlevel 1 exit /b 1
    RedoubtNative.exe
    if errorlevel 1 exit /b 1
)
popd
popd
endlocal
