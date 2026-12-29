#Requires -Version 7.4
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$script:count = 0

function Assert($condition,[string]$label) {
    if (-not $condition) { throw "FAIL $label" }
    $script:count++
    "PASS $label"
}
function Run-Cli([string[]]$argv) {
    $cli = Join-Path $root 'tools/workspace.ps1'
    $out = & "$PSHOME/pwsh.exe" -NoProfile -File $cli @argv 2>&1
    [pscustomobject]@{ Code=$LASTEXITCODE; Text=($out -join [Environment]::NewLine) }
}

$docs = @('current-state','donor-audit','architecture','roadmap','build','performance','test-matrix','known-issues','optimization-registry')
foreach ($d in $docs) {
    Assert (Test-Path -LiteralPath (Join-Path $root "docs/$d.md") -PathType Leaf) "docs/$d.md"
}
$files = @(Get-Item -LiteralPath (Join-Path $root 'AGENTS.md'),(Join-Path $root 'README.md'),(Join-Path $root 'references/README.md'),(Join-Path $root 'THIRD_PARTY_NOTICES.md'),(Join-Path $root 'LICENSES/README.md'),(Join-Path $root 'docs/reports/README.md')) +
    @(Get-ChildItem -LiteralPath (Join-Path $root 'docs') -Filter '*.md' -File)
foreach ($doc in $files) {
    $m = [regex]::Matches([IO.File]::ReadAllText($doc.FullName), '\]\(([^\s#)]+)(?:#[^)]*)?\)')
    foreach ($link in $m) {
        $target=$link.Groups[1].Value
        if ($target -match '^https://') { continue }
        $dest = [IO.Path]::GetFullPath((Join-Path $doc.DirectoryName $target))
        $inRepo = $dest.StartsWith($root + [IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)
        Assert ($inRepo -and (Test-Path -LiteralPath $dest)) "link $($doc.Name) -> $target"
    }
}

foreach ($action in @('status','build','deploy')) {
    $r=Run-Cli @($action,'-Json')
    Assert ($r.Code -eq 0) "$action returns success for read-only inspection"
    $j=$r.Text | ConvertFrom-Json -AsHashtable
    Assert ($j.schemaVersion -eq 1 -and $j.project -ceq 'metalcomp-nx' -and $j.displayName -ceq 'Metalcomp NX' -and $j.stage -eq 'scaffold' -and $j.action -eq $action) "$action reports matching scaffold identity"
    Assert (-not $j.switchAutomation.contacted -and -not $j.switchAutomation.authorizedInCli) "$action never contacts Switch"
    Assert ($j.blockers -is [array]) "$action blockers stay an array"
    Assert ($j.hostReference.selected -and $j.hostReference.target -ceq 'win-x64-d3d11' -and -not $j.hostReference.verifiedByInspection) "$action distinguishes host receipt presence from verification"
    Assert ($j.result -eq $(if ($action -eq 'status') { 'inspection-only' } else { 'dry-run-blocked' })) "$action is not mislabeled as execution"
    Assert ($j.projectVolume.freeBytes -ge 0 -and $j.projectVolume.largeOperationFloorBytes -eq 20GB) "$action records disk budget"
}
foreach ($action in @('build','deploy')) {
    $r=Run-Cli @($action,'-Execute')
    Assert ($r.Code -eq 2 -and $r.Text.Contains('Execution blocked:')) "$action execution fails closed"
}
$r=Run-Cli @('not-a-command')
Assert ($r.Code -ne 0) 'unknown action rejected'

$actualRoot = & git -C $root rev-parse --show-toplevel
$gitCode = $LASTEXITCODE
Assert ($gitCode -eq 0 -and [IO.Path]::GetFullPath($actualRoot).Equals($root,[StringComparison]::OrdinalIgnoreCase)) 'Git root is the project, not its parent'
$private = @('config/workspace.local.json','original/owned.gcm','original/owned.xbe','references/donor/README.md','generated/guest.c','build/metalcomp-nx.elf','artifacts/metalcomp-nx.nro','runs/test/log.json','keys/prod.keys','firmware/f.bin','saves/p.gci','captures/log.txt','docs/reports/private-receipt.md','docs/private/note.md','AGENTS.local.md','.local/publication-prep/originals/AGENTS.md','.agents/private/notes.md','.claude/settings.local.json','.env','keys/example.pem','original/game.iso','artifacts/build.zip')
foreach ($path in $private) {
    $null = & git -C $root check-ignore -q --no-index -- $path
    Assert ($LASTEXITCODE -eq 0) "Git excludes $path"
}
foreach ($path in @('AGENTS.md','docs/build.md','references/README.md','config/workspace.example.json','tools/workspace.ps1','tests/infra.ps1','THIRD_PARTY_NOTICES.md','LICENSES/README.md','docs/reports/README.md')) {
    $null = & git -C $root check-ignore -q --no-index -- $path
    Assert ($LASTEXITCODE -eq 1) "Git can track $path"
}
$trackedIgnored = @(& git -C $root ls-files -ci --exclude-standard)
Assert ($LASTEXITCODE -eq 0 -and $trackedIgnored.Count -eq 0) 'No ignored paths already tracked'
"$script:count scaffold checks passed. No device or network operations."
