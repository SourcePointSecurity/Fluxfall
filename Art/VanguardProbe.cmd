@echo off
setlocal
pushd "%~dp0"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /I..\..\..\Moonwell\VanguardBase\Source\Flux /nologo /std:c++17 /EHsc /W4 /WX /O1 /Fe:VanguardProbe.exe VanguardProbe.cpp
if errorlevel 1 exit /b 1
VanguardProbe.exe > VanguardSamples.txt
if errorlevel 1 exit /b 1
python -B -c "from pathlib import Path;import zlib;Path('VanguardSamples.z').write_bytes(zlib.compress(Path('VanguardSamples.txt').read_bytes(),9))"
if errorlevel 1 exit /b 1
popd
endlocal



