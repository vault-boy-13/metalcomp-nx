# Direct homebrew only. Nothing here changes the loaded Config.json.
function Get-MetalcompShaderFingerprint {
    param([string]$Namespace, [string]$NroHash, [string]$ConfigHash,
          [string[]]$Build, [string[]]$GpuDrivers)
    $identity=(@($Namespace,"nro=$NroHash","config=$ConfigHash") +
        @($Build | Sort-Object -Unique) + @($GpuDrivers | Sort-Object -Unique)) -join "`n"
    $sha=[Security.Cryptography.SHA256]::Create()
    try { return [BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($identity))).Replace('-','').ToLowerInvariant() }
    finally { $sha.Dispose() }
}

function Get-MetalcompWarmCacheProfile {
    param([Parameter(Mandatory)][string]$Project,[Parameter(Mandatory)][string]$Profile,
          [Parameter(Mandatory)][string]$Nro,[Parameter(Mandatory)][string]$Executable,
          [Parameter(Mandatory)][string]$SpecPath)
    $spec=Get-Content -LiteralPath $SpecPath -Raw | ConvertFrom-Json
    if($spec.schema -cne 'metalcomp-ryubing-warm-cache-v1' -or
       $spec.data_root -cne 'emu/ryubing-metalcomp' -or -not $spec.headless -or
       $spec.backend -cne 'Vulkan' -or $spec.resolution_scale -ne 1 -or $spec.homebrew_abi -cne '1'){
        throw 'Warm-cache profile expects headless Vulkan, scale 1, and direct-homebrew ABI 1'
    }
    $expected=Join-Path $Project $spec.data_root
    if((Resolve-Path -LiteralPath $Profile).Path -ine (Resolve-Path -LiteralPath $expected).Path){
        throw 'Warm cache must use only the isolated Metalcomp data root'
    }
    $cacheGames=Join-Path $Profile 'games'
    foreach($dir in @($Profile,$cacheGames)){
        if((Get-Item -LiteralPath $dir).Attributes -band [IO.FileAttributes]::ReparsePoint){
            throw 'Warm cache data root and games directory may not redirect to another profile'
        }
    }
    $directory=Split-Path -Parent $Executable
    # In this pinned headless build, even --root-data-dir loses config precedence
    # to an application's local Config.json. Fail closed if that file appears.
    if(Test-Path -LiteralPath (Join-Path $directory 'Config.json')){
        throw 'A local emulator config would override the isolated root; warm cache not applied'
    }
    $build=@(foreach($component in $spec.binary_sha256.PSObject.Properties){
        if($component.Name -notmatch '^[\w.]+\.(?:dll|exe)$' -or $component.Value -notmatch '^[0-9A-F]{64}$'){
            throw 'Invalid warm-cache executable pin'
        }
        $actual=(Get-FileHash -LiteralPath (Join-Path $directory $component.Name)).Hash
        if($actual -cne $component.Value){throw "Installed component changed; re-audit warm cache: $($component.Name)"}
        '{0}={1}' -f $component.Name,$actual
    })
    if($build.Count -ne 10){throw 'Incomplete emulator build fingerprint'}
    # Include all possible adapters/drivers, conservatively rekeying even an unused GPU.
    # No device serial, system setting write, or requirement for admin privileges.
    $displayClass='HKLM:/SYSTEM/CurrentControlSet/Control/Class/{4d36e968-e325-11ce-bfc1-08002be10318}'
    $gpu=@(Get-ChildItem -LiteralPath $displayClass -ErrorAction SilentlyContinue |
        Where-Object PSChildName -match '^\d{4}$' |
        ForEach-Object {Get-ItemProperty -LiteralPath $_.PSPath -ErrorAction Stop} |
        Where-Object {$_.MatchingDeviceId -like 'pci*' -and $_.DriverDesc -and $_.DriverVersion} |
        ForEach-Object {'{0}|{1}|{2}' -f $_.DriverDesc,$_.DriverVersion,$_.MatchingDeviceId.ToUpperInvariant()} |
        Sort-Object -Unique)
    if(-not $gpu.Count){throw 'No local graphics driver identity; cannot address a safe shader cache'}
    $nroHash=(Get-FileHash -LiteralPath $Nro).Hash
    $configHash=(Get-FileHash -LiteralPath (Join-Path $Profile 'Config.json')).Hash
    $fingerprint=Get-MetalcompShaderFingerprint $spec.shader_namespace $nroHash $configHash $build $gpu
    # ProcessLoader accepts a 16-hex cache-only TitleId (not a guest program ID).
    $id=$fingerprint.Substring(0,16)
    $shaderPath=Join-Path $cacheGames ($id+'/cache/shader')
    $ptcPath=Join-Path $cacheGames 'homebrew-nro/cache/cpu'
    foreach($p in @($id,($id+'/cache'),($id+'/cache/shader'),'homebrew-nro','homebrew-nro/cache','homebrew-nro/cache/cpu','homebrew-nro/cache/cpu/0','homebrew-nro/cache/cpu/1')){
        $path=Join-Path $cacheGames $p
        if((Test-Path -LiteralPath $path) -and
           ((Get-Item -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint)){
            throw 'A preexisting cache path redirects outside the isolated profile'
        }
    }
    [pscustomobject][ordered]@{
        spec=$spec.schema; nro_sha=$nroHash; base_config_sha=$configHash;
        shader_id=$id; shader_fingerprint=$fingerprint; shader_directory=$shaderPath;
        ptc_directory=$ptcPath; ptc_selector='direct-nro-hbabi1-<loaded program SHA256>-<BSS size>';
        backend=$spec.backend; resolution_scale=$spec.resolution_scale;
        shader_cache_directory_exists=(Test-Path -LiteralPath $shaderPath);
        ptc_cache_directory_exists=(Test-Path -LiteralPath $ptcPath);
        environment=@{RYUBING_HOMEBREW_PTC='1';RYUJINX_HOMEBREW_SHADER_CACHE_ID=$id}
    }
}
