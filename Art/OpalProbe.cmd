@echo off
setlocal
pushd "%~dp0"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O1 /EHsc /std:c++17 /I"..\Source\Flux" /I"..\..\..\Rivet\Runtime\Source\Flux" /Fe:OpalProbe.exe OpalProbe.cpp
if errorlevel 1 exit /b 1
OpalProbe.exe > OpalSamples.txt
if errorlevel 1 exit /b 1
python -B -c "import zlib,pathlib;pathlib.Path('OpalSamples.z').write_bytes(zlib.compress(pathlib.Path('OpalSamples.txt').read_bytes(),9))"
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /I"..\Source\Flux" /I"..\..\..\Rivet\Runtime\Source\Flux" /Fe:OpalAdapters.exe OpalAdapters.cpp
if errorlevel 1 exit /b 1
OpalAdapters.exe > OpalWarnings.txt
if errorlevel 1 exit /b 1
python -B OpalSelected.py
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /I"..\Source\Flux" /I"..\..\..\Rivet\Runtime\Source\Flux" /Fe:OpalDancers.exe OpalDancers.cpp
if errorlevel 1 exit /b 1
OpalDancers.exe
if errorlevel 1 exit /b 1
popd
endlocal
