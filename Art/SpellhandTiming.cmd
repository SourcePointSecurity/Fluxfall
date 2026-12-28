@echo off
setlocal
pushd "%~dp0"
if not exist "..\QA" mkdir "..\QA"
pushd "..\QA"
set "TEMP=%CD%"
set "TMP=%CD%"
if not defined SPELLHAND_BASE set "SPELLHAND_BASE=..\Source\Flux"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I"..\Source\Flux" /I"%SPELLHAND_BASE%" /Fe:SpellhandTiming.exe ..\Art\SpellhandTiming.cpp
if errorlevel 1 exit /b 1
SpellhandTiming.exe >SpellhandTiming.txt
if errorlevel 1 exit /b 1
python -B -c "from pathlib import Path;import zlib;Path('../Art/SpellhandTiming.z').write_bytes(zlib.compress(Path('SpellhandTiming.txt').read_bytes(),9))"
if errorlevel 1 exit /b 1
popd
popd
endlocal
