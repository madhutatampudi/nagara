@echo off
rem NAGARA - double-click to play from the title menu, always on the newest code.
rem 1) Builds the game code (fast when nothing changed) so the newest changes are in.
rem 2) Starts the project through Unreal without the editor window.
rem There is no packaged build any more (old ones were deleted 2026-12-07 because they ran stale code).
rem Close the Unreal editor and any running game first, or the build fails.
rem To skip the build:  "Play Nagara.bat" nobuild
setlocal
set "UE=D:\UE\UE_5.9\Engine"
set "PROJ=%~dp0Nagara\Nagara.uproject"

if /i not "%~1"=="nobuild" (
    echo Building NagaraEditor ^(close the editor and any game if this fails^)...
    call "%UE%\Build\BatchFiles\Build.bat" NagaraEditor Win64 Development -Project="%PROJ%" -WaitMutex
    if errorlevel 1 (
        echo.
        echo BUILD FAILED - the newest code changes are NOT in the game. Close Unreal and the game, then try again.
        pause
        exit /b 1
    )
)

start "" "%UE%\Binaries\Win64\UnrealEditor.exe" "%PROJ%" -game -windowed -resx=1920 -resy=1080
