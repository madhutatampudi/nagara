# NAGARA - record a scripted clip as an MP4 (2026-11-30; the free stand-in for the OBS recording in the owner's reference
# video). The game saves its own rendered frames (never the desktop), at a fixed 1/30 s step, and ffmpeg encodes them.
#   powershell -ExecutionPolicy Bypass -File record_clip.ps1 -Name gait_after -Flag NagaraGaitClip -Extra "-NagaraCam=side -NagaraSeed=1234" -From 2 -To 15
# Output: Nagara/Saved/Review/video/<Name>.mp4 (the frames are deleted afterwards).
# 2026-11-30: -benchmark crashed the GPU on the second frame (page fault, video memory near full) twice; -UseFixedTimeStep
# gives the same fixed 1/30 s step without benchmark mode.
param([Parameter(Mandatory=$true)][string]$Name, [string]$Map = "/Game/Maps/Lvl_ForestWorldV2", [string]$Flag = "NagaraGaitClip",
      [string]$Extra = "", [double]$From = 0, [double]$To = 30, [int]$ResX = 1280, [int]$ResY = 720, [int]$TimeoutSec = 400)

$root = "D:\AI\Game\Nagara"
$frames = "$root\Saved\Recordings\$Name"
$outDir = "$root\Saved\Review\video"
if (Test-Path $frames) { Remove-Item -Recurse -Force $frames }
New-Item -ItemType Directory -Force $outDir | Out-Null

$ff = Get-ChildItem "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\Gyan.FFmpeg_*\ffmpeg-*\bin\ffmpeg.exe" -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $ff) { Write-Output "ffmpeg not found (winget package Gyan.FFmpeg)"; exit 2 }

$rec = "-UseFixedTimeStep -FPS=30 -NagaraRecord=$Name -NagaraRecordFrom=$From -NagaraRecordTo=$To $Extra".Trim()
& powershell -ExecutionPolicy Bypass -File "$root\Tools\run_game.ps1" -Check $Map -Flag $Flag -Extra $rec -ResX $ResX -ResY $ResY -TimeoutSec $TimeoutSec -Show "NAGARA_NONE" | Out-Null

$all = Get-ChildItem "$frames\f_*.png" -ErrorAction SilentlyContinue | Sort-Object Name
$n = $all.Count
if ($n -lt 2) { Write-Output "no frames recorded in $frames"; exit 1 }
# a clip that takes its own stills loses that frame (one screenshot per frame), and ffmpeg stops at the first gap:
# renumber the frames that exist so the sequence is contiguous (each lost frame is a 1/30 s jump)
$i = 0
foreach ($f in $all) { Rename-Item $f.FullName ("s_{0:D5}.png" -f $i); $i++ }
$lost = 0
if ($all.Count -gt 0) { $lost = [int]($all[-1].BaseName.Substring(2)) + 1 - $n }
$mp4 = "$outDir\$Name.mp4"
& $ff.FullName -y -loglevel error -framerate 30 -i "$frames\s_%05d.png" -c:v libx264 -crf 22 -pix_fmt yuv420p -movflags +faststart $mp4
if (-not (Test-Path $mp4)) { Write-Output "ffmpeg failed"; exit 1 }
Remove-Item -Recurse -Force $frames
Write-Output ("recorded {0} frames ({1:N1} s, {2} lost to the clip's own stills) -> {3}" -f $n, ($n / 30.0), $lost, $mp4)
