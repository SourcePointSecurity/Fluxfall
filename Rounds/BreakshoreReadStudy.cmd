@echo off
setlocal
set "ROOT=%~dp0.."
set "RUN=%ROOT%\Saved\Release14\ReadStudy"
if not exist "%RUN%" mkdir "%RUN%"
pushd "%RUN%"
if errorlevel 1 exit /b 1
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /W4 /WX /external:anglebrackets /external:W0 /I"%ROOT%\Source\Flux" /Fe:ReadStudy.exe "%ROOT%\Rounds\BreakshoreReadStudy.cpp"
if errorlevel 1 exit /b 1
ReadStudy.exe
if not "%errorlevel%"=="0" exit /b 1
if /i "%~1"=="--generate" goto done
fc /b "%ROOT%\Rounds\BreakshoreSignals.json" BreakshoreSignals.json >nul
if not "%errorlevel%"=="0" (
 echo Warning polygons have changed. Compare Rounds\BreakshoreSignals.json with Saved\Release14\ReadStudy\BreakshoreSignals.json.
 exit /b 1
)
echo Offline warning shapes match all six runtime forms and three timing steps.
:done
popd
exit /b 0
