@echo off
setlocal
set "STAGE=%~dp0..\Saved\Release13\ArchipelagoProbe"
set "SRC=%~dp0..\Source\Flux"
if /I "%~1"=="--staged" set "SRC=%~dp0..\Saved\Release13\ArchipelagoReview\Source\Flux"
if not exist "%SRC%\ArchipelagoBook.h" exit /b 1
if not exist "%STAGE%" mkdir "%STAGE%"
pushd "%STAGE%"
if errorlevel 1 exit /b 1
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I"%SRC%" /Fe:ArchipelagoProbe.exe "%~dp0ArchipelagoProbe.cpp"
if errorlevel 1 exit /b 1
ArchipelagoProbe.exe
if errorlevel 1 exit /b 1
popd
endlocal
