# Records a Shelf Life demo run. The GAME captures its own rendered frames (Saved\Demo\frames) at a fixed 30 fps
# game time - nothing from the desktop or other windows can end up in the video. The voice-over is then laid onto
# the video at the frame each line started (logged by the game).
# Output: ShelfLife\Saved\Demo\ShelfLife_Demo.mp4

param(
    [string]$Engine = "C:\Program Files\Epic Games\UE_5.8\Engine",
    [string]$FFmpeg = "ffmpeg"   # on PATH (e.g. winget install Gyan.FFmpeg), or a full path
)

$ErrorActionPreference = "Stop"
$repo = Resolve-Path (Join-Path $PSScriptRoot "..\..")
$ffmpeg = $FFmpeg
$editor = Join-Path $Engine "Binaries\Win64\UnrealEditor.exe"
$project = Join-Path $repo "ShelfLife\ShelfLife.uproject"
$log = Join-Path $repo "ShelfLife\Saved\Logs\ShelfLife.log"
$vo = Join-Path $repo "ShelfLifeArt\Audio\VO"
$out = Join-Path $repo "ShelfLife\Saved\Demo"
$frames = Join-Path $out "frames"
Remove-Item -Recurse -Force $frames -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $frames | Out-Null

# -benchmark -fps=30: fixed 1/30 s per frame, so the saved frames play back at true speed.
$game = Start-Process -FilePath $editor -ArgumentList "`"$project`" /Game/Maps/L_ClockGallery -game -windowed -ResX=1600 -ResY=900 -ShelfLifeDemo -benchmark -fps=30 -unattended -nosound" -PassThru
$game.WaitForExit()

$inputs = @(); $filters = @(); $n = 0
foreach ($m in Select-String -Path $log -Pattern "\[DemoVO\] (\S+) (\d+)") {
    $name = $m.Matches[0].Groups[1].Value
    $ms = [int]([int]$m.Matches[0].Groups[2].Value * 1000 / 30)
    $wav = Join-Path $vo "$name.wav"
    if (-not (Test-Path $wav)) { continue }
    $n++
    $inputs += "-i"; $inputs += $wav
    $filters += "[$($n):a]adelay=$ms|$ms[a$n]"
}
$final = Join-Path $out "ShelfLife_Demo.mp4"
$video = @("-framerate", "30", "-i", (Join-Path $frames "f_%05d.png"))
if ($n -gt 0) {
    $mix = ($filters -join ";") + ";" + ((1..$n | ForEach-Object { "[a$_]" }) -join "") + "amix=inputs=$($n):normalize=0[aout]"
    & $ffmpeg -hide_banner -loglevel error -y @video @inputs -filter_complex $mix -map 0:v -map "[aout]" -c:v libx264 -preset medium -crf 20 -pix_fmt yuv420p -c:a aac -b:a 160k $final
} else {
    & $ffmpeg -hide_banner -loglevel error -y @video -c:v libx264 -crf 20 -pix_fmt yuv420p $final
}
$count = (Get-ChildItem $frames -Filter *.png).Count
Write-Output "recorded: $final  ($count frames, $n voice lines)"
