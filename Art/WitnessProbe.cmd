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
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /I"..\Source\Flux" /I"%BASE%" /Fe:WitnessProbe.exe ..\Art\WitnessProbe.cpp
if errorlevel 1 exit /b 1
WitnessProbe.exe > WitnessProbe.txt
if errorlevel 1 exit /b 1
python -B -c "import pathlib,zlib;pathlib.Path('../Art/WitnessSamples.z').write_bytes(zlib.compress(pathlib.Path('WitnessProbe.txt').read_bytes(),9))"
if errorlevel 1 exit /b 1
popd
popd
endlocal
