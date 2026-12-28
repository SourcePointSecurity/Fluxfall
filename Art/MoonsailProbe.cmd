@echo off
setlocal
pushd "%~dp0"
if not exist "..\QA" mkdir "..\QA"
pushd "..\QA"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /O2 /W4 /WX /EHsc /I"..\Source\Flux" ..\Art\MoonsailProbe.cpp /Fe:MoonsailProbe.exe
if errorlevel 1 exit /b 1
if /i "%~1"=="--bounds" (
  python -B "..\Art\MoonsailEnvelope.py"
  if errorlevel 1 exit /b 1
  MoonsailProbe.exe MoonsailHull.txt >MoonsailProbe.txt
) else (
  MoonsailProbe.exe >MoonsailProbe.txt
)
if errorlevel 1 exit /b 1
python -B -c "from pathlib import Path;import zlib;Path('../Art/MoonsailSamples.z').write_bytes(zlib.compress(Path('MoonsailProbe.txt').read_bytes(),9))"
if errorlevel 1 exit /b 1
popd
popd
endlocal
