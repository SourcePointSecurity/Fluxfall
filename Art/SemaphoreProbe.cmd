@echo off
setlocal
pushd "%~dp0"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /I"..\Source\Flux" /I"..\..\..\Rehearsal\Runtime\Source\Flux" /Fe:SemaphoreProbe.exe SemaphoreProbe.cpp
if errorlevel 1 exit /b 1
SemaphoreProbe.exe > SemaphoreSamples.txt
if errorlevel 1 exit /b 1
python -B -c "import zlib,pathlib;pathlib.Path('SemaphoreSamples.z').write_bytes(zlib.compress(pathlib.Path('SemaphoreSamples.txt').read_bytes(),9))"
popd
endlocal
