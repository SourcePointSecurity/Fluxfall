@echo off
setlocal
pushd "%~dp0"
if not exist "..\QA" mkdir "..\QA"
pushd "..\QA"
set "TMP=%CD%"
set "TEMP=%CD%"
set "SRC=..\Source\Flux"
set "BASE=..\..\..\Opaline\Runtime\Source\Flux"
if exist "%SRC%\SummitAct.h" set "BASE=%SRC%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /I"%SRC%" /I"%BASE%" /Fe:CustodianProbe.exe ..\Art\CustodianProbe.cpp
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /I"%SRC%" /I"%BASE%" /Fe:CustodianRoute.exe ..\Art\CustodianRoute.cpp
if errorlevel 1 exit /b 1
CustodianRoute.exe
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /I"%SRC%" /I"%BASE%" /Fe:CustodianAdapters.exe ..\Art\CustodianAdapters.cpp
if errorlevel 1 exit /b 1
CustodianAdapters.exe
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /I"%SRC%" /I"%BASE%" /Fe:CustodianPace.exe ..\Art\CustodianPace.cpp
if errorlevel 1 exit /b 1
CustodianPace.exe > CustodianPace.csv
if errorlevel 1 exit /b 1
CustodianProbe.exe --plot warnings > CustodianWarnings.txt
if errorlevel 1 exit /b 1
CustodianProbe.exe --stress > CustodianStress.txt
if errorlevel 1 exit /b 1
CustodianProbe.exe > CustodianSamples.txt
if errorlevel 1 exit /b 1
python -B -c "import zlib,pathlib;pathlib.Path('../Art/CustodianSamples.z').write_bytes(zlib.compress(pathlib.Path('CustodianSamples.txt').read_bytes(),9))"
if errorlevel 1 exit /b 1
popd
popd
endlocal
