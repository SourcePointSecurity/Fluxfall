@echo off
setlocal
cd /d "%~dp0"
set "OMP_NUM_THREADS=1"
set "OPENBLAS_NUM_THREADS=1"
set "MKL_NUM_THREADS=1"
if not exist "%CD%\Scratch" mkdir "%CD%\Scratch"
set "TEMP=%CD%\Scratch"
set "TMP=%CD%\Scratch"
set "BLENDER_USER_CONFIG=%CD%\Scratch"
set "BLENDER_USER_SCRIPTS=%CD%\Scratch"
set "BLENDER_USER_DATAFILES=%CD%\Scratch"
"C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" --background --factory-startup --threads 1 --python-exit-code 1 --python Art/Breakwater.py
if errorlevel 1 exit /b 1
python -B Art/Measure.py


