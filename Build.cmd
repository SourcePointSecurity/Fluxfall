@echo off
cd /d "%~dp0"
call "%USERPROFILE%\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" FluxEditor Win64 Development -Project="%CD%\Flux.uproject" -WaitMutex -NoHotReloadFromIDE
exit /b %ERRORLEVEL%
