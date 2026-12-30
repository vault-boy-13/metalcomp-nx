[CmdletBinding()]
param([switch]$SelfCheck,[ValidateRange(660,3600)][int]$BaseSeconds=3600)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
. (Join-Path $PSScriptRoot 'emulator_proof_progress.ps1')
Set-Location -LiteralPath $root
$old='runs/ryubing/20261230-142439-008-metalcomp'
$pass='runs/ryubing/20261230-143309-963-metalcomp'
$hash='758D4B993B03BEACF28D0F6E4272798C5AD9AB62D227F42E4A1308EBDEE2BA3C'
$nxApp='emu/ryubing-metalcomp/sdcard/switch/metalcomp-nx'
$log="$nxApp/logs/last-boot.log"
$card="$nxApp/saves/slotA/7D-GM5E-EA94C7DA_Profile1.gci"
$oldCard='62A6570C3E55C6135F51E1FBF4E41C468D6D729A95E619318CB740D98F882B99'
$lastLogo='^\[qa-movie\] Explicit donor QA cap: movies/GC_SAS_Logo\.bik after successful original open, frames=300->1$'
$titleEfb='^GX EFB texture #5 BP52=010003 PE=0 \(512,0 128x128\)->128x128 fmt=0 EA=015D2500 pitch=512 span=8192 filter=16/32/16 nonzero=1479 hash=681E681B$'
$progressPattern='^guest progress DVD bytes=(\d+) FIFO bytes=(\d+) VI retraces=(\d+)'
$settledTitleOffset=610

