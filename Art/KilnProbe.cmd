@echo off
setlocal
pushd "%~dp0"
if not exist "..\QA" mkdir "..\QA"
pushd "..\QA"
set "TEMP=%CD%"
set "TMP=%CD%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
if exist "..\Source\Flux\Pursuit.h" copy /y "..\Source\Flux\Pursuit.h" "Pursuit.h" >nul
if not exist "Stub" mkdir Stub
>Stub\CoreMinimal.h echo using int32 = int;
cl /I. /IStub /nologo /std:c++17 /O2 /W4 /WX /EHsc /I"..\Source\Flux" ..\Art\KilnProbe.cpp /Fe:KilnProbe.exe
if errorlevel 1 exit /b 1
if /i "%~1"=="--bounds" (
  python -B "..\Art\KilnPoses.py"
  if errorlevel 1 exit /b 1
  KilnProbe.exe KilnHull.txt >KilnProbe.txt
) else (
  KilnProbe.exe >KilnProbe.txt
)
if errorlevel 1 exit /b 1
python -B -c "from pathlib import Path;import zlib;Path('../Art/KilnSamples.z').write_bytes(zlib.compress(Path('KilnProbe.txt').read_bytes(),9))"
if errorlevel 1 exit /b 1
popd
popd
endlocal
