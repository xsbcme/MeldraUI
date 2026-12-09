@echo off
setlocal
cd /d "%~dp0"
set "BACKEND=%~1"
if not defined BACKEND set "BACKEND=Dx11"
set "CONFIG=%~2"
if not defined CONFIG set "CONFIG=Debug"
if /i "%BACKEND%"=="all" goto all
if not exist "build\vs2022\bin\%CONFIG%\VioletUI.Demo.%BACKEND%.exe" (
    echo Demo not found. Run Build.cmd %CONFIG% first. Backends: Dx9 Dx11 Dx12 Vulkan all.
    exit /b 1
)
start "" "build\vs2022\bin\%CONFIG%\VioletUI.Demo.%BACKEND%.exe"
exit /b 0
:all
for %%B in (Dx9 Dx11 Dx12 Vulkan) do (
    if not exist "build\vs2022\bin\%CONFIG%\VioletUI.Demo.%%B.exe" (
        echo Missing %%B demo. Run Build.cmd %CONFIG% with all backends enabled.
        exit /b 1
    )
)
for %%B in (Dx9 Dx11 Dx12 Vulkan) do start "" "build\vs2022\bin\%CONFIG%\VioletUI.Demo.%%B.exe"