function Get-TitleReady([string[]]$rows) {
    $logo=$rows|Select-String -Pattern $lastLogo|Select -First 1
    if(-not $logo){return}
    $mark=$rows|Select-String -Pattern $titleEfb|Select -First 1
    if(-not $mark -or $mark.LineNumber -le $logo.LineNumber){return}
    $row=$rows|Select-Object -Skip $mark.LineNumber|Select-String -Pattern $progressPattern|Select -First 1
    if($row.Line -notmatch $progressPattern){return}
    return ([int]$Matches[3]+$settledTitleOffset)
}
Add-Type -AssemblyName System.Drawing
function Get-Score([string]$ref,[string]$obs,[int[]]$box) {
    $a=[Drawing.Bitmap]::new((Resolve-Path -LiteralPath $ref).Path)
    $b=$null
    try {
        $b=[Drawing.Bitmap]::new((Resolve-Path -LiteralPath $obs).Path)
        if($a.Width -ne 1280 -or $a.Height -ne 720 -or $b.Width -ne $a.Width -or $b.Height -ne $a.Height){throw 'Capture dimensions are not the calibrated GPU dimensions'}
        $delta=0.0;$base=0.0;$count=0
        for($y=$box[1];$y -lt ($box[1]+$box[3]);$y+=3){
            for($x=$box[0];$x -lt ($box[0]+$box[2]);$x+=3){
                $c=$a.GetPixel($x,$y); $m=[int]$c.R+[int]$c.G+[int]$c.B
                if($m -lt $box[4]){continue}
                $d=$b.GetPixel($x,$y)
                $delta += [Math]::Abs([int]$c.R-[int]$d.R)+[Math]::Abs([int]$c.G-[int]$d.G)+[Math]::Abs([int]$c.B-[int]$d.B)
                $base += $m; ++$count
            }
        }
        if($count -lt 12){throw 'Template mask undersampled'}
        return (1.0-$delta/$base)
    } finally {if($b){$b.Dispose()};$a.Dispose()}
}
$stages=@(
    @{s='settled-title'; f="$old/shot-002-after-title-a.png"; pos="$pass/shot-003-proof-slot-a-2.png"; bad="$pass/shot-001-proof-title-1.png"; box=@(390,49,495,112,185); min=0.84; button='1000'},
    @{s='slot-a'; f="$old/shot-003-after-title-start.png"; pos="$pass/shot-004-settled-slot-a-1.png"; bad="$old/shot-004-after-slot-a.png"; box=@(288,109,610,44,154); min=0.77; button='0100'},
    @{s='picker'; f="$old/shot-004-after-slot-a.png"; pos="$pass/shot-005-settled-picker-1.png"; bad="$old/frame-001.png"; box=@(462,299,355,41,300); min=0.79; button='0004'},
    @{s='existing-profile1'; f="$old/frame-001.png"; pos="$pass/shot-006-settled-existing-profile1-1.png"; bad="$old/shot-004-after-slot-a.png"; box=@(567,347,145,30,300); min=0.80; button='0100'},
    @{s='start-adventure'; f="$pass/shot-007-post-existing-profile1.png"; pos="$pass/shot-007-post-existing-profile1.png"; bad="$pass/shot-006-settled-existing-profile1-1.png"; box=@(450,248,382,40,300); min=0.80; button='0100'},
    @{s='normal-difficulty'; f="$pass/shot-008-after-adventure.png"; pos="$pass/frame-001.png"; bad="$pass/shot-007-post-existing-profile1.png"; box=@(558,335,164,37,300); min=0.80; button='0100'}
)
foreach($s in $stages){
    $v=Get-Score $s.f $s.pos $s.box
    $wrong=Get-Score $s.f $s.bad $s.box
    "Gate $($s.s) actual=$([Math]::Round($v,3)), wrong=$([Math]::Round($wrong,3)), threshold=$($s.min)"
    if($v -lt $s.min -or $wrong -ge $s.min){throw "Calibration refused $($s.s)"}
}
$archives=@(
    @{r='20261230-142439-008-metalcomp'; vi=3901; ok=4642; early=0},
    @{r='20261230-143309-963-metalcomp'; vi=4566; ok=5257; early=4907},
    @{r='20261230-144621-499-metalcomp'; vi=4840; ok=0; early=0}
)
foreach($a in $archives){
    $rows=Get-Content -LiteralPath "runs/ryubing/$($a.r)/guest.log"
    $expected=$a.vi+$settledTitleOffset
    $v=Get-TitleReady $rows
    if($v -ne $expected -or ($a.ok -and $a.ok -le $v) -or ($a.early -and $a.early -ge $v)){throw "Archived title-order/timing refused $($a.r)"}
    $withoutLogo=@($rows|Where-Object {$_ -notmatch $lastLogo})
    if($null -ne (Get-TitleReady $withoutLogo)){throw 'Invalid early title anchor without original logo completion'}
    "Original title gate $($a.r) first title VI=$($a.vi), settled threshold=$v, historical accepted=$($a.ok)"
}
$slow=Get-Content -LiteralPath 'runs/ryubing/20261230-145132-759-metalcomp/guest.log'
$heartbeat=$slow|Select-String '^guest progress DVD bytes=7211936 FIFO bytes=6769635 VI retraces=6812'|Select -First 1
$previous=Get-OriginalCampaignProgress $slow[0..($heartbeat.LineNumber-1)]
$actual=Get-OriginalCampaignProgress $slow
$idle=@($slow[0..($heartbeat.LineNumber-1)])+'guest progress DVD bytes=7211936 FIFO bytes=8000000 VI retraces=7999'
if($previous.Dvd -ne 7211936 -or $actual.Dvd -ne 8360032 -or $actual.Title -or
   -not (Test-OriginalCampaignProgress $previous $actual) -or
   (Test-OriginalCampaignProgress $previous (Get-OriginalCampaignProgress $idle))){
    throw 'Original Loading2 watchdog failed archived real-progress/animation-only controls'
}
$anchored=Get-OriginalCampaignProgress (Get-Content -LiteralPath "$pass/guest.log")
$last=$anchored.Vi+70
$advancedMenu=@(Get-Content -LiteralPath "$pass/guest.log")+"guest progress DVD bytes=$($anchored.Dvd) FIFO bytes=$($anchored.Fifo+125000) VI retraces=$last"
if(-not $anchored.Title -or -not (Test-OriginalCampaignProgress $anchored (Get-OriginalCampaignProgress $advancedMenu))){
    throw 'Actual title watchdog progress fixture failed'
}
"Original progress guard actual late DVD $($previous.Dvd)->$($actual.Dvd) positive; same-DVD animation negative; independently bounded menu render positive"
$delayed=Get-Content -LiteralPath 'runs/ryubing/20261230-145652-599-metalcomp/guest.log'
$d=Get-OriginalQaInput $delayed 1 14300
if($d.Phase -cne 'press-sample' -or $d.Vi -ne 14335 -or $d.Exceeded -or $d.Press -or $d.Release){throw 'Actual 25s cutoff is not represented as a live in-flight command'}
$late=@($delayed)+@(
    'QA PAD seq=1 VI=14388..14406 mask=1000 sticks=0,0;0,0 trigger=0,0 fresh=1 saturated=78',
    '[qa-pad-neutral-written] seq=1 VI=14462 slot=0',
    '[qa-pad-consumed] seq=1 VI=14463 count=12 slot=0 release=0 raw=1000 A=00 Start=3B axisY=00000000',
    'guest progress DVD bytes=13198944 FIFO bytes=22500000 VI retraces=14467',
    '[qa-pad-consumed] seq=1 VI=14538 count=12 slot=0 release=1 raw=0000 A=00 Start=02 axisY=00000000',
    'QA PAD released seq=1 VI=14538'
)
$actualLate=Get-OriginalQaInput $late 1 14300
if($actualLate.Phase -cne 'released' -or -not $actualLate.Press -or $actualLate.Exceeded){throw 'Delayed native press/neutral proof failed'}
$realNested=Get-OriginalQaInput (Get-Content -LiteralPath "$old/guest.log") 1 4158
if($realNested.Phase -cne 'released' -or -not $realNested.Press){throw 'Real nested neutral/press order failed'}
$expired=Get-OriginalQaInput (@($delayed)+'guest progress DVD bytes=13198944 FIFO bytes=22500000 VI retraces=14530') 1 14300
if(-not $expired.Exceeded -or $expired.Phase -cne 'press-sample'){throw 'Missing native proof at real VI deadline was not rejected'}
$wrong=Get-OriginalQaInput $late 10 14300
if($wrong.Queue -or $wrong.Press -or $wrong.Release){throw 'Unrelated controller sequence accepted'}
$wrap=Get-OriginalQaInput @('guest progress DVD bytes=1 FIFO bytes=400 VI retraces=9') 1 4294967280L
if($wrap.Exceeded){throw 'Guest counter wrap mishandled'}
if((Get-OriginalQaCapture 7 6 'captured') -cne 'pending' -or (Get-OriginalQaCapture 7 7 '') -cne 'pending' -or
   (Get-OriginalQaCapture 7 7 'captured') -cne 'captured' -or (Get-OriginalQaCapture 7 7 'invalid-frame') -cne 'unavailable'){
    throw 'GPU capture ordinal/late ack test failed'
}
'Command gates: real old 25s cutoff is pending (+25 VI); delayed/saved nested event order succeeds; expired/wrong sequence fails; wrap and stale/late/unavailable capture ack match'
if($SelfCheck){return}
if((Get-FileHash -LiteralPath 'build/nx/diagnostic/metalcomp-nx.nro').Hash -ine $hash -or
   (Get-FileHash -LiteralPath $card).Hash -ine $oldCard){throw 'Exact isolated artifact/Profile1 drift; no launch'}
