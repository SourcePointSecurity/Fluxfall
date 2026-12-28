@echo off
setlocal
pushd "%~dp0"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /O1 /EHsc /std:c++17 /I"..\Source\Flux" /Fe:RivetProbe.exe RivetProbe.cpp
if errorlevel 1 exit /b 1
RivetProbe.exe > RivetTrace.txt
if errorlevel 1 exit /b 1
popd
endlocal
