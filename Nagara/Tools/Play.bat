@echo off
rem NAGARA - double-click to play the open world map (Lvl_ForestWorldV2) in a window, always on the newest code.
rem Builds the game code first (fast when nothing changed). Close Unreal and any running game first.
rem From a terminal:  Play.bat 7      (seed 7)
rem                   Play.bat 7 2    (seed 7, level 2)
setlocal
set "UE=D:\UE\UE_5.8\Engine"
set "PROJ=D:\AI\Game\Nagara\Nagara.uproject"
set SEED=
set LEVEL=
if not "%~1"=="" set SEED=-NagaraSeed=%~1
if not "%~2"=="" set LEVEL=-NagaraLevel=%~2

call "%UE%\Build\BatchFiles\Build.bat" NagaraEditor Win64 Development -Project="%PROJ%" -WaitMutex
if errorlevel 1 (
    echo BUILD FAILED - the newest code changes are NOT in the game. Close Unreal and the game, then try again.
    pause
    exit /b 1
)
start "" "%UE%\Binaries\Win64\UnrealEditor.exe" "%PROJ%" /Game/Maps/Lvl_ForestWorldV2 -game -windowed -resx=1600 -resy=900 %SEED% %LEVEL%
