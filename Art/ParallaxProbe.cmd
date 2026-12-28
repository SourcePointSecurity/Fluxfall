@echo off
setlocal
pushd "%~dp0"
if not defined PARALLAX_BASE set "PARALLAX_BASE=..\Source\Flux"
if not exist "..\QA" mkdir "..\QA"
pushd "..\QA"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I"..\Source\Flux" /I"%PARALLAX_BASE%" /Fe:ParallaxProbe.exe ..\Art\ParallaxProbe.cpp
if errorlevel 1 exit /b 1
ParallaxProbe.exe >Parallax.csv
if errorlevel 1 exit /b 1
python -B -c "from pathlib import Path;import zlib;Path('../Art/ParallaxSamples.z').write_bytes(zlib.compress(Path('Parallax.csv').read_bytes(),9))"
if errorlevel 1 exit /b 1
python -B ..\Art\ParallaxHarness.py
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I"..\Source\Flux" /I"%PARALLAX_BASE%" /Fe:ParallaxBindings.exe ParallaxBindings.cpp
if errorlevel 1 exit /b 1
ParallaxBindings.exe || exit /b 1
ParallaxBindings.exe ClassicSkyline || exit /b 1
ParallaxBindings.exe ClassicHorizon || exit /b 1
ParallaxBindings.exe BasicRailArt || exit /b 1
popd
popd
endlocal
