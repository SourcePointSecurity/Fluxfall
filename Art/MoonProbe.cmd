@echo off
setlocal
pushd "%~dp0"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /W4 /WX /O1 /Fe:MoonProbe.exe MoonProbe.cpp
if errorlevel 1 exit /b 1
MoonProbe.exe > MoonSamples.txt
if errorlevel 1 exit /b 1
python -B -c "from pathlib import Path;import zlib;Path('MoonSamples.z').write_bytes(zlib.compress(Path('MoonSamples.txt').read_bytes(),9))"
if errorlevel 1 exit /b 1
popd
endlocal

