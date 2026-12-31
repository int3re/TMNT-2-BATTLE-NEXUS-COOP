# Windows / PowerShell. Requires a built Release and the supported game on the same volume.
# Reuses the game's read-only archives through hard links. Saves, INIs and logs are private.
param(
    [Parameter(Mandatory)][string]$GameDir,
    [string]$Dist = (Join-Path $PSScriptRoot '..\build\dist\Release'),
    [ValidateSet('1-3','3-2','3-3')][string]$Stage = '3-2'
)
$ErrorActionPreference = 'Stop'
$area = @{ '1-3' = 6; '3-2' = 11; '3-3' = 12 }[$Stage]
$source = (Resolve-Path -LiteralPath $GameDir).Path
$hash = (Get-FileHash -LiteralPath "$source\TMNT2.exe" -Algorithm SHA256).Hash
if ($hash -ne '22f49908bcd3b84278bea888b7285e1e0ba73a72a89764f495aceb76a42d8b6a') {
    throw 'Unsupported TMNT2.exe'
}
$root = Join-Path (Resolve-Path -LiteralPath "$PSScriptRoot\..\build").Path ("ride-" + [guid]::NewGuid().ToString('N'))
$archives = Get-ChildItem -LiteralPath $source -File | Where-Object {
    $_.Name -match '^(TMNT(E|2V\d+)?\.DAT|VOICE\d+\.BIN|WaveData.bin|TrSeData.bin|strbgm.vas|SeData.bin)$'
}
if (!($archives.Name -contains 'TMNT.DAT')) { throw 'TMNT.DAT missing' }
# A client from a previous test can outlive its host while finishing a replay.
# The mock uses 47900 + slot. Keep both peers clear of other local sessions.
$busy = (Get-NetUDPEndpoint -LocalPort (47901..47908) -ErrorAction SilentlyContinue).LocalPort
$slots = @(1..8 | Where-Object { (47900 + $_) -notin $busy })
if ($slots.Count -lt 2) { throw 'Need two free local Steam mock slots' }
Write-Output "Stage $Stage logs in $root"

