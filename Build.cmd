@echo off
setlocal
cd /d "%~dp0"
set "CONFIG=%~1"
if not defined CONFIG set "CONFIG=Debug"
set "CMAKE=cmake"
where cmake >nul 2>nul
if errorlevel 1 set "CMAKE=C:\Program Files\CMake\bin\cmake.exe"
"%CMAKE%" --preset windows-vs2022
if errorlevel 1 exit /b 1
"%CMAKE%" --build build\vs2022 --config "%CONFIG%" --parallel
if errorlevel 1 exit /b 1
echo Build succeeded. Run RunDemo.cmd or RunAllDemos.cmd.
