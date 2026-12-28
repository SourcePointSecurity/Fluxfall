@echo off
setlocal
pushd "%~dp0"
if not exist "..\QA" mkdir "..\QA"
pushd "..\QA"
set "TMP=%CD%"
set "TEMP=%CD%"
set "SRC=..\Source\Flux"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /I"%SRC%" /Fe:RedoubtSamples.exe ..\Art\RedoubtSamples.cpp
if errorlevel 1 exit /b 1
RedoubtSamples.exe > RedoubtSamples.txt
if errorlevel 1 exit /b 1
RedoubtSamples.exe --stress > RedoubtStress.txt
if errorlevel 1 exit /b 1
python -B -c "import zlib,pathlib;pathlib.Path('../Art/RedoubtSamples.z').write_bytes(zlib.compress(pathlib.Path('RedoubtSamples.txt').read_bytes(),9))"
if errorlevel 1 exit /b 1
popd
popd
endlocal
