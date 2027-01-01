@echo off
setlocal
set "ROOT=%~dp0.."
set "RUN=%ROOT%\Saved\Release14\Crest"
if not exist "%RUN%" mkdir "%RUN%"
pushd "%RUN%"
if errorlevel 1 exit /b 1
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /O2 /W4 /WX /I"%ROOT%\Source\Flux" /Fe:CrestStudy.exe "%ROOT%\Rounds\BreakshoreCrestStudy.cpp"
if errorlevel 1 exit /b 1
CrestStudy.exe Poses.csv
if errorlevel 1 exit /b 1
popd
exit /b 0
