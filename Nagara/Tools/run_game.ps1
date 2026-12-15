# NAGARA - map scripts, navmesh bakes and scripted checks, with the output trimmed to what matters.
#   -Script phase5_world_map.py                     run an editor Python script headless
#   -Nav /Game/Maps/Lvl_ForestWorldV2 [-Dynamic]      bake a map's navmesh (full editor, quits by itself)
#   -Check /Game/Maps/Lvl_ForestWorldV2 -Flag NagaraMapCheck [-Extra "-NagaraSeed=7"] [-Show "regex"]
param([string]$Script = "", [string]$Nav = "", [switch]$Dynamic, [string]$Check = "", [string]$Flag = "", [string]$Extra = "",
      [string]$Show = "NAGARA_CHECK", [int]$TimeoutSec = 480, [int]$ResX = 1280, [int]$ResY = 720)

$root = Split-Path $PSScriptRoot   # the project this copy of the script sits in, so each worktree builds and runs itself
$proj = "$root\Nagara.uproject"
$bin = "D:\UE\UE_5.9\Engine\Binaries\Win64"
function Clean($line) { $line -replace '^\[[^\]]+\]\[[^\]]+\]', '' -replace '^\w+: (Display|Verbose|Warning): ', '' }

if ($Script -ne "") {
    $log = "$env:TEMP\nagara_script.log"
    & "$bin\UnrealEditor-Cmd.exe" $proj -run=pythonscript "-script=$root\Tools\Python\$Script" -unattended -nullrhi -nosplash "-abslog=$log" | Out-Null
    Select-String -Path $log -Pattern "NAGARA:|LogPython: Error" | Select-Object -Last 14 | ForEach-Object { Clean $_.Line }
}
if ($Nav -ne "") {
    $env:NAGARA_NAV_MAP = $Nav
    $env:NAGARA_NAV_DYNAMIC = $(if ($Dynamic) { "1" } else { "0" })
    $log = "$env:TEMP\nagara_nav.log"
    $p = Start-Process "$bin\UnrealEditor.exe" -ArgumentList "`"$proj`"", "`"-ExecCmds=py $($root -replace '\\','/')/Tools/Python/build_navmesh.py`"", '-unattended', '-nosplash', "`"-abslog=$log`"" -PassThru
    if (-not $p.WaitForExit($TimeoutSec * 1000)) { "NAV TIMEOUT"; Stop-Process -Id $p.Id -Force }
    Select-String -Path $log -Pattern "NAGARA: (runtime|navmesh saved|path search)|LogPython: Error: .*(property|search)" | Select-Object -First 4 | ForEach-Object { Clean $_.Line }
}
if ($Check -ne "") {
    $log = "$env:TEMP\nagara_check.log"
    $args2 = @("`"$proj`"", $Check, '-game', "-$Flag", '-windowed', "-resx=$ResX", "-resy=$ResY", '-nosplash', "`"-abslog=$log`"")
    if ($Extra -ne "") { $args2 += $Extra.Split(' ') }
    $p = Start-Process "$bin\UnrealEditor.exe" -ArgumentList $args2 -PassThru
    if (-not $p.WaitForExit($TimeoutSec * 1000)) { "TIMEOUT after $TimeoutSec s"; Stop-Process -Id $p.Id -Force }
    Select-String -Path $log -Pattern $Show | ForEach-Object { Clean $_.Line }
    Select-String -Path $log -Pattern "Fatal error|Assertion failed|Unhandled Exception" | Select-Object -First 3 | ForEach-Object { Clean $_.Line }
}
