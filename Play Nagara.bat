@echo off
rem NAGARA - double-click to play.
rem Uses the packaged game (Build\Windows\Nagara.exe) when it exists; otherwise runs the project through Unreal
rem without the editor window (needs the engine at D:\UE\UE_5.8). Both start at the title menu.

set "EXE=%~dp0Build\Windows\Nagara.exe"
if exist "%EXE%" (
    start "" "%EXE%"
    exit /b
)

set "UE=D:\UE\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%UE%" (
    echo Unreal Engine not found at %UE%
    pause
    exit /b 1
)
start "" "%UE%" "%~dp0Nagara\Nagara.uproject" -game -windowed -resx=1920 -resy=1080
