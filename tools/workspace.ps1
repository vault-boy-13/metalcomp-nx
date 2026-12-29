# Requires PowerShell 7.4+. The Switch scaffold has no build or deployment implementation; the host reference is separate.
#Requires -Version 7.4
[CmdletBinding()]
param(
    [Parameter(Position=0)][ValidateSet('status','build','test','deploy')][string]$Action='status',
    [switch]$Execute,
    [switch]$Json
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))

function Assert-Keys($value, [string[]]$keys, [string]$section) {
    if ($value -isnot [System.Collections.IDictionary]) { throw "Config: $section must be an object." }
    foreach ($key in $keys) {
        if (-not $value.Contains($key)) { throw "Config: missing $section.$key." }
    }
    foreach ($key in $value.Keys) {
        if ($key -cnotin $keys) { throw "Config: unrecognized key in $section." }
    }
}

function Assert-OptionalString($value, [string]$key) {
    if ($null -ne $value -and ($value -isnot [string] -or [string]::IsNullOrWhiteSpace($value))) {
        throw "Config: $key must be a non-empty string or null."
    }
}

function Read-Config {
    $localPath = Join-Path $root 'config/workspace.local.json'
    $present = Test-Path -LiteralPath $localPath
    $path = if ($present) { $localPath } else { Join-Path $root 'config/workspace.example.json' }
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw 'Config: expected a JSON file.' }
    if ((Get-Item -LiteralPath $path).Length -gt 65536) { throw 'Config: file exceeds 64 KiB.' }
    try { $cfg = Get-Content -LiteralPath $path -Raw -Encoding UTF8 | ConvertFrom-Json -AsHashtable -Depth 8 -ErrorAction Stop }
    catch { throw 'Config: malformed JSON. No commands were executed.' }

    Assert-Keys $cfg @('schemaVersion','game','tools','switch') 'root'
    Assert-Keys $cfg.game @('platform','input') 'game'
    Assert-Keys $cfg.tools @('devkitPro') 'tools'
    Assert-Keys $cfg.switch @('host','port','authTokenEnv') 'switch'
    if ($cfg.schemaVersion -isnot [long] -or $cfg.schemaVersion -ne 1) { throw 'Config: unsupported schemaVersion.' }
    Assert-OptionalString $cfg.game.platform 'game.platform'
    if ($null -ne $cfg.game.platform -and $cfg.game.platform -cnotin @('gamecube','xbox-original')) {
        throw 'Config: game.platform must be gamecube, xbox-original or null.'
    }
    Assert-OptionalString $cfg.game.input 'game.input'
    Assert-OptionalString $cfg.tools.devkitPro 'tools.devkitPro'
    Assert-OptionalString $cfg.switch.host 'switch.host'
    Assert-OptionalString $cfg.switch.authTokenEnv 'switch.authTokenEnv'
    if ($cfg.switch.port -isnot [long] -or $cfg.switch.port -lt 1 -or $cfg.switch.port -gt 65535) { throw 'Config: switch.port must be an integer from 1 to 65535.' }
    if ($null -ne $cfg.switch.host -and [Uri]::CheckHostName($cfg.switch.host) -eq [UriHostNameType]::Unknown) {
        throw 'Config: switch.host must be a hostname or IP address, not a URL.'
    }
    if ($null -ne $cfg.switch.authTokenEnv -and $cfg.switch.authTokenEnv -cnotmatch '^[A-Za-z_][A-Za-z0-9_]*$') {
        throw 'Config: switch.authTokenEnv must be an environment variable name.'
    }
    [pscustomobject]@{ InputPresent = $present; Values = $cfg }
}

function Get-SafeLocalPath([string]$value, [string]$field) {
    if ($value.StartsWith('\\') -or $value.StartsWith('//') -or $value -match '^\w+://') {
        throw "Config: $field must refer to a local filesystem path."
    }
    try {
        $path = [IO.Path]::GetFullPath($value, $root)
    } catch { throw "Config: invalid $field path." }
    if ($path -notmatch '^[A-Za-z]:[\\/]' -or $path.Substring(2).Contains(':')) { throw "Config: invalid local $field path." }
    return $path
}

