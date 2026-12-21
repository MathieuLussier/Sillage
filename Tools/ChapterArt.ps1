# Installer ou relire uniquement les ressources d'une sélection, depuis un export Blender neuf.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Take,
    [Parameter(Mandatory)][ValidatePattern('^arc[BCMDF][a-zA-Z0-9]{2,19}$')][string[]]$Models,
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Export,
    [switch]$Preview,[switch]$VerifyOnly
)
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$true
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
if($PSVersionTable.PSVersion.Major -lt 7 -or $env:SILLAGE_QA_LOCAL -ne '1'){throw 'PowerShell 7 et SILLAGE_QA_LOCAL=1 requis.'}
if(!$Models.Count -or ($Models|Sort-Object -Unique).Count -ne $Models.Count){throw 'Vérifier les identifiants.'}
if(!$VerifyOnly -and !$Export){throw 'Préciser le dossier exporté.'}
if($VerifyOnly -and $Export){throw 'Pas de copie pendant la relecture.'}
$stage=New-Item -ItemType Directory -Path "Local/Phase6/Plastique/$Take"
$engine='F:/UE/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
function Invoke-ArcBake([string]$Mode,[string[]]$Set){
    if(!$Set.Count){return}
    $log=Join-Path $stage "$Mode.log"
    [string[]]$cli=@()
    if($Preview){$cli+=@('-ArcPreview')}
    if($Preview -and ($cli.Length -ne 1 -or $cli[0] -cne '-ArcPreview')){throw 'Vérifier le montage.'}
    & $engine "$PWD/Sillage.uproject" @cli -run=SkyBake "-$Mode" "-ArcList=$($Set -join '+')" -SkyTest -unattended -nop4 -NullRHI -nosound -stdout -NoSplash "-UserDir=$stage" *> $log
}
function Get-ArcSha([string]$Path){
    if(Test-Path -LiteralPath $Path){return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLowerInvariant()}
    return ''
}
function Save-ArcPrior([string]$Path){
    if(Test-Path -LiteralPath $Path){
        $backup=Join-Path $stage "Avant/$Path"
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $backup)|Out-Null
        Copy-Item -LiteralPath $Path -Destination $backup
        if((Get-ArcSha $Path) -ne (Get-ArcSha $backup)){throw "Copie de sécurité incomplète $Path"}
    }
}
$base=if($Preview){'Local/Phase6/Plastique/Prive/'}else{''}
if($Preview){New-Item -ItemType Directory -Force -Path "${base}Content/Fleet"|Out-Null}
$plans=@()
$requests=@()
$record="${base}Art/Phase6/Recus"
foreach($id in $Models){
    $paths=@("Art/Rigs/$id.tri")
    if($id -match '^arc[BCM]'){$paths+=@("Content/Motions/$id.pose","Content/Motions/$id.sole")}
    $asset="${base}Content/Fleet/P_$id.uasset"
    $receipt="$record/$id.json"
    $prior=$null
    if(Test-Path -LiteralPath $receipt){$prior=Get-Content -Raw -LiteralPath $receipt|ConvertFrom-Json -AsHashtable}
    $oldHash=Get-ArcSha $asset
    if($prior -and $oldHash -ne $prior.result){throw "Vérifier la provenance de $asset"}
    if(!$prior -and $oldHash){throw "Conserver la ressource sans reçu $asset"}
    $manifest=if($VerifyOnly){$prior}else{Get-Content -Raw -LiteralPath "Local/Phase6/Plastique/$Export/$id.json"|ConvertFrom-Json -AsHashtable}
    if(!$manifest -or $manifest.code -cne $id -or $manifest.exports.Count -ne $paths.Count){throw "Inventaire $id"}
    if($manifest.source -like 'Local/Phase6/Plastique/F*/G*'){
        $manifest.source=$manifest.source -replace '^Local/Phase6/Plastique/F[0-9]+/','docs/art/Phase6/Volumes1/'
    }
    if($manifest.source -like 'Local/Phase6/Plastique/J*/D*'){
        $manifest.source=$manifest.source -replace '^Local/Phase6/Plastique/J[0-9]+/','docs/art/Phase6/Lieux1/'
    }
    if(!$manifest.source -or (Get-ArcSha $manifest.source) -ne $manifest.sha256){throw "Scène non vérifiée $id"}
    if(!$Preview -and $manifest.source -notlike 'docs/art/Phase6/*'){throw "Source non conservée $id"}
    foreach($path in $paths){
        $destination=$base+$path.Replace('Art/Rigs/','Art/Phase6/Rigs/')
        $source=if($VerifyOnly){$destination}else{"Local/Phase6/Plastique/$Export/$path"}
        $value=Get-ArcSha $source
        if(!$value -or $value -cne $manifest.exports[$path]){throw "Source différente du manifeste $path"}
        $was=Get-ArcSha $destination
        # Un processus interrompu avant la création du paquet a pu laisser
        # la copie privée exacte déjà en place. Ne jamais la réécrire.
        if($Preview -and !$prior -and !$oldHash -and $was -ceq $value){continue}
        if($was -and (!$prior -or $was -ne $prior.exports[$path])){throw "Préserver les changements sur $destination"}
        if($value -ne $was){
            if($VerifyOnly){throw "Réinstaller $destination"}
            $plans+=@{src=$source;dst=$destination;sha=$value;prior=$was}
        }
    }
    if(!$oldHash -or !$prior -or $prior.exports[$paths[0]] -ne $manifest.exports[$paths[0]]){
        if($VerifyOnly){throw "Ressource sans reçu $asset"}
        $requests+=$id
    }
    $manifest.result=$oldHash
    $manifest|ConvertTo-Json -Depth 15|Set-Content -LiteralPath "$stage/$id.json" -Encoding utf8NoBOM
}
$requests|Set-Content -LiteralPath "$stage/Cibles.txt" -Encoding utf8NoBOM
foreach($item in $plans){
    if((Get-ArcSha $item.dst) -ne $item.prior){throw "Changement concurrent $($item.dst)"}
    Save-ArcPrior $item.dst
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $item.dst)|Out-Null
    Copy-Item -LiteralPath $item.src -Destination $item.dst
    if((Get-ArcSha $item.dst) -ne $item.sha){throw "Copie incorrecte $($item.dst)"}
}
foreach($id in $requests){Save-ArcPrior "${base}Content/Fleet/P_$id.uasset"}
if($requests.Count){Invoke-ArcBake 'ArcOnly' $requests}
Invoke-ArcBake 'ArcCheck' $Models
$checks=Get-Content -LiteralPath "$stage/ArcCheck.log"
foreach($id in $Models){
    $check=@($checks|Where-Object {$_ -match "MotionCheck P_$id corners=[1-9][0-9]* uvChannels=7 maxError=0[.]0+"})
    $hash=Get-ArcSha "${base}Content/Fleet/P_$id.uasset"
    if($check.Count -ne 1 -or !$hash){throw "Relecture $id"}
    $check
    if(!$VerifyOnly){
        $entry=Get-Content -Raw -LiteralPath "$stage/$id.json"|ConvertFrom-Json -AsHashtable
        if($id -notin $requests -and $hash -ne $entry.result){throw "Ressource voisine modifiée $id"}
        $entry.result=$hash
        $entry.preview=[bool]$Preview
        Save-ArcPrior "$record/$id.json"
        New-Item -ItemType Directory -Force -Path $record|Out-Null
        $entry|ConvertTo-Json -Depth 15|Set-Content -LiteralPath "$record/$id.json" -Encoding utf8NoBOM
    }
}
Write-Output "Cuits $($requests.Count) · Relus $($Models.Count) · $stage"
