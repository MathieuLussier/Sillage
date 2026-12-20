param(
    [Parameter(Mandatory)][string]$Root,
    [Parameter(Mandatory)][string]$Folder,
    [ValidateRange(0,53)][int[]]$Case=(0..53),
    [ValidateSet('en','fr')][string]$Lang='en',
    [switch]$Editor,[switch]$SkinTrace,[switch]$WeaponOpening,
    [hashtable]$Clips=@{}
)
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$true
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
$env:SILLAGE_QA_LOCAL='1'
$windows=(Resolve-Path -LiteralPath $Root).Path
$exe="$windows\Sillage.exe"
$release=(Get-Item -LiteralPath $exe).VersionInfo.ProductVersion
$version=(Get-Content -LiteralPath 'Config/DefaultGame.ini'|Where-Object {$_ -match '^ProjectVersion='}) -replace '^ProjectVersion=',''
if(!$version -or $version -ne $release){throw "Lanceur $release, version attendue $version"}
$folderPath=(Resolve-Path -LiteralPath $Folder).Path
if(!$folderPath.StartsWith((Resolve-Path -LiteralPath 'Local').Path+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Use a fresh recording directory under Local'}
$prefix=''
if($Editor){
    $windows=$PWD.Path
    $exe='F:\UE\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    $prefix='"'+$windows+'\Sillage.uproject" -game '
}
if($WeaponOpening -and !$SkinTrace){throw 'Use -SkinTrace for the weapon opening'}
$bind=$SkinTrace -and !$Editor
if($bind){
    $stamp=python -X utf8 -B QA/MotionEvidence.py $windows --build-id
    if($stamp -notmatch '^[a-f0-9]{64}$'){throw 'Missing build identity'}
}
foreach($index in $Case){
    $work=Join-Path $folderPath ('{0:D2}' -f $index)
    $profile="$work\Saved\BancEssai\InputProof"
    if(Test-Path -LiteralPath $profile){throw "Directory already in use $profile"}
    if(!(Test-Path -LiteralPath "$work\Expected.txt") -or !(Test-Path -LiteralPath "$work\Input.tsv") -or !(Test-Path -LiteralPath "$work\Offers.tsv")){throw "Missing controls $work"}
    $null=New-Item -ItemType Directory -Path $profile
    Copy-Item -LiteralPath "$work\Input.tsv" -Destination $profile
    $flags=$prefix+'-UserDir="'+$work+'" -SkyTest -InputProof -SkyLang='+$Lang+' -windowed -ForceRes -ResX=1280 -ResY=720 -RenderOffscreen -nosound -nosplash -unattended -corelimit=3'
    if($SkinTrace){$flags+=' -InputSkin'}
    if($WeaponOpening -and $index%6 -eq 5){$flags+=' -WeaponOpening'}
    $captureSteps=@()
    if($Clips.ContainsKey($index)){
        $captureSteps=@($Clips[$index]|ForEach-Object {[int]$_})
        if(!$captureSteps.Count -or $captureSteps.Count -gt 6 -or @($captureSteps|Where-Object {$_ -lt 37 -or $_ -gt 57576}).Count){
            throw "Expected up to six simulation steps in [37,57576]"
        }
        $flags+=' -InputClips='+($captureSteps -join '-')
    }
    "START $index $release $Lang $exe $work"
    $game=Start-Process -FilePath $exe -WorkingDirectory $windows -ArgumentList $flags -PassThru -WindowStyle Hidden
    if(!$game.WaitForExit(1200000)){throw "Replay timeout PID $($game.Id)"}
    $log=Get-Content -LiteralPath "$profile\run.log"
    $log | Where-Object {$_ -match '^(MARCH|PALETTE|DISPLAYS|ARRIVAL|TABLEAU|CONTACT|COVERED|SAMPLE|POSE|DONE|DIVERGENCE|FAIL)'}
    if($game.ExitCode){throw "Replay process failed $index"}
    if($SkinTrace){
        $skin=Get-Item -LiteralPath (Join-Path $profile 'hero.skin')
        if(!($log -match '^PALETTE ') -or $skin.Length -lt 1024){throw "Missing hero poses $index"}
    }
    if($WeaponOpening -and $index%6 -eq 5){
        if(@(Get-ChildItem -LiteralPath $profile -Filter 'inspect-*.png' -File).Count -lt 179){
            throw "Incomplete weapon capture $index"
        }
    }
    foreach($focus in $captureSteps){
        for($step=$focus-36;$step -lt $focus+24;$step++){
            $name='inspect-{0:D5}.png' -f $step
            if((Get-Item -LiteralPath (Join-Path $profile $name)).Length -lt 8000){
                throw "Missing observation $index/$step"
            }
        }
    }
    python -X utf8 -B QA/OmegaReplay.py $folderPath --tableau --indices $index
}
if($bind){
    python -X utf8 -B QA/MotionEvidence.py $windows --replays $folderPath --stamp $stamp --indices @Case
}
