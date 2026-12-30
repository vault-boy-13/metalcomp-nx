
param([ValidateRange(60,90)][int]$Seconds=90)
$ErrorActionPreference='Stop'
[Console]::OutputEncoding=[Text.Encoding]::UTF8
$root=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$source=Join-Path $root 'emu/ryubing-metalcomp'
$nro=Join-Path $root 'build/nx/diagnostic/metalcomp-nx.nro'
$iso=Join-Path $root 'original/Metal Arms - Glitch in the System (USA).iso'
$exe='D:\Projects\recompile\xbox-original\emu\Ryubing\Ryujinx.exe'
$expectedExe='0A5D0CBF8188D88E9BE86F097847D205D4E450505566E473482A96D60D0244F2'
$expectedNro='F6288432BE0E94DD0C66128D6BF7ACE0708F5FD10CBADB3D4ABB8E94643A612A'
if((Get-PSDrive D).Free -lt 20GB){throw '20 GiB disk floor'}
if((Get-FileHash -LiteralPath $exe).Hash -ne $expectedExe -or (Get-FileHash -LiteralPath $nro).Hash -ne $expectedNro){throw 'Stock comparison requires archived executable and exact F628 NRO'}
if(Get-CimInstance Win32_Process -Filter "Name = 'Ryujinx.exe'" | Where-Object {$_.CommandLine -like "*$source*"} ){throw 'Existing Metalcomp reNut process must finish before the stock comparison'}
$run=Join-Path $root ('runs/ryubing/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff')+'-metalcomp-stock-musyxb')
$profile=Join-Path $run 'isolated-root'
$app=Join-Path $profile 'sdcard/switch/metalcomp-nx'
$registered=Join-Path $source 'bis/system/Contents/registered'
$registered=(Resolve-Path -LiteralPath $registered).Path
$regFiles=@(Get-ChildItem -LiteralPath $registered -File -Recurse)
if($regFiles.Count -ne 238){throw 'Unexpected authorized local firmware file inventory'}
$sourceApp=Join-Path $source 'sdcard/switch/metalcomp-nx'
$default=Join-Path ([Environment]::GetFolderPath('ApplicationData')) 'Ryujinx/Config.json'
$leases=[System.Collections.Generic.List[IDisposable]]::new()
$proc=$null
$defaultBefore=''
$procStart=$null
$cfgWitness=$false
$startUtc=''
$lastReason=''
function Add-ReadLock([string]$path){
    $leases.Add([IO.File]::Open($path,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read))
}
function Owned-Stop {
    if($null -eq $proc -or $proc.HasExited){return}
    $check=Get-Process -Id $proc.Id -ErrorAction SilentlyContinue
    if($check -and $check.Path -eq $exe -and $check.StartTime.ToUniversalTime().ToString('o') -eq $startUtc){
        Stop-Process -Id $check.Id
        $null=$proc.WaitForExit(6000)
    }
}
New-Item -ItemType Directory -Path $profile,$app,($app+'/game'),($app+'/logs'),($profile+'/system'),($profile+'/scratch') -Force | Out-Null
try{
    if(Test-Path -LiteralPath $default){
        Add-ReadLock $default
        $defaultBefore=(Get-FileHash -LiteralPath $default).Hash
    }
    Copy-Item -LiteralPath (Join-Path $source 'Config.json') -Destination (Join-Path $profile 'Config.json')
    $cfgHash=(Get-FileHash -LiteralPath (Join-Path $profile 'Config.json')).Hash
    foreach($f in $regFiles){
        if($f.Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Firmware payload is not an ordinary local file'}
        $rel=[IO.Path]::GetRelativePath($registered,$f.FullName)
        if([IO.Path]::IsPathRooted($rel) -or $rel.StartsWith('..')){throw 'Firmware item escaped authorized registered directory'}
        $out=Join-Path (Join-Path $profile 'bis/system/Contents/registered') $rel
        New-Item -ItemType Directory -Path (Split-Path -Parent $out) -Force | Out-Null
        New-Item -ItemType HardLink -Path $out -Target $f.FullName | Out-Null
        Add-ReadLock $f.FullName
    }
    $key=Join-Path $source 'system/prod.keys'
    New-Item -ItemType HardLink -Path (Join-Path $profile 'system/prod.keys') -Target $key | Out-Null
    Add-ReadLock $key
    New-Item -ItemType HardLink -Path (Join-Path $app 'game/game.iso') -Target $iso | Out-Null
    Add-ReadLock $iso
    $saveDir=Join-Path $sourceApp 'saves'
    $save=@(Get-ChildItem -LiteralPath $saveDir -File -Recurse -Filter *.gci)
    if($save.Count -ne 1 -or $save[0].Length -ne 32832){throw 'Expect the one proven small test GCI only'}
    $relativeSave=[IO.Path]::GetRelativePath($saveDir,$save[0].FullName)
    if([IO.Path]::IsPathRooted($relativeSave) -or $relativeSave.StartsWith('..')){throw 'Save outside isolated test root'}
    $saveTarget=Join-Path (Join-Path $app 'saves') $relativeSave
    New-Item -ItemType Directory -Path (Split-Path -Parent $saveTarget) -Force | Out-Null
    Copy-Item -LiteralPath $save[0].FullName -Destination $saveTarget
    $sourceSaveHash=(Get-FileHash -LiteralPath $save[0].FullName).Hash
    if((Get-FileHash -LiteralPath $saveTarget).Hash -ne $sourceSaveHash){throw 'Isolated test GCI byte mismatch'}
    Set-Content -Encoding ascii -LiteralPath (Join-Path $app 'qa-gpu-smoke.enabled') -Value 'Metalcomp-NX live MusyX burst v3'
    $env:RYUBING_HOMEBREW_ABI='1'; $env:RYUBING_HOMEBREW_QA='1'
    $env:TEMP=Join-Path $profile 'scratch'; $env:TMP=$env:TEMP
    $env:DOTNET_BUNDLE_EXTRACT_BASE_DIR=Join-Path $profile 'scratch/bundle'
    $stdout=Join-Path $run 'stdout.log'
    $stderr=Join-Path $run 'stderr.log'
    $guest=Join-Path $app 'logs/last-boot.log'
    $argv=@('--no-gui','--memory-manager-mode','HostMappedUnsafe','--resolution-scale','1','--audio-volume','0','--input-id-1','0','--disable-file-logging','--root-data-dir',('"{0}"' -f $profile),'--graphics-backend','Vulkan',('"{0}"' -f $nro))
    $others=@(Get-Process -Name Ryujinx -ErrorAction SilentlyContinue).Count
    $proc=Start-Process -FilePath $exe -ArgumentList $argv -WorkingDirectory $run -WindowStyle Hidden -PassThru -RedirectStandardOutput $stdout -RedirectStandardError $stderr
    $procStart=$proc.StartTime; $startUtc=$procStart.ToUniversalTime().ToString('o')
    [ordered]@{pid=$proc.Id; start=$startUtc; emulator=$exe; executable_sha=$expectedExe; profile=$profile; source_config_sha=$cfgHash; nro_sha=$expectedNro; original_iso='single locked NTFS image'; firmware_files=$regFiles.Count; isolated_save_sha=$sourceSaveHash; other_emulator_processes=$others; musyx_smoke=$true; movie_cap=$false; max_seconds=$Seconds}|ConvertTo-Json|Set-Content -Encoding utf8 -LiteralPath (Join-Path $run 'launch.json')
    Write-Output "Stock PID $($proc.Id); $run"
    while((-not $proc.HasExited) -and (([DateTime]::UtcNow-$procStart.ToUniversalTime()).TotalSeconds -lt $Seconds)){
        if((-not $cfgWitness) -and (Test-Path -LiteralPath $stdout)){
            foreach($line in @(Select-String -LiteralPath $stdout -Pattern 'Loading configuration from:|Launch Mode:')){
                if($line.Line.Contains($profile,[StringComparison]::OrdinalIgnoreCase)){$cfgWitness=$true}
                elseif($line.Line.Contains('Loading configuration from:')){
                    Owned-Stop
                    throw 'Alternate executable did not use the explicitly isolated config'
                }
            }
        }
        if((Test-Path -LiteralPath $guest) -and (Select-String -LiteralPath $guest -Pattern '\[STOP at|\[guest-exit\]' -Quiet)){
            $lastReason='original guest stop/exit'
            $null=$proc.WaitForExit(2000)
            break
        }
        Start-Sleep -Milliseconds 400
    }
    if(-not $lastReason){if($proc.HasExited){$lastReason='emulator exited before hard bound'}else{$lastReason='90-second hard cap (or selected smaller bound)'}}
    Owned-Stop
    if(Test-Path -LiteralPath $guest){Copy-Item -LiteralPath $guest -Destination (Join-Path $run 'guest.log')}
    $defaultAfter=if(Test-Path -LiteralPath $default){(Get-FileHash -LiteralPath $default).Hash}else{''}
    if($defaultBefore -cne $defaultAfter){throw 'Default Ryubing profile signature unexpectedly changed; do not retry'}
    $sourceSaveAfter=(Get-FileHash -LiteralPath $save[0].FullName).Hash
    if($sourceSaveAfter -ne $sourceSaveHash){throw 'Original isolated test GCI changed; stop'}
    [ordered]@{cfg_path_confirmed=$cfgWitness; default_config_unchanged=$true; test_save_source_unchanged=$true; own_pid_exited=$proc.HasExited; reason=$lastReason; wall_seconds=[Math]::Round(([DateTime]::UtcNow-$procStart.ToUniversalTime()).TotalSeconds,3)}|ConvertTo-Json|Set-Content -Encoding utf8 -LiteralPath (Join-Path $run 'isolated-outcome.json')
    if(Test-Path -LiteralPath $guest){Select-String -LiteralPath $guest -Pattern 'musyx-refill|pcm-stream-|pcm-path|pcm-clock|musyx-fixture-result|\[STOP|\[guest-exit' | Select-Object -Last 15 -ExpandProperty Line}
    else{Get-Content -LiteralPath $stdout -Tail 10; Get-Content -LiteralPath $stderr -Tail 8}
}finally{
    try{Owned-Stop}finally{foreach($l in $leases){$l.Dispose()}}
}
