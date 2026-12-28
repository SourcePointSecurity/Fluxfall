@echo off
setlocal
pushd "%~dp0"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /W4 /WX /O1 /I"..\Source\Flux" /Fe:SlipstreamProbe.exe SlipstreamProbe.cpp
if errorlevel 1 exit /b 1
SlipstreamProbe.exe > SlipstreamSamples.txt
if errorlevel 1 exit /b 1
python -B SlipstreamPose.py
if errorlevel 1 exit /b 1
popd
endlocal
