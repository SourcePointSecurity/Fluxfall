@echo off
setlocal
pushd "%~dp0"
set "TEMP=%CD%"
set "TMP=%CD%"
set "AURORA=..\Source\Flux"
set "BOOK=..\..\Arsenal\Review\Source\Flux"
if exist "%AURORA%\AuroraBook.h" set "BOOK=%AURORA%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /W4 /WX /O1 /I"%AURORA%" /I"%BOOK%" /Fe:AuroraProbe.exe AuroraProbe.cpp
if errorlevel 1 exit /b 1
AuroraProbe.exe > AuroraSamples.txt
if errorlevel 1 exit /b 1
python -B -c "from pathlib import Path;import zlib;Path('AuroraSamples.z').write_bytes(zlib.compress(Path('AuroraSamples.txt').read_bytes(),9))"
if errorlevel 1 exit /b 1
popd
endlocal