$before=[DateTime]::UtcNow
$j=Start-Job -ScriptBlock {
    param($Workspace,[int]$Base)
    Set-Location -LiteralPath $Workspace
    & .\tools\nx\run_emulator.ps1 -GameplayQa -QaPad -MstProfile -Seconds $Base -MaxSeconds $Base -CampaignProgressProof -CampaignNoProgressSeconds 240
} -ArgumentList $root,$BaseSeconds
$l=$null
$r=''
function Check-Proc {
    $p=Get-Process -Id $l.pid -ErrorAction SilentlyContinue
    if(-not $p -or [Math]::Abs(($p.StartTime.ToUniversalTime()-([DateTime]$l.start).ToUniversalTime()).TotalSeconds) -gt 1){throw 'Exact Ryubing run already finished'}
    if((Test-Path -LiteralPath $log) -and (Select-String -Quiet -LiteralPath $log -Pattern '^\[STOP at|^\[guest-exit\]')){throw 'Exact guest reported a stop'}
}
function Wait-Row([string]$pattern,[int]$reportEvery=45){
    $clock=[Diagnostics.Stopwatch]::StartNew()
    $noteAfter=$reportEvery
    while($true){
        Check-Proc
        if(Test-Path -LiteralPath $log){
            $m=Select-String -LiteralPath $log -Pattern $pattern | Select -First 1
            if($m){return $m}
        }
        if($clock.Elapsed.TotalSeconds -ge $noteAfter){
            Write-Host "Awaiting real milestone $pattern; same PID, owner progress guard and deadline active"
            $noteAfter+=$reportEvery
        }
        Start-Sleep -Milliseconds 500
    }
}
function Get-Capture([string]$tag) {
    $json=& .\tools\nx\emulator_action.ps1 -Run $r -Action Capture -Label $tag -QueueOnly
    $req=$json|ConvertFrom-Json
    if($req.pid -ne $l.pid -or $req.label -cne $tag -or $req.id -lt 1 -or $req.id -gt 999){throw 'Invalid capture submission identity'}
    $ack='emu/ryubing-metalcomp/qa-bridge/ack-{0:D3}.txt' -f [int]$req.id
    $clock=[Diagnostics.Stopwatch]::StartNew()
    $noteAfter=40
    while($true){
        Check-Proc
        if(Test-Path -LiteralPath $ack){
            $st=Get-OriginalQaCapture $req.id $req.id (Get-Content -LiteralPath $ack -Raw)
            if($st -ceq 'unavailable'){throw "No actual GPU frame for issued capture $($req.id); no replacement assumed"}
            if($st -ceq 'captured'){
                $json=& .\tools\nx\emulator_action.ps1 -Run $r -Action Capture -Label $tag -CaptureId $req.id
                return ($json|ConvertFrom-Json)
            }
        }
        if($clock.Elapsed.TotalSeconds -ge $noteAfter){
            Write-Host "Capture $($req.id) still pending; not replacing input or closing active PID"
            $noteAfter+=40
        }
        Start-Sleep -Milliseconds 500
    }
}
function Wait-Input($req,[switch]$Release){
    $clock=[Diagnostics.Stopwatch]::StartNew()
    $noteAfter=25
    $suspectOnce=$false
    while($true){
        Check-Proc
        $probe=Get-OriginalQaInput (Get-Content -LiteralPath $log) ([int]$req.seq) ([long]$req.submitted_vi)
        if($probe.Failure){throw "Original QA missed command $($req.seq): $($probe.Failure)"}
        if($Release -and $probe.Release){return $probe.Release}
        if(-not $Release -and $probe.Press){return $probe.Press}
        if($probe.Exceeded){
            if($suspectOnce){throw "Native input witness overdue at real VI=$($probe.Vi) phase=$($probe.Phase), seq=$($req.seq); pause input automation, retain bounded process"}
            $suspectOnce=$true
        }else{$suspectOnce=$false}
        if($clock.Elapsed.TotalSeconds -ge $noteAfter){
            Write-Host "Existing seq=$($req.seq) phase=$($probe.Phase) guestVI=$($probe.Vi) phaseStart=$($probe.BaseVi) FIFO=$($probe.Fifo); reconciling on same PID, no resend"
            $noteAfter+=25
        }
        Start-Sleep -Milliseconds 500
    }
}
try {
    $launchClock=[Diagnostics.Stopwatch]::StartNew()
    $noteAfter=30
    while($true){
        $d=Get-ChildItem -LiteralPath 'runs/ryubing' -Directory|? {$_.CreationTimeUtc -ge $before.AddSeconds(-1) -and $_.Name -match '^\d{8}-\d{6}-\d{3}-metalcomp$'}|Sort Name|Select -First 1
        if($d -and (Test-Path -LiteralPath (Join-Path $d.FullName 'launch.json'))){
            $l=Get-Content -LiteralPath (Join-Path $d.FullName 'launch.json') -Raw | ConvertFrom-Json
            $r=$d.Name
            break
        }
        if($j.State -in @('Completed','Failed','Stopped')){Receive-Job $j;throw 'Launcher ended before exact process identity'}
        if($launchClock.Elapsed.TotalSeconds -ge $noteAfter){
            Write-Host 'Waiting for exact owner launch identity; no second process requested'
            $noteAfter+=30
        }
        Start-Sleep -Milliseconds 500
    }
    if(-not $l -or $l.nro_sha -ine $hash -or -not $l.gameplay_qa -or $l.level_override -ne -1 -or -not $l.campaign_progress_proof -or $l.campaign_no_progress_seconds -ne 240 -or $l.max_seconds -ne $BaseSeconds){throw 'Wrong live campaign proof identity'}
    "PROOF RUN $r PID=$($l.pid) sha=$hash no level redirect"
    (Wait-Row $lastLogo).Line # owner alone bounds original boot using its real progress watchdog
    (Wait-Row $titleEfb).Line
    do{
        Check-Proc
        $ready=Get-TitleReady (Get-Content -LiteralPath $log)
        if($ready){break}
        Start-Sleep -Seconds 1
    }while($true)
    $clock=[Diagnostics.Stopwatch]::StartNew()
    $nextWorkProbe=35
    do {
        Check-Proc
        $progress=Select-String -LiteralPath $log -Pattern $progressPattern|Select -Last 1
        if($progress.Line -match $progressPattern){
            $fifo=[long]$Matches[2]; $vi=[int]$Matches[3]
            if($vi -ge $ready){break}
            if($clock.Elapsed.TotalSeconds -ge $nextWorkProbe){
                "Settling title with actual FIFO=$fifo currentVI=$vi neededVI=$ready"
                $nextWorkProbe+=35
            }
        }
        Start-Sleep -Seconds 1
    } while($true)
    "Original title timing and visible proof required: VI >=$ready (earlier actual Start before fade did not open menu)"
    $seq=0
    $req=$null
    foreach($s in $stages){
        $ok=$false
        for($f=1;$f -le 2;$f++){
            $frame=Get-Capture ("hero-"+$s.s+"-"+$f)
            $v=Get-Score $s.f $frame.png $s.box
            "Actuated state $($s.s) similarity=$([Math]::Round($v,3)) png_sha=$($frame.png_sha) path=$($frame.png)"
            if($v -ge $s.min){$ok=$true;break}
        }
        if(-not $ok){throw "Unexpected real frame before $($s.s); no blind input"}
        if($req){Wait-Input $req -Release}
        ++$seq
        $json=& .\tools\nx\emulator_action.ps1 -Run $r -Action Pad -Buttons $s.button -DurationVI 18 -Label ("hero-"+$s.s) -QueueOnly
        $req=$json|ConvertFrom-Json
        if($req.pid -ne $l.pid -or $req.seq -ne $seq -or $req.requested -notmatch "^$seq 18 $($s.button) "){throw 'Invalid input submission identity; no blind replay'}
        Wait-Input $req
    }
    (Wait-Row '^\[bink-open\] Original BinkOpen path=movies/gc_intro\$\.bik$').Line
    (Wait-Row '^\[qa-movie\] Explicit donor QA cap: movies/gc_intro\$\.bik after successful original open, frames=[1-9]\d+->1$').Line
    (Wait-Row '^\[level\] Original level request: 1 Seal the Mines entry=1$').Line
    $frame=Get-Capture 'post-qa-intro-actual'
    "EXAMINE NEW GPU STATE sha=$($frame.png_sha) path=$($frame.png)"
    # The next controls belong to the operator after seeing real gameplay, never a blind script.
    Receive-Job $j -Wait
} catch {
    Write-Output "AUTOMATION PAUSED: $($_.Exception.Message)"
    if($l -and $j.State -eq 'Running'){
        Write-Output "Run $r exact PID $($l.pid) remains under its original owner progress watchdog/overall deadline; no inputs are retried or process killed by a tool proof failure"
    }
    Receive-Job $j -Wait
    throw
} finally {
    if($j.State -in @('Completed','Failed','Stopped')){Remove-Job $j}
}