function Get-SdkState($overridePath) {
    if ($null -ne $overridePath) {
        $paths = @(Get-SafeLocalPath $overridePath 'tools.devkitPro')
    } else {
        $candidate = [Environment]::GetEnvironmentVariable('DEVKITPRO')
        $paths = @(
            if ($candidate -match '^[A-Za-z]:[\\/]' -and -not $candidate.Substring(2).Contains(':')) { $candidate }
            'C:\devkitPro'
        ) | Select-Object -Unique
    }
    foreach ($path in $paths) {
        if (-not [IO.Directory]::Exists($path)) { continue }
        return [ordered]@{
            rootFound = $true
            overrideConfigured = ($null -ne $overridePath)
            aarch64GccFile = [IO.File]::Exists((Join-Path $path 'devkitA64/bin/aarch64-none-elf-gcc.exe'))
            libnxArchive = [IO.File]::Exists((Join-Path $path 'libnx/lib/libnx.a'))
            deko3dArchive = ([IO.File]::Exists((Join-Path $path 'libnx/lib/libdeko3d.a')) -or [IO.File]::Exists((Join-Path $path 'portlibs/switch/lib/libdeko3d.a')))
            sdkVerifiedByCompile = $false
        }
    }
    return [ordered]@{ rootFound=$false; overrideConfigured=($null -ne $overridePath); aarch64GccFile=$false; libnxArchive=$false; deko3dArchive=$false; sdkVerifiedByCompile=$false }
}

try {
    if ($Execute -and $Action -notin @('build','deploy')) { throw '-Execute is only valid for build or deploy.' }
    if ($Action -eq 'test') {
        if ($Json) { throw 'The test action does not support -Json.' }
        & (Join-Path $root 'tests/infra.ps1')
        exit 0
    }

    $parsed = Read-Config
    $cfg = $parsed.Values
    $inputState = 'unconfigured'
    if ($null -ne $cfg.game.input) {
        $inputPath = Get-SafeLocalPath $cfg.game.input 'game.input'
        $inputState = if ([IO.File]::Exists($inputPath) -or [IO.Directory]::Exists($inputPath)) { 'present-unverified' } else { 'not-found' }
    }
    $driveRoot = [IO.Path]::GetPathRoot($root)
    $freeBytes = [IO.DriveInfo]::new($driveRoot).AvailableFreeSpace
    $floor = 20GB
    $commands = [ordered]@{}
    foreach ($name in @('git','pwsh','python','cmake','ninja')) {
        $commands[$name] = [bool](Get-Command -Name $name -CommandType Application -ErrorAction SilentlyContinue)
    }
    $hostPath = Join-Path $root 'tools/host-dependencies.lock.json'
    $hostSelected = Test-Path -LiteralPath $hostPath -PathType Leaf
    $state = [ordered]@{
        schemaVersion=1
        project='metalcomp-nx'
        displayName='Metalcomp NX'
        action=$Action
        stage='scaffold'
        result=if ($Action -eq 'status') { 'inspection-only' } else { 'dry-run-blocked' }
        blockers=@(if ($hostSelected) { 'switch-backend-unimplemented' } else { 'base-unselected','owned-input-not-verified','build-backend-unimplemented' })
        hostReference=@{
            selected=$hostSelected
            target=if ($hostSelected) { 'win-x64-d3d11' } else { $null }
            inputReceiptPresent=(Test-Path -LiteralPath (Join-Path $root 'reports/host/input.json') -PathType Leaf)
            buildReceiptPresent=(Test-Path -LiteralPath (Join-Path $root 'build/host/manifest.json') -PathType Leaf)
            verifiedByInspection=$false
        }
        privateConfigPresent=$parsed.InputPresent
        selectedInputPlatform=$cfg.game.platform
        inputPathState=$inputState
        projectVolume=@{ freeBytes=$freeBytes; largeOperationFloorBytes=$floor; floorSatisfied=($freeBytes -ge $floor) }
        commandsFound=$commands
        devkitPro=(Get-SdkState $cfg.tools.devkitPro)
        switchAutomation=@{ configured=($null -ne $cfg.switch.host); contacted=$false; authorizedInCli=$false }
    }
    if ($Action -eq 'deploy') { $state.blockers += @('hardware-not-authorized','deploy-backend-unimplemented') }
    if ($freeBytes -lt $floor) { $state.blockers += 'insufficient-project-volume-space' }
    if ($Execute) {
        if ($freeBytes -lt $floor) { throw 'Execution blocked: the project volume has less than 20 GiB available.' }
        throw "Execution blocked: $Action is not implemented in the scaffold; no work began."
    }
    if ($Json) { $state | ConvertTo-Json -Depth 6 }
    else {
        "Metalcomp NX: $Action / $($state.result)."
        "Owned input: $inputState. Private config: $($state.privateConfigPresent)."
        "Project volume free: $([math]::Round($freeBytes / 1GB,2)) GiB (large-operation floor: 20 GiB)."
        "devkitPro files detected: $($state.devkitPro.rootFound); compile/link not checked."
        "Switch automation configured: $($state.switchAutomation.configured); not contacted."
        if ($hostSelected) { 'Windows host reference is separate: tools/host_baseline.py (receipts not validated by this status command).' }
        "Blockers: $($state.blockers -join ', ')."
    }
    exit 0
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    exit 2
}
