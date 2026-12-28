@echo off
setlocal
pushd "%~dp0"
set "TEMP=%CD%"
set "TMP=%CD%"
set "VIGIL=..\Source\Flux"
if not exist "%VIGIL%\VigilRules.h" set "VIGIL=..\..\Vigil\Runtime\Source\Flux"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /W4 /WX /O1 /I"..\Source\Flux" /I"%VIGIL%" ZenithProbe.cpp
if errorlevel 1 exit /b 1
ZenithProbe.exe > ZenithTrace.txt
if errorlevel 1 exit /b 1
python -B -c "from pathlib import Path;import zlib;Path('ZenithTrace.z').write_bytes(zlib.compress(Path('ZenithTrace.txt').read_bytes(),9))"
popd
