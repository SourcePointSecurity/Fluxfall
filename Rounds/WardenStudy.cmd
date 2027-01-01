@echo off
setlocal
set "ROOT=%~dp0.."
set "RUN=%ROOT%\Saved\Release14\WardenChecks"
if not exist "%RUN%" mkdir "%RUN%"
pushd "%RUN%"
if errorlevel 1 exit /b 1
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /O2 /W4 /WX /I"%ROOT%\Source\Flux" /Fe:WardenStudy.exe "%ROOT%\Art\WardenStudy.cpp"
if errorlevel 1 exit /b 1
WardenStudy.exe WardenStudy.json
if errorlevel 1 exit /b 1
if /I "%~1"=="--update" (
 copy /B /Y WardenStudy.json "%ROOT%\Rounds\WardenStudy.json" >nul
) else (
 fc /b WardenStudy.json "%ROOT%\Rounds\WardenStudy.json" >nul
)
if errorlevel 1 exit /b 1
popd
endlocal
