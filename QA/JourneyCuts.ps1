# Reprise de la dernière sauvegarde précédant le dépôt, ou de l’entrée
# sur la carte. Chaque copie reçoit son propre UserDir, à usage unique.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Root,
    [Parameter(Mandatory)][ValidatePattern('^A01-[a-zA-Z0-9_-]+$')][string]$Source,
    [Parameter(Mandatory)][ValidatePattern('^A01-Cut[a-zA-Z0-9_-]+$')][string]$Series,
    [Parameter(Mandatory)][ValidateSet('before','after','entry','pending','halt')][string]$Point,
    [Parameter(Mandatory)][ValidateRange(1,4)][int[]]$Act
)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
if($PSVersionTable.PSVersion.Major -lt 7 -or $env:SILLAGE_QA_LOCAL -ne '1'){throw 'Profil isolé et PowerShell 7 requis.'}
$base=(Resolve-Path -LiteralPath $Root).Path
$editor6=$base -eq $PWD.Path
if(!$editor6){
    python -B Astra/astra.py paquet $base
    if($LASTEXITCODE){throw 'Vérifier le lanceur avant toute copie.'}
}
$study6=Get-Content -Raw -LiteralPath "Local/Phase6/Journey/$Source/Etapes/Build.json"|ConvertFrom-Json
if($editor6 -ne $study6.editor){throw 'Reprendre sur la même révision et dans le même environnement.'}
if(!$editor6){
    $initial6=Get-ChildItem -LiteralPath "Local/Phase6/Journey/$Source" -Filter 'Windows-*.json'|Sort-Object Name|Select-Object -First 1
    if(!$initial6){throw 'Paquet source non vérifié.'}
    python -B QA/ChapterPackage.py $base --compare $initial6.FullName
    if($LASTEXITCODE){throw 'Paquet différent de la partie observée.'}
}
if($Point -eq 'entry' -and $Act -contains 1){throw 'La première carte est celle du lancement.'}
if($Point -eq 'halt' -and $Act -contains 4){throw 'Aucune halte après le IV.'}
foreach($chapter in $Act){
    $case="$Series-$Point$chapter"
    python -B QA/JourneyCuts.py prepare $Source $case $Point $chapter
    if($LASTEXITCODE){throw "Préparation interrompue, acte $chapter"}
    $spec=Get-Content -LiteralPath "Local/Phase6/Journey/$case/Avant.json" -Raw|ConvertFrom-Json
    $endAct=if($Point -eq 'halt'){$chapter+1}else{$chapter}
    $until=if($endAct -eq 4){0}else{$endAct}
    # En repartant de la halte payée, confirmer puis rejoindre le prochain dépôt.
    ./QA/Journey.ps1 -Root $base -Editor:$editor6 -Quick:$editor6 -Resume -KeepKit -Seed $spec.seed -ChapterStage $spec.stage -Case $case -UntilStop $until
    python -B QA/JourneyCuts.py check $Source $case $Point $chapter
    if($LASTEXITCODE){throw "Reprise non vérifiée, acte $chapter"}
}
