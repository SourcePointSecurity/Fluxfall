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
copy /Y "%BASE%\RailSoles.h" ".\RailSoles.h" >nul
if errorlevel 1 exit /b 1
cl /nologo /I"." /W4 /WX /O2 /EHsc /std:c++17 /I"..\Source\Flux" /I"%BASE%" /Fe:PursuitProbe.exe ..\Art\PursuitProbe.cpp
if errorlevel 1 exit /b 1
PursuitProbe.exe > PursuitProbe.txt
if errorlevel 1 exit /b 1
python -B -c "import pathlib,zlib;pathlib.Path('../Art/PursuitSamples.z').write_bytes(zlib.compress(pathlib.Path('PursuitProbe.txt').read_bytes(),9))"
if errorlevel 1 exit /b 1
popd
popd
endlocal
