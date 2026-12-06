# NAGARA - run the POI model scripts in headless Blender (no window). Owner asked for headless runs, 2026-11-29.
#   run_poi.ps1 -Build build_poi_temple.py -Check SM_POI_GrandTemple -Render SM_POI_GrandTemple
#   run_poi.ps1 -Build build_poi_city_layout.py -City    (hill city layout on the real ground: poi_check.check_city)
#   run_poi.ps1 -Build build_poi_city_kit.py -Check SM_City_*      (hill city kit: kit rules, wildcard; or -Kit <names>)
# Prints the POI_* lines; the full Blender log goes to Saved/Review/poi/logs/<stamp>.log. Exit code 1 when a check fails.
param(
    [string[]]$Build = @(),
    [string[]]$Check = @(),
    [string[]]$Kit = @(),
    [string[]]$Render = @(),
    [switch]$City,
    [string]$Out = "D:/AI/Game/Nagara/Saved/Review/poi",
    [string]$Blender = "D:\AI\Blender\blender.exe"
)
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$logDir = Join-Path $Out "logs"
New-Item -ItemType Directory -Force $logDir | Out-Null
$log = Join-Path $logDir ("poi_" + (Get-Date -Format "yyyyMMdd_HHmmss") + ".log")
$argsList = @("-b", "--factory-startup", "--python-exit-code", "1", "--python", (Join-Path $here "poi_run.py"), "--")
if ($Build.Count) { $argsList += "--build"; $argsList += $Build }
if ($Check.Count) { $argsList += "--check"; $argsList += $Check }
if ($Kit.Count) { $argsList += "--kit"; $argsList += $Kit }
if ($City) { $argsList += "--city" }
if ($Render.Count) { $argsList += "--render"; $argsList += $Render }
$argsList += @("--out", $Out)
& $Blender @argsList *> $log
$code = $LASTEXITCODE
Get-Content $log | Where-Object { $_ -match "^POI_|Traceback|Error|error:" } | Select-Object -First 80
"BLENDER_EXIT $code  log=$log"
exit $code
