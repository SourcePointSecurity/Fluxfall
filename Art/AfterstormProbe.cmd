@echo off
setlocal
pushd "%~dp0"
set "STAGE=%CD%"
set "SRC=%CD%\..\Source\Flux"
set "BASE=%CD%\..\..\..\..\..\Source\Flux"
if exist "%SRC%\SustainRate.h" set "BASE=%SRC%"
if not exist "%BASE%\SustainRate.h" exit /b 1
if not exist "%STAGE%\..\Saved\AfterstormProbe" mkdir "%STAGE%\..\Saved\AfterstormProbe"
pushd "%STAGE%\..\Saved\AfterstormProbe"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I"%SRC%" /I"%BASE%" /Fe:AfterstormProbe.exe "%STAGE%\AfterstormProbe.cpp"
if errorlevel 1 exit /b 1
AfterstormProbe.exe > AfterstormSamples.txt
if errorlevel 1 exit /b 1
python -B -c "from pathlib import Path;import os,zlib;Path(os.environ['STAGE'],'AfterstormSamples.z').write_bytes(zlib.compress(Path('AfterstormSamples.txt').read_bytes(),9))"
if errorlevel 1 exit /b 1
popd
popd
endlocal
