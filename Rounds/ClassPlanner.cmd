@echo off
setlocal EnableExtensions
pushd "%~dp0.."
if errorlevel 1 exit /b 1
where cl >nul 2>nul
if errorlevel 1 (
  call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
  if errorlevel 1 goto failed
)
set "out=Saved\Release13\ClassPlanner"
if not exist "%out%" mkdir "%out%"
if errorlevel 1 goto failed
for %%i in (ClassTalentProbe ClassArtProbe) do (
  cl /nologo /W4 /WX /O2 /EHsc /std:c++20 /permissive- /utf-8 /I Source\Flux Rounds\%%i.cpp /Fo:"%out%\%%i.obj" /Fe:"%out%\%%i.exe"
  if errorlevel 1 goto failed
  "%out%\%%i.exe"
  if errorlevel 1 goto failed
)
cl /nologo /W4 /WX /O2 /EHsc /std:c++20 /permissive- /utf-8 /I Source\Flux Rounds\ClassScreenProbe.cpp /Fo:"%out%\ClassScreenProbe.obj" /Fe:"%out%\ClassScreenProbe.exe"
if errorlevel 1 goto failed
if /i "%~1"=="--probes" goto done
python -B Art\classes.py %*
if errorlevel 1 goto failed
python -B Rounds\ClassGear.py %*
if errorlevel 1 goto failed
:done
popd
exit /b 0
:failed
popd
exit /b 1
