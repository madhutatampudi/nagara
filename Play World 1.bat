@echo off
rem NAGARA - double-click to see the latest world 1 work (hill city terraces, places, loot, combat).
rem 1) Builds the game code so uncommitted changes are included (fast when nothing changed).
rem 2) Opens the open-world map on world 1 in a window.
rem The Unreal editor and any running game must be closed first, or the build fails.
rem Options (from a terminal):  "Play World 1.bat" nobuild      skip the build, play the last build
rem                             "Play World 1.bat" 7            use trail seed 7 instead of 1234
setlocal
set "UE=D:\UE\UE_5.8\Engine"
set "PROJ=%~dp0Nagara\Nagara.uproject"
set "SEED=1234"
set "BUILD=1"
if /i "%~1"=="nobuild" set "BUILD=0"
if not "%~1"=="" if /i not "%~1"=="nobuild" set "SEED=%~1"

if "%BUILD%"=="1" (
    echo Building NagaraEditor ^(close the editor if this fails^)...
    call "%UE%\Build\BatchFiles\Build.bat" NagaraEditor Win64 Development -Project="%PROJ%" -WaitMutex
    if errorlevel 1 (
        echo.
        echo BUILD FAILED - the newest code changes are NOT in the game. Close Unreal and the game, then try again.
        pause
        exit /b 1
    )
)

echo Starting world 1 ^(seed %SEED%^). Keys: Tab = map, H = moves, Q/G = items. The hill city is on the east ridge.
start "" "%UE%\Binaries\Win64\UnrealEditor.exe" "%PROJ%" /Game/Maps/Lvl_ForestWorldV2 -game -windowed -resx=1600 -resy=900 -NagaraWorld=1 -NagaraSeed=%SEED%
