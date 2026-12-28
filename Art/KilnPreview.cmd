@echo off
setlocal
pushd "%~dp0"
if not exist "..\QA" mkdir "..\QA"
pushd "..\QA"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1

cl /nologo /std:c++17 /O2 /W4 /WX /EHsc ..\Art\KilnLens.cpp /Fe:KilnLens.exe
if errorlevel 1 exit /b 1
python -B ..\Art\KilnStudy.py %*
if errorlevel 1 exit /b 1
popd
popd
endlocal
