# NAGARA - build the editor target, then optionally run automation tests.
#   powershell -File Tools\build_and_test.ps1                 # build only
#   powershell -File Tools\build_and_test.ps1 -Tests Nagara   # build, then run tests whose name contains "Nagara"
# The editor and game must be closed first.
param([string]$Tests = "", [string]$Show = "")

$proj = "D:\AI\Game\Nagara\Nagara.uproject"
& "D:\UE\UE_5.8\Engine\Build\BatchFiles\Build.bat" NagaraEditor Win64 Development "-Project=$proj" -WaitMutex |
    Select-String -Pattern "error|warning C|Result:" | Select-Object -Last 25 | ForEach-Object { $_.Line }
if ($LASTEXITCODE -ne 0) { exit 1 }

if ($Tests -ne "") {
    $log = "$env:TEMP\nagara_tests.log"
    & "D:\UE\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $proj "-ExecCmds=Automation RunTests $Tests" "-TestExit=Automation Test Queue Empty" -nullrhi -unattended -nosplash "-abslog=$log" | Out-Null
    $passed = (Select-String -Path $log -Pattern "Result=\{Success\}").Count
    $total = (Select-String -Path $log -Pattern "Test Completed\. Result=").Count
    "tests passed: $passed of $total"
    Select-String -Path $log -Pattern "Result=\{(?!Success)" | ForEach-Object { $_.Line -replace '^\[[^\]]+\]\[[^\]]+\]', '' }
    # failed expectations are logged as errors by the automation framework
    Select-String -Path $log -Pattern "LogAutomationController: Error:" | Select-Object -First 12 | ForEach-Object { ($_.Line -replace '^\[[^\]]+\]\[[^\]]+\]', '') }
    if ($Show -ne "") { Select-String -Path $log -Pattern $Show | ForEach-Object { ($_.Line -replace '^\[[^\]]+\]\[[^\]]+\]', '') } }
}
