@echo off
setlocal
pushd "%~dp0"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /W4 /WX /O1 /Fe:MaelProbe.exe MaelProbe.cpp
if errorlevel 1 exit /b 1
MaelProbe.exe > MaelSamples.txt
if errorlevel 1 exit /b 1
python -B -c "from pathlib import Path;import zlib;Path('MaelSamples.z').write_bytes(zlib.compress(Path('MaelSamples.txt').read_bytes(),9))"
if errorlevel 1 exit /b 1
popd
endlocal
