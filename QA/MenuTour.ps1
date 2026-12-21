# Windowed offscreen menu review. No user profile, clipboard read or advertisement.
param(
    [string]$Root='Livraison\ActI-Alpha25\Windows',
    [switch]$Editor,
    [ValidateSet('fr','en')][string]$Lang='fr',
    [ValidateSet('Review','HD','Wide','UHD')][string]$Size='Review'
)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
$windows=(Resolve-Path -LiteralPath $Root).Path
$w,$h=switch($Size){'HD'{1280,720}'Wide'{2560,1080}'UHD'{3840,2160}default{1600,900}}
$profile=(New-Item -ItemType Directory -Path ("Local/MenuTour/"+[guid]::NewGuid().ToString("N")) -Force).FullName
$folder=Join-Path $profile 'Saved/BancEssai'
"Review: $folder"
$flags="-SkyTest -MenuTour -SkyLang=$Lang -windowed -ForceRes -ResX=$w -ResY=$h -RenderOffscreen -nosound -nosplash -unattended -corelimit=3"
$launcher="$windows\Sillage.exe"
$expected=(Get-Content Config/DefaultGame.ini|Where-Object {$_ -match '^ProjectVersion='}) -replace '^ProjectVersion=',''
if($Editor){
    . "$PSScriptRoot/EditorStudy.ps1"
    $study=New-SillageEditorStudy -ProjectRoot $windows -Study "MenuTour-$Lang-$Size" -ProfileRoot $profile
    $launcher=$study.Launcher
    $engineLog=Join-Path $profile 'UE.log'
    $flags=$study.Prefix+$flags+' -abslog="'+$engineLog+'"'
}elseif(!$expected -or (Get-Item -LiteralPath $launcher).VersionInfo.ProductVersion -ne $expected){throw 'Version du lanceur'}
$proc=Start-Process -FilePath $launcher -WorkingDirectory $windows -ArgumentList ($flags+' -UserDir="'+$profile+'"') -PassThru -WindowStyle Hidden
if($Editor){Wait-SillageEditorStartup $proc $engineLog}
if(!$proc.WaitForExit(180000)){throw "MenuTour timeout $($proc.Id)"}
if($Editor){Assert-SillageEditorStudy $study}
$rows=Get-Content -LiteralPath "$folder/run.log"
$rows
if($proc.ExitCode -or ($rows -match '^FAIL ') -or !($rows -match '^DONE .*failed=0')){throw 'MenuTour failed'}
foreach($check in 'Pause inherits home settings','Home inherits pause settings','Lobby ready','Seat filter','Binding applied','Worn boots select their type and exact copy','Empty slot still filters alternatives','One batch credit on disk and protected pieces intact','Rarity selects free boots on page two without credit','Closing rarity selector keeps batch'){
    if("PASS $check" -notin $rows){throw "Missing $check"}
}
$shots='solo','settings','modes','display','pause','host','full','join','filtered','empty','armory','forge','merchant','vault','large','boots','salvage','salvage-rarity'
foreach($name in $shots){
    $file=[System.Drawing.Bitmap]::new("$folder/$name.png")
    try{if($file.Width -ne $w -or $file.Height -ne $h){throw "Bad size for $name"}}
    finally{$file.Dispose()}
}
"PASS $($shots.Count) captures at $w x $h ($Lang). Inspect visually before delivery."
