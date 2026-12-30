@echo off
setlocal
set "ROOT=%~dp0.."
set "RUN=%ROOT%\Saved\AtelierChecks"
if not exist "%RUN%" mkdir "%RUN%"
pushd "%RUN%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /O2 /W4 /WX /I"%ROOT%\Source\Flux" /Fe:AtelierPlayback.exe "%ROOT%\Art\AtelierPlayback.cpp"
if errorlevel 1 exit /b 1
AtelierPlayback.exe AtelierPlayback.tsv
if errorlevel 1 exit /b 1
if /I "%~1"=="--update" (
 copy /B /Y AtelierPlayback.tsv "%ROOT%\Rounds\AtelierPlayback.tsv" >nul
) else (
 fc /b AtelierPlayback.tsv "%ROOT%\Rounds\AtelierPlayback.tsv" >nul
)
if errorlevel 1 exit /b 1
popd
endlocal
