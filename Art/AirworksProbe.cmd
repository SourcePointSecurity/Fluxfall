@echo off
setlocal
pushd "%~dp0"
python -B AirworksSurvey.py
if errorlevel 1 exit /b 1
pushd ..\QA
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /I. /I"..\Source\Flux" /nologo /std:c++20 /EHsc /O1 /W4 /WX /wd4456 /wd4101 /wd4189 /wd4244 /D_CRT_SECURE_NO_WARNINGS ..\Art\AirworksProbe.cpp /Fe:AirworksProbe.exe
if errorlevel 1 exit /b 1
AirworksProbe.exe %*
if errorlevel 1 exit /b 1
popd
popd
endlocal
