# Host-only original campaign test progress. Pre-title animation alone does
# not prove that the game is loading any resources.
function Get-OriginalCampaignProgress([string[]]$Rows) {
    $out=[ordered]@{Dvd=0L;Fifo=0L;Vi=0L;Asset=0L;Iso=0L;Phase=0L;Title=$false}
    foreach($line in $Rows){
        if($line -match '^guest progress DVD bytes=(\d+) FIFO bytes=(\d+) VI retraces=(\d+)'){
            $out.Dvd=[long]$Matches[1];$out.Fifo=[long]$Matches[2];$out.Vi=[long]$Matches[3]
        }elseif($line -match '^ASSET return target=801162E8 .*completed=(\d+) changed=([1-9]\d*)'){
            $out.Asset=[Math]::Max($out.Asset,[long]$Matches[1])
        }elseif($line -match '^\[iso-hash\] SD integrity: (\d+) /'){
            $out.Iso=[Math]::Max($out.Iso,[long]$Matches[1])
        }elseif($line -match '^\[bink-open\] Original BinkOpen path=movies/(gc_Loading2\.bik|gc_License\.bik|GC_VUG_Logo\.bik|GC_SOL_logo\.bik|GC_SAS_Logo\.bik|gc_intro\$\.bik)$'){
            $ordinal=switch -CaseSensitive ($Matches[1]) {
                'gc_Loading2.bik' {1}
                'gc_License.bik' {2}
                'GC_VUG_Logo.bik' {3}
                'GC_SOL_logo.bik' {4}
                'GC_SAS_Logo.bik' {5}
                'gc_intro$.bik' {7}
            }
            $out.Phase=[Math]::Max($out.Phase,[long]$ordinal)
        }elseif($line -match '^GX EFB texture #5 BP52=010003 PE=0 \(512,0 128x128\)->128x128 fmt=0 EA=015D2500 pitch=512 span=8192 filter=16/32/16 nonzero=1479 hash=681E681B$'){
            $out.Title=$true;$out.Phase=[Math]::Max($out.Phase,6L)
        }elseif($line -match '^\[level\] Original level request: 1 Seal the Mines entry=1$'){
            $out.Phase=[Math]::Max($out.Phase,8L)
        }
    }
    return [PSCustomObject]$out
}
function Test-OriginalCampaignProgress($Before,$After) {
    if($After.Phase -gt $Before.Phase -or $After.Iso -gt $Before.Iso -or
       $After.Asset -gt $Before.Asset -or $After.Dvd-$Before.Dvd -ge 65536){
        return $true
    }
    # Once the actual 3D title has rendered, the screen-gated controller
    # script independently checks meaningful screen transitions/bounds.
    return ($After.Title -and $After.Fifo -gt $Before.Fifo -and $After.Vi -gt $Before.Vi)
}
# The host only diagnoses a missing proof according to actual guest VI
# movement. It never uses an acceptance/capture poll to close the process.
function Get-OriginalQaInput([string[]]$Rows,[int]$Sequence,[long]$SubmittedVi) {
    $out=[ordered]@{Phase='queue';BaseVi=$SubmittedVi;Vi=$SubmittedVi;Fifo=0L;Mask='';
                  Queue='';Sample='';Press='';Neutral='';Release='';Failure='';Exceeded=$false}
    foreach($line in $Rows){
        if($line -match '^guest progress DVD bytes=\d+ FIFO bytes=(\d+) VI retraces=(\d+)'){
            $out.Fifo=[long]$Matches[1];$out.Vi=[long]$Matches[2]
        }elseif($line -match "^\[qa-pad-queued\] seq=$Sequence VI=(\d+) slot=\d+/\d+ mask=([0-9A-F]{4})$"){
            $out.Queue=$line;$out.BaseVi=[long]$Matches[1];$out.Mask=$Matches[2]
        }elseif($line -match "^QA PAD seq=$Sequence VI=(\d+)\.\.\d+ mask=([0-9A-F]{4}) .* fresh=1 "){
            if($out.Queue -and $out.Mask -ceq $Matches[2]){$out.Sample=$line;$out.BaseVi=[long]$Matches[1]}
        }elseif($line -match "^\[qa-pad-consumed\] seq=$Sequence VI=(\d+) count=\d+ slot=0 release=0 raw=([0-9A-F]{4}) "){
            if($out.Sample -and $out.Mask -ceq $Matches[2]){$out.Press=$line;$out.PressVi=[long]$Matches[1]}
        }elseif($line -match "^\[qa-pad-neutral-written\] seq=$Sequence VI=(\d+) slot=0$"){
            if($out.Sample){$out.Neutral=$line;$out.NeutralVi=[long]$Matches[1]}
        }elseif($line -match "^QA PAD released seq=$Sequence VI=\d+$"){
            if($out.Press -and $out.Neutral){$out.Release=$line}
        }elseif($line -match "^\[qa-pad-failed\] seq=$Sequence "){
            $out.Failure=$line
        }
    }
    if($out.Release){$out.Phase='released'}
    elseif($out.Press){
        if($out.Neutral){$out.Phase='neutral-consumer';$out.BaseVi=$out.NeutralVi}
        else{$out.Phase='neutral-sample';$out.BaseVi=$out.PressVi}
    }elseif($out.Sample){$out.Phase='press-consumer'}
    elseif($out.Queue){$out.Phase='press-sample'}
    # +24 VI after the native 180 gives the next guest log heartbeat time
    # to publish the authoritative witness/failure. An older heartbeat
    # before the phase is not negative time or a huge wrapped forward jump.
    $elapsed=(4294967296L+$out.Vi-$out.BaseVi)%4294967296L
    $out.Exceeded=$out.Phase -ne 'released' -and $elapsed -lt 2147483648L -and $elapsed -ge 204L
    return [PSCustomObject]$out
}
function Get-OriginalQaCapture([int]$RequestedId,[int]$AckId,[string]$AckStatus) {
    if($RequestedId -ne $AckId -or [string]::IsNullOrWhiteSpace($AckStatus)){return 'pending'}
    if($AckStatus.Trim() -ceq 'captured'){return 'captured'}
    return 'unavailable'
}
