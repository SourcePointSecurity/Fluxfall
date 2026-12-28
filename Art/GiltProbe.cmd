@echo off
setlocal
pushd "%~dp0"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /W4 /WX /O1 /I"..\..\..\Tandem\Runtime\Source\Flux" /I"..\Source\Flux" GiltProbe.cpp
if errorlevel 1 exit /b 1
GiltProbe.exe > GiltTrace.txt
if errorlevel 1 exit /b 1
python -B -c "from pathlib import Path;import zlib;Path('GiltTrace.z').write_bytes(zlib.compress(Path('GiltTrace.txt').read_bytes(),9))"
popd
