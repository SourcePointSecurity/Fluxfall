@echo off
setlocal
pushd "%~dp0"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /W4 /WX /O1 /I"..\Source\Flux" TandemProbe.cpp
if errorlevel 1 exit /b 1
TandemProbe.exe > TandemTrace.txt
if errorlevel 1 exit /b 1
python -B -c "from pathlib import Path;import zlib;Path('TandemTrace.z').write_bytes(zlib.compress(Path('TandemTrace.txt').read_bytes(),9))"
popd
