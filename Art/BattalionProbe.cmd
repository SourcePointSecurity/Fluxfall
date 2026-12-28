@echo off
setlocal
pushd "%~dp0"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /I"../../../Afterimage/Base/Source/Flux" /std:c++17 /EHsc /W4 /WX /O1 /Fe:BattalionProbe.exe BattalionProbe.cpp
if errorlevel 1 exit /b 1
BattalionProbe.exe > BattalionSamples.txt
if errorlevel 1 exit /b 1
python -B BattalionPose.py
if errorlevel 1 exit /b 1
popd
endlocal
