param(
    [ValidateRange(10,3600)][int]$Seconds=200,
    [switch]$ShowWindow,
    [switch]$QaPad,
    [switch]$GpuSmoke,
    [switch]$DspSmoke,
    [switch]$MusyxSmoke,
    [switch]$VisualReference,
    [switch]$WarmCache,
    [switch]$DescribeWarmCache,
    [switch]$GameplayQa,
    [switch]$MstProfile,
    [switch]$MoviePcmProbe,
    [switch]$ShortenMovies,
    [ValidateSet(-1,5,13,21)][int]$Level=-1,
    [ValidateRange(0,3600)][int]$MaxSeconds=0,
    [ValidateRange(0,180)][int]$CampaignIntroTailSeconds=0,
    [switch]$CampaignProgressProof,
    [ValidateRange(95,300)][int]$CampaignNoProgressSeconds=95
)
$ErrorActionPreference='Stop'
if($VisualReference -and ($GpuSmoke -or $DspSmoke -or $MusyxSmoke -or $MoviePcmProbe)){throw 'Visual reference runs have no audio/graphics fixture'}
if($GameplayQa -and ($VisualReference -or $ShortenMovies)){throw 'Scoped gameplay QA requires the current compatible NRO and no global cap'}
if(($MstProfile -or $GameplayQa -or $ShortenMovies -or $Level -ge 0) -and -not $QaPad){throw 'Explicit scenario overrides require -QaPad'}
if(($GpuSmoke -or $DspSmoke -or $MusyxSmoke) -and ($QaPad -or $ShowWindow -or $MoviePcmProbe)){throw 'Synthetic smoke is headless and independent of the controller/movie fixtures'}
if(([int]$GpuSmoke.IsPresent+[int]$DspSmoke.IsPresent+[int]$MusyxSmoke.IsPresent) -gt 1){throw 'Select one isolated synthetic fixture'}
if($MoviePcmProbe -and ($GameplayQa -or $ShortenMovies -or $Level -ge 0)){throw 'VUG PCM probe cannot be combined with movie/level replacement'}
if($MaxSeconds -eq 0){$MaxSeconds=$Seconds}
if($MaxSeconds -lt $Seconds){throw 'MaxSeconds must be >= Seconds'}
$baseMax=$MaxSeconds-$CampaignIntroTailSeconds
$campaignMode=[bool]($CampaignProgressProof -or $CampaignIntroTailSeconds)
if($campaignMode){
    if(-not $GameplayQa -or $Level -ne -1 -or $baseMax -lt $Seconds){throw 'Campaign proof mode is for the original campaign only'}
    . (Join-Path $PSScriptRoot 'emulator_proof_progress.ps1')
}
[Console]::OutputEncoding=[Text.Encoding]::UTF8
$root=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$profile=Join-Path $root 'emu/ryubing-metalcomp'
$exe='D:\Projects\recompile\xbox-original\emu\Ryubing-reNut-2026-10-21\build-hbabi-final-qa-police-20261225\Ryujinx.exe'
$iso=Join-Path $root 'original/Metal Arms - Glitch in the System (USA).iso'
$nroName=if($VisualReference){'metalcomp-nx.previous.nro'}else{'metalcomp-nx.nro'}
$nro=Join-Path $root ('build/nx/diagnostic/'+$nroName)
if($VisualReference -and (Get-FileHash -LiteralPath $nro).Hash -ne '3E2FAE906B34C15E6510089A8E7FCFE494D227A48C154D16530CEF9D968B6958'){throw 'Verified 3E2 visual rollback missing; no substitution'}
$app=Join-Path $profile 'sdcard/switch/metalcomp-nx'
if($DescribeWarmCache){$WarmCache=$true}
$cacheProfile=$null
if($WarmCache){
    if(-not $DescribeWarmCache -and -not (Get-Command Start-Process).Parameters.ContainsKey('Environment')){
        throw 'Warm cache requires PowerShell 7.4+ child-only environment support'
    }
    if($ShowWindow -or $GpuSmoke -or $DspSmoke -or $MusyxSmoke -or $MoviePcmProbe){
        throw 'Warm cache is for the pinned headless Metalcomp game, not a window or synthetic fixture'
    }
    . (Join-Path $PSScriptRoot 'emulator_warm_cache.ps1')
    $cacheProfile=Get-MetalcompWarmCacheProfile $root $profile $nro $exe (Join-Path $PSScriptRoot 'metalcomp-warm-cache.json')
    # This branch must precede all run/profile writes and may be used during a live run.
    if($DescribeWarmCache){$cacheProfile | ConvertTo-Json -Depth 4; return}
}
if((Get-PSDrive D).Free -lt 20GB){throw '20 GiB disk floor'}
foreach($p in @($profile,$exe,$iso,$nro,($app+'/game/game.iso'))){if(-not(Test-Path -LiteralPath $p)){throw "Missing verified input $p"}}
if($MoviePcmProbe -or $MusyxSmoke){
    $build=Get-Content -LiteralPath (Join-Path $root 'build/nx/diagnostic/manifest.json') -Raw | ConvertFrom-Json
    if(-not($build.moviePcmProbe.enabled -and $build.moviePcmProbe.witnesses.'ppc_funcs_029.c'.entry -eq '0x80367DE0')){throw 'Current artifact has no exact Bink producer witness'}
}
if(Get-CimInstance Win32_Process -Filter "Name = 'Ryujinx.exe'" | Where-Object {$_.CommandLine -like "*$profile*"}){throw 'Own profile already running'}
$run=Join-Path $root ('runs/ryubing/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff')+'-metalcomp')
New-Item -ItemType Directory -Path $run | Out-Null
if(Test-Path -LiteralPath ($app+'/logs/last-boot.log')){Move-Item -LiteralPath ($app+'/logs/last-boot.log') -Destination (Join-Path $run 'previous-guest.log')}
$oldEfb=Join-Path $run 'previous-efb'
foreach($f in (Get-ChildItem -LiteralPath ($app+'/logs') -File | Where-Object Name -Match '^efb-\d+\.rgba$')){
    New-Item -ItemType Directory -Force -Path $oldEfb | Out-Null
    Move-Item -LiteralPath $f.FullName -Destination (Join-Path $oldEfb $f.Name)
}
foreach($n in @('qa-pad.enabled','qa-pad.txt','qa-scenario.cfg','qa-gpu-smoke.enabled','qa-mst-profile.enabled','qa-movie-pcm.enabled')){
    $p=Join-Path $app $n
    if(Test-Path -LiteralPath $p){Move-Item -LiteralPath $p -Destination (Join-Path $run ('previous-'+$n))}
}
if($GpuSmoke){Set-Content -Encoding ascii -LiteralPath (Join-Path $app 'qa-gpu-smoke.enabled') -Value 'Metalcomp-NX GPU smoke v1'}
if($DspSmoke){Set-Content -Encoding ascii -LiteralPath (Join-Path $app 'qa-gpu-smoke.enabled') -Value 'Metalcomp-NX DSP smoke v1'}
if($MusyxSmoke){Set-Content -Encoding ascii -LiteralPath (Join-Path $app 'qa-gpu-smoke.enabled') -Value 'Metalcomp-NX live MusyX burst v3'}
if($MstProfile){Set-Content -Encoding ascii -LiteralPath (Join-Path $app 'qa-mst-profile.enabled') -Value 'Metalcomp-NX MST timing v1'}
if($MoviePcmProbe){Set-Content -Encoding ascii -LiteralPath (Join-Path $app 'qa-movie-pcm.enabled') -Value 'Metalcomp-NX VUG PCM v2'}
if($QaPad){
    Set-Content -Encoding ascii -LiteralPath (Join-Path $app 'qa-pad.enabled') -Value 'Metalcomp-NX QA v1'
    Set-Content -Encoding ascii -LiteralPath (Join-Path $app 'qa-pad.txt') -Value ''
    if($ShortenMovies -or $GameplayQa -or $Level -ge 0){
        $policy=if($GameplayQa){2}else{[int]$ShortenMovies.IsPresent}
        Set-Content -Encoding ascii -LiteralPath (Join-Path $app 'qa-scenario.cfg') -Value (('{0} {1}' -f $policy,$Level))
    }
}
$bridge=Join-Path $profile 'qa-bridge'
if(-not $ShowWindow){
    New-Item -ItemType Directory -Force -Path $bridge | Out-Null
    $old=Join-Path $run 'previous-bridge'
    foreach($f in (Get-ChildItem -LiteralPath $bridge -File | Where-Object Name -Match '^(command\.txt|ack-\d{3}\.txt|frame-\d{3}\.(rgba|meta))$')){
        New-Item -ItemType Directory -Force -Path $old | Out-Null
        Move-Item -LiteralPath $f.FullName -Destination (Join-Path $old $f.Name)
    }
    Set-Content -Encoding ascii -LiteralPath (Join-Path $bridge 'enabled') -Value '1'
    $env:RYUBING_HOMEBREW_ABI='1'; $env:RYUBING_HOMEBREW_QA='1'
}
$lease=[IO.File]::Open($iso,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
try {
    # Do not use --use-main-config or change this headless recipe. Its omitted
    # disable-ptc/disable-shader-cache switches allow the two opt-in child env gates.
    $argv=@('--root-data-dir',('"{0}"' -f $profile),'--graphics-backend','Vulkan','--hide-updates','--local-only-amiibo',('"{0}"' -f $nro))
    if(-not $ShowWindow){$argv=@('--no-gui','--memory-manager-mode','HostMappedUnsafe','--resolution-scale','1','--audio-volume','0','--input-id-1','0','--disable-file-logging','--root-data-dir',('"{0}"' -f $profile),'--graphics-backend','Vulkan',('"{0}"' -f $nro))}
    $style=if($ShowWindow){'Normal'}else{'Hidden'}
    $start=@{FilePath=$exe;ArgumentList=$argv;WorkingDirectory=$run;WindowStyle=$style;PassThru=$true;
        RedirectStandardOutput=(Join-Path $run 'stdout.log');RedirectStandardError=(Join-Path $run 'stderr.log')}
    if($cacheProfile){
        # A PowerShell 7 child-only environment: no persistent/profile setting changes.
        $start.Environment=$cacheProfile.environment
    }
    $proc=Start-Process @start
    $procStart=$proc.StartTime; $null=$proc.Handle
    [ordered]@{pid=$proc.Id; start=$procStart.ToUniversalTime().ToString('o'); emulator=$exe; profile=$profile; requested_warm_cache=$cacheProfile; nro_sha=(Get-FileHash $nro -Algorithm SHA256).Hash; nro_name=$nroName; visual_reference=$VisualReference.IsPresent; input_mode='one NTFS ISO, read/delete-denying lease'; qa_pad=$QaPad.IsPresent; gpu_smoke=$GpuSmoke.IsPresent; dsp_smoke=$DspSmoke.IsPresent; musyx_smoke=$MusyxSmoke.IsPresent; mst_profile=$MstProfile.IsPresent; movie_pcm_probe=$MoviePcmProbe.IsPresent; movie_cap=($ShortenMovies.IsPresent -or $GameplayQa.IsPresent); gameplay_qa=$GameplayQa.IsPresent; level_override=$Level; seconds=$Seconds; max_seconds=$MaxSeconds; intro_tail_seconds=$CampaignIntroTailSeconds; campaign_progress_proof=$campaignMode; campaign_no_progress_seconds=$CampaignNoProgressSeconds; log=$run} | ConvertTo-Json | Set-Content -Encoding utf8 -LiteralPath (Join-Path $run 'launch.json')
    Write-Output "PID $($proc.Id); $run"
    $deadline=$Seconds
    $lastProgress=''
    $proofTailGranted=$false
    $routeMax=$baseMax
    $watch=[Diagnostics.Stopwatch]::StartNew()
    $proofProgressAt=0.0;$proofSampleAt=0.0
    if($campaignMode){$proofProgress=Get-OriginalCampaignProgress @()}
    for($i=0;$i -lt $deadline;$i++){
        if($proc.HasExited){break}
        Start-Sleep -Seconds 1
        if($campaignMode){
            # This mode has one real overall clock, not a second implicit
            # 180/190-second milestone cutoff while actual loading advances.
            $i=[int][Math]::Floor($watch.Elapsed.TotalSeconds)
            if($i -ge $deadline){break}
            if($i -ge $proofSampleAt){
                $rows=if(Test-Path ($app+'/logs/last-boot.log')){Get-Content -LiteralPath ($app+'/logs/last-boot.log')}else{@()}
                $p=Get-OriginalCampaignProgress $rows
                if(Test-OriginalCampaignProgress $proofProgress $p){$proofProgressAt=$i;$proofProgress=$p}
                $proofSampleAt=$i+5
                if($i-$proofProgressAt -ge $CampaignNoProgressSeconds){
                    Write-Output "Original campaign progress watchdog: no new DVD / resource / eligible displayed-menu work for ${CampaignNoProgressSeconds}s; DVD=$($p.Dvd) resources=$($p.Asset) FIFO=$($p.Fifo) VI=$($p.Vi) phase=$($p.Phase)"
                    break
                }
            }
        }
        if(Test-Path ($app+'/logs/last-boot.log')){
            if(($i%10)-eq 0){Get-Content ($app+'/logs/last-boot.log') -Tail 4}
            if($QaPad -and -not $campaignMode -and (Select-String -LiteralPath ($app+'/logs/last-boot.log') -Pattern '^\[qa-pad-failed\]' -Quiet)){
                Write-Output 'Diagnostic controller witness failed; ending this host test without a guest STOP'
                break
            }
            if(Select-String -LiteralPath ($app+'/logs/last-boot.log') -Pattern '\[STOP at|guest-exit|\[(gpu|dsp)-smoke-pass\]' -Quiet){Start-Sleep -Seconds 4;break}
            if($CampaignIntroTailSeconds -and -not $proofTailGranted){
                $milestone=Select-String -LiteralPath ($app+'/logs/last-boot.log') -Pattern '^\[qa-movie\] Explicit donor QA cap: movies/gc_intro\$\.bik after successful original open, frames=[1-9]\d+->1$|^\[level\] Original level request: 1 Seal the Mines entry=1$' | Select-Object -First 1
                if($milestone){
                    $proofTailGranted=$true
                    # Only this concrete campaign event unlocks a finite post-intro test tail.
                    $routeMax=[Math]::Min($MaxSeconds,[Math]::Max($deadline,$i+$CampaignIntroTailSeconds))
                    $deadline=$routeMax
                    Write-Output "Original campaign milestone; bounded tail to second $routeMax (ceiling $MaxSeconds): $($milestone.Line)"
                }
            }
            if(-not $campaignMode -and $i -ge ($deadline-1) -and $deadline -lt $routeMax){
                $rows=Get-Content -LiteralPath ($app+'/logs/last-boot.log') -Tail 160
                $stage=($rows | Where-Object {$_ -match 'DVD read|ASSET return|BinkOpen path|Original level request|GX XFB present'} | Select-Object -Last 1)
                $latest=($rows | Where-Object {$_ -match '^guest progress DVD bytes='} | Select-Object -Last 1)
                $activity=''
                if($latest -match '^guest progress DVD bytes=(\d+) FIFO bytes=(\d+) VI retraces='){
                    $activity="DVD/FIFO bytes $($Matches[1])/$($Matches[2])"
                }
                # Guest clock/heartbeat alone does not count; warming an actual
                # FIFO with slow XFBs should not appear abandoned at the deadline.
                $p=("$stage | $activity").Trim()
                $verifiedNext=if($VisualReference -or $GameplayQa){
                    Select-String -Quiet -LiteralPath ($app+'/logs/last-boot.log') -Pattern 'Original BinkOpen path=movies/(?:GC_(?:VUG|SOL|SAS)_Logo|gc_intro\$)\.bik|Original level request:|QA PAD seq='
                }else{[bool]($stage -or $activity)}
                if($verifiedNext -and ($stage -or $activity) -and $p -ne $lastProgress){
                    $lastProgress=$p;$deadline=[Math]::Min($deadline+180,$routeMax)
                    Write-Output "Live game progress; extending window to $deadline seconds (stage max $routeMax, ceiling $MaxSeconds): $p"
                }
            }
        }
    }
    if((-not $ShowWindow) -and (-not $GpuSmoke) -and (-not $DspSmoke) -and (-not $MusyxSmoke) -and (-not $proc.HasExited)){
        $command=Join-Path $bridge 'command.txt'
        $lastCapture=0
        Get-ChildItem -LiteralPath $bridge -File | ForEach-Object {
            if($_.Name -match '^ack-(\d{3})\.txt$'){$lastCapture=[Math]::Max($lastCapture,[int]$Matches[1])}
        }
        if((Test-Path -LiteralPath $command) -and ((Get-Content -LiteralPath $command -Raw) -match '^(\d+)\s')){
            $lastCapture=[Math]::Max($lastCapture,[int]$Matches[1])
        }
        $captureId=$lastCapture+1
        if($captureId -gt 999){throw 'Capture sequence exhausted'}
        $id='{0:D3}' -f $captureId
        $ack=Join-Path $bridge "ack-$id.txt"
        $frameRaw=Join-Path $bridge "frame-$id.rgba"
        $frameMeta=Join-Path $bridge "frame-$id.meta"
        Set-Content -Encoding ascii -LiteralPath $command -Value "$captureId capture"
        for($i=0;$i -lt 15;$i++){if($proc.HasExited -or (Test-Path -LiteralPath $ack)){break}; Start-Sleep -Seconds 1}
        if(Test-Path -LiteralPath $ack){Copy-Item -LiteralPath $ack -Destination (Join-Path $run 'capture-ack.txt')}
        if((Test-Path -LiteralPath $ack) -and ((Get-Content -LiteralPath $ack -Raw).Trim() -eq 'captured')){
            Copy-Item -LiteralPath $ack -Destination (Join-Path $run "ack-$id.txt")
            Copy-Item -LiteralPath $frameRaw -Destination (Join-Path $run 'frame-001.rgba')
            Copy-Item -LiteralPath $frameMeta -Destination (Join-Path $run 'frame-001.meta')
            $m=(Get-Content (Join-Path $run 'frame-001.meta') -Raw).Trim().Split(' ')
            $format=if($m[2] -eq '1'){'bgra'}else{'rgba'}
            $filters=@(); if($m[3] -eq '1'){$filters+='hflip'}; if($m[4] -eq '1'){$filters+='vflip'}
            $ff=Get-Command ffmpeg.exe -ErrorAction SilentlyContinue
            if($ff){$argsF=@('-v','error','-nostdin','-f','rawvideo','-pix_fmt',$format,'-video_size',($m[0]+'x'+$m[1]),'-i',(Join-Path $run 'frame-001.rgba'),'-frames:v','1','-threads','1')
                if($filters.Count){$argsF+=@('-vf',($filters -join ','))}
                & $ff.Source @argsF (Join-Path $run 'frame-001.png')
            }
            Write-Output "Captured actual emulator GPU surface: $($m[0])x$($m[1])"
        }
    }
    foreach($f in (Get-ChildItem -LiteralPath ($app+'/logs') -File | Where-Object Name -Match '^efb-\d+\.rgba$')){
        Copy-Item -LiteralPath $f.FullName -Destination (Join-Path $run $f.Name)
    }
    if(Test-Path ($app+'/logs/last-boot.log')){Copy-Item -LiteralPath ($app+'/logs/last-boot.log') -Destination (Join-Path $run 'guest.log')}
    if(-not $proc.HasExited){
        $null=$proc.CloseMainWindow()
        if(-not $proc.WaitForExit(5000)){if((-not $proc.HasExited) -and $proc.StartTime -eq $procStart){$proc.Kill(); $null=$proc.WaitForExit(5000)}}
    }
    Write-Output "Exit $($proc.ExitCode)"
    Get-Content (Join-Path $run 'stdout.log') -Tail 40
    if(Test-Path ($run+'/guest.log')){Get-Content ($run+'/guest.log') -Tail 45}
} finally {$lease.Dispose()}
