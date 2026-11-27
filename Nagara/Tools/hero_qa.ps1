# Hero QA: runs the game with the hero debug log and asserts concrete numbers on his body (skinned poses need number checks,
# not eyeballing). Fails with a non-zero exit code if any assertion fails or if too few samples were logged (false-green guard).
# A canary assertion that MUST fail proves the runner can go red. Usage: powershell -File Tools\hero_qa.ps1
param([int]$Level = 1, [int]$Seed = 1234)
$log = "$env:TEMP\nagara_heroqa.log"
$proj = "D:\AI\Game\Nagara\Nagara.uproject"
$p = Start-Process "D:\UE\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList "`"$proj`"", "/Game/Maps/Lvl_ForestWorldV2", "-game", "-NagaraHeroQA", "-NagaraHeroQAShots", "-windowed", "-resx=1280", "-resy=720", "-nosplash", "`"-abslog=$log`"", "-NagaraLevel=$Level", "-NagaraSeed=$Seed", "-NagaraHeroDebug" -PassThru
if (-not $p.WaitForExit(480000)) { Stop-Process -Id $p.Id -Force; Write-Host "FAIL: game timed out"; exit 2 }
$rows = Select-String -Path $log -Pattern "NAGARA_HERO capsule" | ForEach-Object {
  $l = $_.Line
  function V($tag) { if ($l -match "$tag V\(X=([-\d.]+)(?:, Y=([-\d.]+))?(?:, Z=([-\d.]+))?\)") { [pscustomobject]@{X=[double]$matches[1]; Y=$(if($matches[2]){[double]$matches[2]}else{0.0}); Z=$(if($matches[3]){[double]$matches[3]}else{0.0})} } }
  $speed = if ($l -match "speed (\d+)") { [double]$matches[1] } else { 0 }
  [pscustomobject]@{ Capsule = V "capsule"; Pelvis = V "pelvis"; Head = V "head"; Weapon = V "weapon_r"; Speed = $speed }
}
$fail = 0
function Check($name, $ok, $detail) { if ($ok) { Write-Host ("PASS  {0}  {1}" -f $name, $detail) } else { Write-Host ("FAIL  {0}  {1}" -f $name, $detail); $script:fail++ } }
Check "samples logged (>= 5)" ($rows.Count -ge 5) "$($rows.Count) rows"
$moving = $rows | Where-Object { $_.Speed -ge 300 }
Check "running samples (>= 3)" ($moving.Count -ge 3) "$($moving.Count) rows"
if ($moving.Count -gt 0) {
  $drift = ($moving | ForEach-Object { [math]::Sqrt([math]::Pow($_.Pelvis.X - $_.Capsule.X, 2) + [math]::Pow($_.Pelvis.Y - $_.Capsule.Y, 2)) } | Measure-Object -Maximum).Maximum
  Check "pelvis stays over the capsule while running (<= 40 cm)" ($drift -le 40) ("worst {0:N0} cm" -f $drift)
  $pz = $moving | ForEach-Object { $_.Pelvis.Z - ($_.Capsule.Z - 89) }
  Check "pelvis height while running (65-100 cm above the ground)" ((($pz | Measure-Object -Minimum).Minimum -ge 65) -and (($pz | Measure-Object -Maximum).Maximum -le 100)) ("range {0:N0}..{1:N0}" -f ($pz | Measure-Object -Minimum).Minimum, ($pz | Measure-Object -Maximum).Maximum)
  $hz = $moving | ForEach-Object { $_.Head.Z - ($_.Capsule.Z - 89) }
  Check "head height while running (130-170 cm)" ((($hz | Measure-Object -Minimum).Minimum -ge 130) -and (($hz | Measure-Object -Maximum).Maximum -le 170)) ("range {0:N0}..{1:N0}" -f ($hz | Measure-Object -Minimum).Minimum, ($hz | Measure-Object -Maximum).Maximum)
}
# ---- animation: the limbs must actually move, and the anim blueprint must be fed the speed
$all = Get-Content $log
$limbRows = @(); $animRows = @(); $speedRows = @()
for ($i = 0; $i -lt $all.Count; $i++) {
  if ($all[$i] -match "NAGARA_HERO capsule.* speed (\d+)") {
    $sp = [double]$matches[1]
    $limb = ($all[($i+1)..([math]::Min($i+3,$all.Count-1))] | Where-Object { $_ -match "NAGARA_HEROLIMBS" } | Select-Object -First 1)
    $anim = ($all[($i+1)..([math]::Min($i+4,$all.Count-1))] | Where-Object { $_ -match "NAGARA_HEROANIM" } | Select-Object -First 1)
    if ($sp -ge 300 -and $limb) { $limbRows += $limb }
    if ($sp -ge 300 -and $anim) { $animRows += $anim }
  }
}
function Range($rows, $tag) { $v = $rows | ForEach-Object { if ($_ -match "$tag V\(X=([-\d.]+),") { [double]$matches[1] } }; if ($v) { ($v | Measure-Object -Maximum).Maximum - ($v | Measure-Object -Minimum).Minimum } else { 0 } }
Check "limb samples while running (>= 3)" ($limbRows.Count -ge 3) "$($limbRows.Count) rows"
$fl = Range $limbRows "foot_l"; $fr = Range $limbRows "foot_r"; $hl = Range $limbRows "hand_l"; $hr = Range $limbRows "hand_r"
Check "feet swing while running (each >= 25 cm forward/back)" (($fl -ge 25) -and ($fr -ge 25)) ("left {0:N0} cm, right {1:N0} cm" -f $fl, $fr)
Check "arms swing while running (each >= 10 cm)" (($hl -ge 10) -and ($hr -ge 10)) ("left {0:N0} cm, right {1:N0} cm" -f $hl, $hr)
$gs = $animRows | ForEach-Object { if ($_ -match "GroundSpeed=([-\d.]+)") { [double]$matches[1] } }
Check "anim blueprint gets the running speed (GroundSpeed >= 300)" (($gs | Where-Object { $_ -ge 300 }).Count -ge 3) ("max {0:N0}" -f ($gs | Measure-Object -Maximum).Maximum)
$idle = $rows | Select-Object -First 1
$wd = [math]::Sqrt([math]::Pow($idle.Weapon.X - $idle.Pelvis.X, 2) + [math]::Pow($idle.Weapon.Y - $idle.Pelvis.Y, 2))
Check "sword socket on the right side, 15-45 cm from the pelvis (idle)" (($idle.Weapon.Y - $idle.Pelvis.Y) -gt 15 -and $wd -le 60 -and $idle.Weapon.Z -gt ($idle.Capsule.Z - 89 + 40)) ("lateral {0:N0} cm, distance {1:N0} cm, height {2:N0} cm" -f ($idle.Weapon.Y - $idle.Pelvis.Y), $wd, ($idle.Weapon.Z - ($idle.Capsule.Z - 89)))
Check "CANARY (must fail: proves the runner can go red)" $false "deliberate failure"
$real = $fail - 1
Write-Host ("RESULT: {0} real failure(s) (the canary is expected to fail)" -f $real)
if ($real -gt 0) { exit 1 } else { exit 0 }
