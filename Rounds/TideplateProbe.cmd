@echo off
setlocal
set "STAGE=%~dp0..\Saved\Release13\TideplateProbe"
set "SRC=%~dp0..\Source\Flux"
if not exist "%SRC%\TideplateBook.h" exit /b 1
if not exist "%STAGE%" mkdir "%STAGE%"
pushd "%STAGE%"
if errorlevel 1 exit /b 1
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I"%SRC%" /Fe:TideplateProbe.exe "%~dp0TideplateProbe.cpp"
if errorlevel 1 exit /b 1
TideplateProbe.exe "%~dp0..\Content\Models"
if errorlevel 1 exit /b 1
popd
endlocal
