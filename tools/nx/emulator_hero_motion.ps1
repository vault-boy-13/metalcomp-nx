[CmdletBinding()]
param(
    [ValidatePattern('^\d{8}-\d{6}-\d{3}-metalcomp$')][string]$Run,
    [switch]$SelfCheck
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
Set-Location -LiteralPath $root
. (Join-Path $PSScriptRoot 'emulator_proof_progress.ps1')
Add-Type -AssemblyName System.Drawing
$back='runs/ryubing/20261230-151841-890-metalcomp'
$expected='758D4B993B03BEACF28D0F6E4272798C5AD9AB62D227F42E4A1308EBDEE2BA3C'
$log='emu/ryubing-metalcomp/sdcard/switch/metalcomp-nx/logs/last-boot.log'
$bridge='emu/ryubing-metalcomp/qa-bridge'
$reference=(Resolve-Path -LiteralPath "$back/frame-001.png").Path
$regions=@(@('health',235,54,75,46),@('radar',892,55,164,166),@('inventory',810,577,239,113),@('canyon',365,28,530,283),@('avatar',398,337,320,380))

function Measure-HeroFrame([string]$Path) {
    $out=[ordered]@{}
    $a=[Drawing.Bitmap]::new($reference)
    $b=$null
    try {
        $b=[Drawing.Bitmap]::new((Resolve-Path -LiteralPath $Path).Path)
        if($b.Width -ne $a.Width -or $b.Height -ne $a.Height){throw 'Wrong actual Hero GPU output dimensions'}
        foreach($box in $regions){
            $aSum=0.0;$bSum=0.0;$aa=0.0;$bb=0.0;$ab=0.0;$n=0
            for($y=$box[2];$y -lt ($box[2]+$box[4]);$y+=3){
                for($x=$box[1];$x -lt ($box[1]+$box[3]);$x+=3){
                    $q=$a.GetPixel($x,$y);$v=$b.GetPixel($x,$y)
                    $p1=0.2126*$q.R+0.7152*$q.G+0.0722*$q.B;$p2=0.2126*$v.R+0.7152*$v.G+0.0722*$v.B
                    $aSum+=$p1;$bSum+=$p2;$aa+=$p1*$p1;$bb+=$p2*$p2;$ab+=$p1*$p2;++$n
                }
            }
            $d=[Math]::Sqrt([Math]::Max(0.0,($aa-$aSum*$aSum/$n)*($bb-$bSum*$bSum/$n)))
            $corr=if($d -gt 1.0){($ab-$aSum*$bSum/$n)/$d}else{0.0}
            $out[$box[0]]=[PSCustomObject]@{Corr=$corr;Light=$bSum/[Math]::Max(1.0,$aSum)}
        }
        $hud=$out.health.Corr -gt .85 -and $out.inventory.Corr -gt .83 -and $out.radar.Corr -gt .64 -and $out.health.Light -gt .20
        return [PSCustomObject]@{Hud=$hud;Spawn=($hud -and $out.canyon.Corr -gt .66 -and $out.avatar.Corr -gt .66);
            Light=[Math]::Round(($out.canyon.Light+$out.avatar.Light+$out.inventory.Light)/3,3);
            HudMin=[Math]::Round([Math]::Min([Math]::Min($out.health.Corr,$out.inventory.Corr),$out.radar.Corr),3);
            Canyon=[Math]::Round($out.canyon.Corr,3)}
    } finally {if($b){$b.Dispose()};$a.Dispose()}
}
foreach($test in @(@('shot-011-hero-live-after-intro.png',$true),@('frame-001.png',$true),@('shot-009-original-post-normal-fade-end.png',$false),
                      @('shot-001-hero-settled-title-1.png',$false),@('shot-006-hero-normal-difficulty-1.png',$false))){
    $p=Measure-HeroFrame "$back/$($test[0])"
    if($p.Spawn -ne $test[1]){throw "Hero world/HUD calibration refused $($test[0])"}
    "Hero sample $($test[0]) spawn=$($p.Spawn) HUD=$($p.HudMin) canyon=$($p.Canyon) light=$($p.Light)"
}
if($SelfCheck){return}
if(-not $Run){throw 'Pass one currently owned campaign proof run'}
$dir=Join-Path $root "runs/ryubing/$Run"
$l=Get-Content -Raw -LiteralPath (Join-Path $dir 'launch.json')|ConvertFrom-Json
if($l.nro_sha -ine $expected -or -not $l.gameplay_qa -or $l.level_override -ne -1 -or
   $l.max_seconds -ne 3600 -or -not $l.campaign_progress_proof -or $l.campaign_no_progress_seconds -ne 240){throw 'Wrong current game proof identity'}
function Check-Run {
    $p=Get-Process -Id $l.pid -ErrorAction SilentlyContinue
    if(-not $p -or [Math]::Abs(($p.StartTime.ToUniversalTime()-([DateTime]$l.start).ToUniversalTime()).TotalSeconds) -gt 1){throw 'Exact run ended, no replay'}
    if((Test-Path -LiteralPath $log) -and (Select-String -Quiet -LiteralPath $log -Pattern '^\[STOP at|^\[guest-exit\]')){throw 'Observed real guest stop'}
}
function Get-Vi {
    $m=Select-String -LiteralPath $log -Pattern '^guest progress .*VI retraces=(\d+)' | Select -Last 1
    if(-not $m){return 0}
    return [int]$m.Matches[0].Groups[1].Value
}
function Wait-Vi([int]$base,[int]$delta) {
    do {Check-Run;if((Get-Vi)-$base -ge $delta){return}; Start-Sleep -Seconds 1}while($true)
}
function Capture-Game([string]$tag) {
    Check-Run
    $req=(& .\tools\nx\emulator_action.ps1 -Run $Run -Action Capture -Label $tag -QueueOnly)|ConvertFrom-Json
    if($req.pid -ne $l.pid -or $req.label -cne $tag -or $req.id -lt 1 -or $req.id -gt 999){throw 'Unexpected GPU capture receipt'}
    $ack=Join-Path $bridge ('ack-{0:D3}.txt' -f [int]$req.id)
    do {
        Check-Run
        if(Test-Path -LiteralPath $ack){
            $st=Get-OriginalQaCapture $req.id $req.id (Get-Content -Raw -LiteralPath $ack)
            if($st -ceq 'captured'){return ((& .\tools\nx\emulator_action.ps1 -Run $Run -Action Capture -Label $tag -CaptureId $req.id)|ConvertFrom-Json)}
            if($st -ceq 'unavailable'){throw 'GPU returned no actual frame; no control sent based on it'}
        }
        Start-Sleep -Milliseconds 500
    }while($true)
}
function Observe-Pad($req,[switch]$Release) {
    $clock=[Diagnostics.Stopwatch]::StartNew()
    $noteAfter=40
    $overdue=$false
    do{
        Check-Run
        $c=Get-OriginalQaInput (Get-Content -LiteralPath $log) ([int]$req.seq) ([long]$req.submitted_vi)
        if($c.Failure){throw $c.Failure}
        if($Release -and $c.Release){return $c.Release}
        if(-not $Release -and $c.Press){return $c.Press}
        if($c.Exceeded){
            if($overdue){throw "Original gameplay controller witness overdue phase=$($c.Phase) seq=$($req.seq); pause input, no restart"}
            $overdue=$true
        }else{$overdue=$false}
        if($clock.Elapsed.TotalSeconds -ge $noteAfter){
            Write-Host "Same original proposal seq=$($req.seq), phase=$($c.Phase), VI=$($c.Vi); no resend"
            $noteAfter+=40
        }
        Start-Sleep -Milliseconds 500
    }while($true)
}
function Play-Analog([int]$Sy,[int]$Cx,[int]$Duration,[string]$tag) {
    Check-Run
    $req=(& .\tools\nx\emulator_action.ps1 -Run $Run -Action Pad -Buttons 0000 -DurationVI $Duration -Label $tag -SY $Sy -CX $Cx -QueueOnly)|ConvertFrom-Json
    if($req.pid -ne $l.pid -or $req.requested -notmatch "^$($req.seq) $Duration 0000 0 $Sy $Cx 0 0 0$"){throw 'Unexpected actual analog input receipt'}
    (Observe-Pad $req)
    (Observe-Pad $req -Release)
}
# Wait until the campaign owner has finished its one intro-proof capture.
# This also avoids a concurrent GPU bridge request while it uses the bridge.
do {
    Check-Run
    $proof=Get-ChildItem -LiteralPath $dir -Filter 'shot-*-post-qa-intro-actual.json' -File | Select -First 1
    if($proof){break}
    Start-Sleep -Seconds 2
}while($true)
if(-not (Select-String -Quiet -LiteralPath $log -Pattern '^\[level\] Original level request: 1 Seal the Mines entry=1$') -or
   -not (Select-String -Quiet -LiteralPath $log -Pattern '^\[qa-movie\] Explicit donor QA cap: movies/gc_intro\$\.bik after successful original open, frames=8825->1$')){
    throw 'Missing real Hero/capped-intro precondition'
}
$base=Get-Vi
$n=0
$noticed=$false
do {
    Wait-Vi $base 72
    ++$n
    $frame=Capture-Game ("hero-world-probe-"+$n)
    $p=Measure-HeroFrame $frame.png
    "Actual frame $($frame.png_sha) spawn=$($p.Spawn) HUD=$($p.HudMin) light=$($p.Light) $($frame.png)"
    if($p.Spawn -and -not $noticed){
        "ACTUAL HERO HUD: $($frame.png)"
        $noticed=$true
    }
    if($p.Spawn -and $p.Light -ge 1.40){break}
    $base=Get-Vi
}while($true)
"BASELINE HERO: $($frame.png_sha) $($frame.png)"
Play-Analog 70 0 96 'hero-forward-only'
$afterMove=Capture-Game 'hero-after-forward'
$h=Measure-HeroFrame $afterMove.png
"AFTER MAIN STICK: $($afterMove.png_sha) actual HUD=$($h.Hud) $($afterMove.png)"
if(-not $h.Hud){throw 'Unexpected HUD after forward input; no automatic camera input'}
Play-Analog 0 54 72 'hero-camera-right-only'
$afterCam=Capture-Game 'hero-after-camera'
"AFTER CAMERA: $($afterCam.png_sha) $($afterCam.png)"
# No automatic quit, level overrides, or asserted movement from the raw pad.
# Compare the actual frames; the owned game stays available for checkpoint QA.
