@echo off
setlocal
pushd "%~dp0"
if not exist "..\QA" mkdir "..\QA"
pushd "..\QA"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
if not exist "..\Source\Flux\BrandRules.h" copy /y "..\..\..\..\..\Source\Flux\BrandRules.h" "BrandRules.h" >nul
cl /I. /I"..\Source\Flux" /nologo /std:c++17 /O2 /W4 /WX /EHsc ..\Art\TallyProbe.cpp /Fe:TallyProbe.exe
if errorlevel 1 exit /b 1
TallyProbe.exe
if errorlevel 1 exit /b 1
copy /y TallyMotion.csv ..\Art\TallyMotion.csv >nul
popd
popd
endlocal
