@echo off
cd /d "%~dp0"
if not exist Binaries\Win64\UnrealEditor-Flux.dll (
  call Build.cmd
  if errorlevel 1 exit /b 1
)
start "" "%USERPROFILE%\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%CD%\Flux.uproject" -game -windowed -ResX=1600 -ResY=900 -NoSplash -NoLiveCoding -ExecCmds="t.MaxFPS 120"

