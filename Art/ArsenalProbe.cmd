@echo off
setlocal
pushd "%~dp0"
set "SRC=%CD%\..\Source\Flux"
set "CORE=%SRC%"
set "RUN=%CD%\..\Saved\AtelierChecks"
if not exist "%CORE%\AfterstormCycle.h" (
 set "CORE=%CD%\..\..\..\..\Source\Flux"
 set "RUN=%CD%\..\QA\Study"
)
if not exist "%CORE%\AfterstormCycle.h" exit /b 2
if not exist "%RUN%" mkdir "%RUN%"
set "PROBE=%CD%\ArsenalProbe.cpp"
pushd "%RUN%"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /W4 /O2 /EHsc /I"%SRC%" /I"%CORE%" /Fe:Study.exe "%PROBE%"
if errorlevel 1 exit /b 1
Study.exe AtelierPoses.bin
if errorlevel 1 exit /b 1
popd
popd
endlocal
