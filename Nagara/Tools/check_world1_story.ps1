# Local World 1 regression runs. Never share a log between processes or launch two GPU clients.
param(
    [ValidateSet('Bridge','Missions','Combat','Boss','Map7','Map42')]
    [string[]] $Checks = @('Bridge','Missions'),
    [int] $Repeat = 1
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$engine = 'D:\UE\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe'
$folder = Join-Path $root ("Saved\Review\Story_" + (Get-Date -Format yyyyMMdd_HHmmss))
foreach ($round in 1..$Repeat) {
    foreach ($check in $Checks) {
        if (Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue) { throw 'Another Unreal process is running' }
        $run = Join-Path $folder "$check-$round"
        New-Item -Path $run -ItemType Directory -Force | Out-Null
        $log = Join-Path $run 'game.log'
        $map = '/Game/Maps/Lvl_ForestWorldV2'
        $extra = @('-NagaraWorld=1','-NagaraForestDraft','-NagaraTraceFrames')
        switch ($check) {
            Bridge { $extra += @('-NagaraSeed=1234','-NagaraBridgeCheck','-NagaraFrameCap=60') }
            Missions { $extra += @('-NagaraSeed=7','-NagaraMissionCheck','-NagaraFrameCap=60') }
            Combat { $map = '/Game/Maps/Test/Lvl_CombatArena'; $extra = @('-NagaraCombatCheck') }
            Boss { $map = '/Game/Maps/Test/Lvl_CombatArena'; $extra = @('-NagaraCombatCheck','-NagaraBossOnly') }
            Map7 { $extra += @('-NagaraSeed=7','-NagaraMapCheck','-NagaraFrameCap=60') }
            Map42 { $extra += @('-NagaraSeed=42','-NagaraMapCheck','-NagaraFrameCap=60') }
        }
        $launch = @("`"$root\Nagara.uproject`"", $map, '-game','-windowed','-ResX=1920','-ResY=1080','-nosplash','-unattended',
            "-abslog=`"$log`"", "-NagaraShotDir=`"$run`"", '-ini:Engine:[Core.Log]:LogNagaraEnemy=Verbose',
            '-ini:Engine:[Core.Log]:LogNagaraAudio=Verbose') + $extra
        Write-Output "$check -> $log"
        $game = Start-Process -FilePath $engine -ArgumentList $launch -WindowStyle Hidden -PassThru
        if (!$game.WaitForExit(540000)) { throw "Timed out. Check PID $($game.Id) and $log" }
        $summary = Select-String -Path $log -Pattern 'NAGARA_CHECK (SUMMARY|side missions:)|NAGARA_BRIDGE_CHECK'
        Select-String -Path $log -Pattern 'NAGARA_CHECK .*FAIL|NAGARA_DRAFT|NAGARA_WARMUP|NAGARA_AUDIO loaded|Fatal error|Assertion failed' |
            ForEach-Object { $_.Line }
        if (!$summary -or $game.ExitCode -ne 0) { throw "No normal completion for $check. See $log" }
        $summary.Line
        if ($check -eq 'Bridge' -and @(Select-String -Path $log -Pattern 'NAGARA_DRAFT BR01 ').Count -ne 1) {
            throw 'Expected one bridge line'
        }
    }
}
