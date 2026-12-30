@echo off
setlocal
pushd "%~dp0.."
if not exist "QA\Partner" mkdir "QA\Partner"
if not exist "QA\Partner" exit /b 1
set "TEMP=%CD%\QA\Partner"
set "TMP=%TEMP%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
>QA\Partner\CoreMinimal.h echo using int32 = int;
set "INC=/IQA\Partner /ISource\Flux"
if not exist "Source\Flux\EscortRig.h" set "INC=%INC% /I..\Partners /I..\..\..\Source\Flux"
cl %INC% /nologo /std:c++17 /O2 /W4 /WX /EHsc Art\PartnerProbe.cpp /FoQA\Partner\Poses.obj /FeQA\Partner\Poses.exe
if errorlevel 1 exit /b 1
QA\Partner\Poses.exe QA\Partner\Poses.bin
if errorlevel 1 exit /b 1
python -B -c "from pathlib import Path;import zlib;Path('Art/PartnerPoses.z').write_bytes(zlib.compress(Path('QA/Partner/Poses.bin').read_bytes(),9))"
if errorlevel 1 exit /b 1
popd
endlocal
