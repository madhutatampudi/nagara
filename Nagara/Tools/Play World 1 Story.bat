@echo off
setlocal
rem Uses the latest compiled local build. The normal World 1 shortcut still launches without the draft.
set "UE=D:\UE\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%UE%" exit /b 1
start "NAGARA World 1" "%UE%" "%~dp0..\Nagara.uproject" /Game/Maps/Lvl_ForestWorldV2 -game -windowed -ResX=1920 -ResY=1080 -NagaraWorld=1 -NagaraSeed=1234 -NagaraForestDraft -NagaraFrameCap=60 -NagaraTraceFrames -nosplash
