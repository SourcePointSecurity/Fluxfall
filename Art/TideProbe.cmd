@echo off
setlocal
pushd "%~dp0"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O1 /EHsc /std:c++17 /I"..\Source\Flux" /I"..\..\..\Rivet\Runtime\Source\Flux" /Fe:TideProbe.exe TideProbe.cpp
if errorlevel 1 exit /b 1
TideProbe.exe > TideSamples.txt
if errorlevel 1 exit /b 1
python -B -c "import zlib,pathlib;pathlib.Path('TideSamples.z').write_bytes(zlib.compress(pathlib.Path('TideSamples.txt').read_bytes(),9))"
cl /nologo /W4 /WX /O1 /EHsc /std:c++17 /I"..\Source\Flux" /I"..\..\..\Rivet\Runtime\Source\Flux" /Fe:TideCombatProbe.exe TideCombatProbe.cpp
if errorlevel 1 exit /b 1
TideCombatProbe.exe
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O1 /EHsc /std:c++17 /I"..\Source\Flux" /I"..\..\..\Rivet\Runtime\Source\Flux" /Fe:TideAdapters.exe TideAdapters.cpp
if errorlevel 1 exit /b 1
TideAdapters.exe > TideWarnings.txt
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /I"..\Source\Flux" /I"..\..\..\Rivet\Runtime\Source\Flux" /Fe:TidePerf.exe TidePerf.cpp
if errorlevel 1 exit /b 1
TidePerf.exe
if errorlevel 1 exit /b 1
popd
endlocal
