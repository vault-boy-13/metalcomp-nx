# Local Ryubing only: screenshot the actual swapchain or send one bounded QA
# controller command to an exact process launched by run_emulator.ps1.
param(
    [Parameter(Mandatory)][ValidatePattern('^\d{8}-\d{6}-\d{3}-metalcomp$')][string]$Run,
    [Parameter(Mandatory)][ValidateSet('Capture','Pad')][string]$Action,
    [ValidatePattern('^[a-z0-9][a-z0-9-]{0,35}$')][string]$Label='observe',
    [ValidatePattern('^[0-9a-fA-F]{1,4}$')][string]$Buttons='0',
    [ValidateRange(1,900)][int]$DurationVI=40,
    [ValidateRange(-100,100)][int]$SX=0,
    [ValidateRange(-100,100)][int]$SY=0,
    [ValidateRange(-100,100)][int]$CX=0,
    [ValidateRange(-100,100)][int]$CY=0,
    [ValidateRange(0,255)][int]$TL=0,
    [ValidateRange(0,255)][int]$TR=0,
    [switch]$QueueOnly,
    [ValidateRange(0,999)][int]$CaptureId=0
)
$ErrorActionPreference='Stop'
if($CaptureId -and ($QueueOnly -or $Action -ne 'Capture')){throw 'Capture finalization requires one already queued ID'}
[Console]::OutputEncoding=[Text.Encoding]::UTF8
$root=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$dir=Join-Path $root "runs/ryubing/$Run"
$profile=Join-Path $root 'emu/ryubing-metalcomp'
$app=Join-Path $profile 'sdcard/switch/metalcomp-nx'
$bridge=Join-Path $profile 'qa-bridge'
$guest=Join-Path $app 'logs/last-boot.log'
$l=Get-Content -LiteralPath (Join-Path $dir 'launch.json') -Raw | ConvertFrom-Json
$nroName=if($l.nro_name){$l.nro_name}else{'metalcomp-nx.nro'}
if($nroName -cnotin @('metalcomp-nx.nro','metalcomp-nx.previous.nro')){throw 'Unexpected NRO slot'}
$nro=Join-Path $root ('build/nx/diagnostic/'+$nroName)
$actualHash=(Get-FileHash -LiteralPath $nro -Algorithm SHA256).Hash
if($l.log -ne $dir -or $l.profile -ne $profile -or $l.nro_sha -ine $actualHash){throw 'Launch identity mismatch'}
$proc=Get-CimInstance Win32_Process -Filter ('ProcessId = {0}' -f [int]$l.pid)
if(-not $proc -or $proc.Name -ine 'Ryujinx.exe' -or
   $proc.ExecutablePath -ne $l.emulator -or
   -not $proc.CommandLine.Contains($profile) -or -not $proc.CommandLine.Contains($nro) -or
   [Math]::Abs(($proc.CreationDate.ToUniversalTime()-([DateTime]$l.start).ToUniversalTime()).TotalSeconds) -gt 1){
    throw 'Exact isolated Ryubing PID is not live'
}
function Write-AtomicAscii([string]$target,[string]$value){
    $temp="$target.$PID.tmp"
    [IO.File]::WriteAllText($temp,$value+"`n",[Text.Encoding]::ASCII)
    [IO.File]::Move($temp,$target,$true)
}
if($Action -eq 'Pad'){
    $marker=Join-Path $app 'qa-pad.enabled'
    if(-not $l.qa_pad -or (Get-Content -LiteralPath $marker -Raw).Trim() -ne 'Metalcomp-NX QA v1'){throw 'Controller fixture is not enabled for this run'}
    if([Convert]::ToUInt32($Buttons,16) -band 0xE080){throw 'Invalid GameCube controller mask'}
    $file=Join-Path $app 'qa-pad.txt'
    $old=(Get-Content -LiteralPath $file -Raw)
    $seq=1
    if($old -match '^\s*(\d+)\s'){$seq=[int]$Matches[1]+1}
    $pre=Get-Content -LiteralPath $guest -Tail 16
    if($seq -gt 1 -and -not (Select-String -Quiet -LiteralPath $guest -Pattern "QA PAD released seq=$($seq-1) VI=")){throw 'Previous pad command has not completed; no overwrite'}
    $line="$seq $DurationVI $Buttons $SX $SY $CX $CY $TL $TR"
    if($QueueOnly){
        $pr=Select-String -LiteralPath $guest -Pattern '^guest progress .*VI retraces=([0-9]+)' | Select -Last 1
        if(-not $pr){throw 'Missing original controller submission VI'}
        $rec=[ordered]@{pid=$l.pid;sha256=$actualHash;seq=$seq;requested=$line;accepted=$null;submitted_vi=[int]$pr.Matches[0].Groups[1].Value;pre=$pre;utc=[DateTime]::UtcNow.ToString('o')}
        $rec | ConvertTo-Json -Depth 3 | Set-Content -Encoding utf8 -LiteralPath (Join-Path $dir ('input-{0:D3}-{1}.json' -f $seq,$Label))
        Write-AtomicAscii $file $line
        [pscustomobject]$rec | Select-Object pid,seq,submitted_vi,requested,utc | ConvertTo-Json
        return
    }
    Write-AtomicAscii $file $line
    for($i=0;$i -lt 100;$i++){
        Start-Sleep -Milliseconds 250
        $ack=Select-String -LiteralPath $guest -Pattern "^QA PAD seq=$seq VI=" | Select-Object -Last 1
        if($ack){break}
        if(Select-String -Quiet -LiteralPath $guest -Pattern '^\[STOP at|^\[guest-exit\]|^\[qa-pad-failed\]'){break}
    }
    $rec=[ordered]@{pid=$l.pid;sha256=$actualHash;requested=$line;accepted=if($ack){$ack.Line}else{$null};pre=$pre;utc=[DateTime]::UtcNow.ToString('o')}
    $rec | ConvertTo-Json -Depth 3 | Set-Content -Encoding utf8 -LiteralPath (Join-Path $dir ('input-{0:D3}-{1}.json' -f $seq,$Label))
    if(-not $ack){throw 'No controller acceptance witness; not replaying'}
    $ack.Line
    return
}
if((Get-Content -LiteralPath (Join-Path $bridge 'enabled') -Raw).Trim() -ne '1'){throw 'Headless capture bridge is not enabled'}
$command=Join-Path $bridge 'command.txt'
if($CaptureId){
    $id=$CaptureId
    $pending=Get-Content -LiteralPath (Join-Path $dir ('capture-request-{0:D3}.json' -f $id)) -Raw | ConvertFrom-Json
    if($pending.pid -ne $l.pid -or $pending.sha256 -ine $actualHash -or $pending.id -ne $id -or $pending.label -cne $Label){
        throw 'GPU capture request identity mismatch'
    }
    $pre=$pending.pre
}else{
    $old=0
    Get-ChildItem -LiteralPath $bridge -File | ForEach-Object {if($_.Name -match '^ack-(\d{3})\.txt$'){$old=[Math]::Max($old,[int]$Matches[1])}}
    if(Test-Path -LiteralPath $command){
        if((Get-Content -LiteralPath $command -Raw) -match '^(\d+)\s'){$old=[Math]::Max($old,[int]$Matches[1])}
    }
    $id=$old+1
    if($id -gt 999){throw 'Capture sequence exhausted'}
    $pre=Get-Content -LiteralPath $guest -Tail 16
    if($QueueOnly){
        $req=[ordered]@{pid=$l.pid;sha256=$actualHash;id=$id;label=$Label;pre=$pre;utc=[DateTime]::UtcNow.ToString('o')}
        $req | ConvertTo-Json -Depth 3 | Set-Content -Encoding utf8 -LiteralPath (Join-Path $dir ('capture-request-{0:D3}.json' -f $id))
        Write-AtomicAscii $command "$id capture"
        [pscustomobject]$req | Select-Object pid,id,label,utc | ConvertTo-Json
        return
    }
    Write-AtomicAscii $command "$id capture"
}
$ackPath=Join-Path $bridge ('ack-{0:D3}.txt' -f $id)
$status=$null
if($CaptureId){
    if(Test-Path -LiteralPath $ackPath){$status=(Get-Content -LiteralPath $ackPath -Raw).Trim()}
}else{
    for($i=0;$i -lt 120;$i++){
        Start-Sleep -Milliseconds 250
        if(Test-Path -LiteralPath $ackPath){
            $status=(Get-Content -LiteralPath $ackPath -Raw).Trim()
            if($status){break}
        }
    }
}
if($status -ne 'captured'){throw "No live GPU capture ($status); no substitute image"}
$raw=Join-Path $bridge ('frame-{0:D3}.rgba' -f $id)
$meta=Join-Path $bridge ('frame-{0:D3}.meta' -f $id)
$m=(Get-Content -LiteralPath $meta -Raw).Trim()
if($m -notmatch '^(\d+) (\d+) ([01]) ([01]) ([01])$'){throw 'Invalid emulator GPU capture metadata'}
$w=[int]$Matches[1];$h=[int]$Matches[2];$fmt=if($Matches[3] -eq '1'){'bgra'}else{'rgba'}
$filters=@(); if($Matches[4] -eq '1'){$filters+='hflip'};if($Matches[5] -eq '1'){$filters+='vflip'}
if($w -lt 1 -or $h -lt 1 -or $w -gt 4096 -or $h -gt 4096 -or (Get-Item -LiteralPath $raw).Length -ne $w*$h*4){throw 'Invalid emulator GPU capture pixels'}
$stem='shot-{0:D3}-{1}' -f $id,$Label
$png=Join-Path $dir ($stem+'.png')
$ff=(Get-Command ffmpeg.exe).Source
$a=@('-v','error','-nostdin','-f','rawvideo','-pix_fmt',$fmt,'-video_size',"${w}x${h}",'-i',$raw,'-frames:v','1','-threads','1')
if($filters.Count){$a+=@('-vf',($filters-join ','))}
& $ff @a $png
if($LASTEXITCODE -or -not(Test-Path -LiteralPath $png)){throw 'GPU PNG conversion failed'}
$post=Get-Content -LiteralPath $guest -Tail 16
$rec=[ordered]@{pid=$l.pid;nro_sha=$actualHash;movie_cap=$l.movie_cap;level_override=$l.level_override;png=$png;gpu_sha=(Get-FileHash -LiteralPath $raw).Hash;png_sha=(Get-FileHash -LiteralPath $png).Hash;pixels=$m;pre=$pre;post=$post;utc=[DateTime]::UtcNow.ToString('o')}
$rec | ConvertTo-Json -Depth 3 | Set-Content -Encoding utf8 -LiteralPath (Join-Path $dir ($stem+'.json'))
[pscustomobject]$rec | Select-Object pid,png,png_sha,pixels,utc | ConvertTo-Json
