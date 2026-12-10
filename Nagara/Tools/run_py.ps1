param([string]$Script, [string]$Log = "D:\AI\Game\Nagara\Saved\script_run.log")
& "D:\UE\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\AI\Game\Nagara\Nagara.uproject" -run=pythonscript "-script=D:\AI\Game\Nagara\Tools\Python\$Script" -unattended -nullrhi -nosplash -AllowCommandletRendering "-abslog=$Log" | Out-Null
Select-String -Path $Log -Pattern "LogPython: (NAGARA|Error)" | ForEach-Object { $_.Line -replace '^\[[^\]]+\]\[[^\]]+\]','' }
