param(
    [string]$Root='Livraison\ActI-Alpha5-2\Windows',
    [ValidateSet('Solo','Duo','Four','Directory','Pair','All')][string]$Mode='Solo',
    [ValidateSet('en','fr')][string]$Lang='en'
)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
$windows=(Resolve-Path -LiteralPath $Root).Path
if(!(Test-Path -LiteralPath "$windows\Sillage.exe")){throw 'Lanceur absent'}
if($Mode -in 'Solo','All'){
    $log="$env:LOCALAPPDATA\Sillage\Saved\BancEssai\ActTour\run.log"
    $before=if(Test-Path -LiteralPath $log){@(Get-Content -LiteralPath $log).Count}else{0}
    $params="-SkyTest -ActTour -SkyLang=$Lang -windowed -ForceRes -ResX=1280 -ResY=720 -RenderOffscreen -nosound -nosplash -unattended -corelimit=3"
    $game=Start-Process -FilePath "$windows\Sillage.exe" -ArgumentList $params -WorkingDirectory $windows -PassThru -WindowStyle Hidden
    if(!$game.WaitForExit(120000)){throw "ActTour timeout, PID $($game.Id)"}
    $rows=Get-Content -LiteralPath $log|Select-Object -Skip $before
    $rows
    if($game.ExitCode -or !($rows -match '^DONE .*failed=0') -or ($rows -match '^FAIL ') -or
       !($rows -match '^PASS Act I sealed') -or !($rows -match '^PASS Act I isolated')){throw 'Solo ActTour failed'}
}
# All stays local. Directory and Pair use Epic with a unique QA bucket.
foreach($stage in 'Duo','Four','Directory','Pair'){
    if($Mode -eq $stage -or ($Mode -eq 'All' -and $stage -in 'Duo','Four')){
        $test=@{Duo='2';Four='4';Directory='Directory';Pair='Pair'}[$stage]
        & "$PSScriptRoot\Coop.ps1" -Root $windows -Mode $test
    }
}
