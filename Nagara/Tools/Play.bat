@echo off
rem NAGARA - double-click to play the open world map (Lvl_ForestWorldV2) in a window.
rem Optional: drag nothing in; to pick a world, run from a terminal:  Play.bat 7      (seed 7)
rem           Play.bat 7 2   (seed 7, level 2)
rem Close the game before anything is rebuilt.
set SEED=
set LEVEL=
if not "%~1"=="" set SEED=-NagaraSeed=%~1
if not "%~2"=="" set LEVEL=-NagaraLevel=%~2
start "" "D:\UE\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" "D:\AI\Game\Nagara\Nagara.uproject" /Game/Maps/Lvl_ForestWorldV2 -game -windowed -resx=1600 -resy=900 %SEED% %LEVEL%
