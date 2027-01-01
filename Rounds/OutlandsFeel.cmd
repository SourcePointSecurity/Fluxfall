@echo off
setlocal EnableExtensions
pushd "%~dp0.."
if errorlevel 1 exit /b 1
where cl >nul 2>nul
if errorlevel 1 (
  call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
  if errorlevel 1 goto failed
)
set "out=Saved\HighSeas\Outlands"
if not exist "%out%" mkdir "%out%"
if errorlevel 1 goto failed
cl /nologo /W4 /WX /O2 /EHsc /std:c++20 /permissive- /utf-8 /DFLUX_OUTLANDS_FEEL_PROBE Source\Flux\OutlandsFeelTests.cpp /Fo:"%out%\OutlandsFeel.obj" /Fe:"%out%\OutlandsFeel.exe"
if errorlevel 1 goto failed
"%out%\OutlandsFeel.exe"
if errorlevel 1 goto failed
popd
exit /b 0
:failed
popd
exit /b 1