foreach ($i in 0..1) {
    $dir = New-Item -ItemType Directory -Path "$root\p$i" -Force
    foreach ($asset in $archives) {
        New-Item -ItemType HardLink -Path "$dir\$($asset.Name)" -Target $asset.FullName | Out-Null
    }
    Copy-Item -LiteralPath "$source\TMNT2.exe","$Dist\winmm.dll","$Dist\tmnt2net.asi" -Destination $dir
    $mode = @('host', 'join')[$i]
    $keys = @('120:RETURN:3, 340:RETURN:3', '120:RETURN:3, 300:RETURN:3, 500:RIGHT:3')[$i]
    # The first client drifts on purpose. The restarted client loses packets while replaying.
    $fault = if ($i) { "rng_mutant_frame = 2260`r`nnet_outage = 39,2.4" } else { '' }
    $ini = @"
[audio]
music = 0
effects = 0
voices = 0
[video]
mode = windowed
window_size = 640x$(360 + 120*$i)
aspect = auto
camera_zoom = $(@('1.0','2.50')[$i])
fov = $(@('1.0','1.2')[$i])
background = run
intro = skip
vsync = 0
antialiasing = 0
sharpen = 0
colors = 0
fps_limit = 60
[log]
level = debug
exceptions = 1
[mod]
settings = 3
language = $(@('ru','en')[$i])
[debug]
no_activate = 1
offscreen = 1
autoquit = $(80 - 12*$i)
multi_instance = 1
area_test = $area
frame_script = $keys, 700:RETURN:3, 760:RETURN:3, 820:RETURN:3, 940:RETURN:3, 1150:RETURN:3, 1250:RETURN:3, 1800:RETURN:3, 2100:RIGHT:25, 2170:LEFT:30
virtual_pads = 1
script = 40:PAD1.A:0.25
$fault
[net]
steam_invites = 1
transport = mock
name = test$i
mock_slot = $($slots[$i])
mock_latency_ms = 25
mock_send_rate = 245760
mock_dir = ..\network
mode = $mode
port = 26989
auto_start = 2
join = steam
player_id = $(10+$i)
"@
    Set-Content -LiteralPath "$dir\tmnt2net.ini" -Value $ini -Encoding Unicode
}
$server = Start-Process -FilePath "$root\p0\TMNT2.exe" -WorkingDirectory "$root\p0" -WindowStyle Hidden -PassThru
Start-Sleep -Milliseconds 500
Start-Process -FilePath "$root\p1\TMNT2.exe" -WorkingDirectory "$root\p1" -WindowStyle Hidden
if (!$server.WaitForExit(110000)) { throw 'Host did not finish in time' }
if ($server.ExitCode -ne 0) { throw "Host exit code: $($server.ExitCode)" }
# The restart creates a new PID. Wait for the second autoquit, too.
$deadline = (Get-Date).AddSeconds(85)
while (Get-Process -Name TMNT2 -ErrorAction SilentlyContinue | Where-Object Path -eq "$root\p1\TMNT2.exe") {
    if ((Get-Date) -gt $deadline) { throw 'Client did not finish in time' }
    Start-Sleep -Milliseconds 500
}
$log = Get-Content -LiteralPath "$root\p0\tmnt2net.log" -Raw
# The fallback for a crash during shutdown can still return exit code zero.
$failure = 'ERROR (exception|game ASSERT|the game shows)|failed while quitting|did not finish quitting|did not quit within'
foreach ($i in 0..1) {
    $events = Get-Content -LiteralPath "$root\p$i\tmnt2net.log" -Raw
    if (!$events.Contains('debug: autoquit')) { throw "Player $i exited before the scheduled quit" }
    if ($events -match $failure) { throw "Engine error or forced exit on player $i" }
    if ($i -eq 1 -and $events -notmatch '(?s)net: replay 9\d%.*net: caught up at frame') {
        throw 'Client did not complete the final part of the replay'
    }
    $shutdown = ($events -split 'debug: autoquit', 2)[1]
    if ($shutdown -notmatch '(?s)quit requested \(window closed\).*shutdown: stage and root sequence released') {
        throw "Stage shutdown did not complete on player $i"
    }
    $settings = "$root\p$i\TMNT2.ini"
    if (!(Test-Path -LiteralPath $settings) -or !(Select-String -LiteralPath $settings -Pattern '^WIDTH=' -Quiet)) {
        throw "Game settings were not saved on player $i"
    }
}
$stageMarker = if ($Stage -eq '3-3') { 'stage: players set up' } else { 'network ride uses the shared stage view' }
foreach ($marker in 'controller connected, deferring Steam',"area test: area 1 -> $area",$stageMarker,
                    'DESYNC at frame 2280:', 'P2 needs missing frames', "P2 'test1' caught up: in from frame") {
    if (!$log.Contains($marker)) { throw "Missing in host log: $marker" }
}
if ([regex]::Matches($log, 'net: DESYNC at frame').Count -ne 1) { throw 'Unexpected additional desync' }
$previous = Get-Content -LiteralPath "$root\p1\tmnt2net-previous.log" -Raw
if (!$previous.Contains('DESYNC reported by the host at frame 2280')) { throw 'Missing original client diagnostics' }
if ($previous -match $failure -or !$previous.Contains('shutdown: stage and root sequence released')) {
    throw 'Original client failed during restart'
}
$a = Get-Content -LiteralPath "$root\p0\tmnt2net-sim.log" | Where-Object { $_ -match '^\d' }
$b = Get-Content -LiteralPath "$root\p1\tmnt2net-sim.log" | Where-Object { $_ -match '^\d' }
$original = Get-Content -LiteralPath "$root\p1\tmnt2net-previous-sim.log" | Where-Object { $_ -match '^\d' }
if ($original.Count -lt 2260) { throw 'Original client did not reach the injected fault' }
# Frame 2260 is logged just before the extra test RNG call.
for ($i = 0; $i -lt 2260; $i++) {
    if ($a[$i] -cne $original[$i]) { throw "Mismatch before restart: $($a[$i]) vs $($original[$i])" }
}
$count = [Math]::Min($a.Count, $b.Count)
if ($count -lt 3400) { throw "Only $count frames reached" }
for ($i = 0; $i -lt $count; $i++) {
    if ($a[$i] -cne $b[$i]) { throw "Mismatch: $($a[$i]) vs $($b[$i])" }
}
Write-Output "PASS: $count equal frames including $Stage, a restart, missing history recovery and clean shutdown."
