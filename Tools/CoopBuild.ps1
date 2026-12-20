param(
    [string]$UE='C:\Program Files\Epic Games\UE_5.9',
    [string]$Output='Local\Act20202',
    [switch]$ArchiveOnly,
    [switch]$Peer2PeerConfirmed
)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
if(!$Peer2PeerConfirmed){throw 'Confirmer la politique publique Peer2Peer du client du jeu avec -Peer2PeerConfirmed.'}
$config=Get-Content -LiteralPath Local\EOS.ini
foreach($key in 'ProductId','SandboxId','DeploymentId','ClientId','ClientSecret'){
    if(@($config -cmatch "^$key=\S+$").Count -ne 1){throw "Champ $key absent ou dupliqué"}
}
if(@($config -cnotmatch '^(\[Sillage\]|(ProductId|SandboxId|DeploymentId|ClientId|ClientSecret)=\S+|\s*)$').Count){throw 'Configuration Epic inattendue'}
if(!$ArchiveOnly){
    foreach($task in 'Editor','Package'){
        & pwsh -NoProfile -File Tools\Build.ps1 -Step $task -Output $Output -UE $UE
        if($LASTEXITCODE){throw "Échec Unreal $task"}
    }
}
$win=(Resolve-Path -LiteralPath "$Output\Windows").Path
$bin="$win\Sillage\Binaries\Win64"
if(!(Test-Path -LiteralPath "$bin\Sillage-Win64-Shipping.exe")){throw 'Build Shipping introuvable'}
if(!(Get-ChildItem $win -Filter EOSSDK-Win64-Shipping.dll -Recurse)){throw 'DLL Epic absente'}
Copy-Item -LiteralPath Local\EOS.ini -Destination "$bin\SillageEOS.ini"
Copy-Item -LiteralPath Tools\COOP.txt,Tools\LIRE-MOI.txt -Destination $win
if(Get-ChildItem $win -File -Recurse | Where-Object {$_.Extension -in '.sav','.log','.pdb' -or $_.Name -in 'Room.txt','Peer.txt','Name.txt'}){throw 'Données privées ou débogage dans le staging'}
$version=((Get-Content Config\DefaultGame.ini | Where-Object {$_ -match '^ProjectVersion='}) -split '=')[1]
& "$PSScriptRoot\Portable.ps1" -Windows $win -Version $version
