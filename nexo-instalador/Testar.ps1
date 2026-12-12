#requires -Version 5.1
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Installer,
    [Parameter(Mandatory)][string]$Launcher,
    [Parameter(Mandatory)][string]$Game,
    [Parameter(Mandatory)][string]$NvidiaFull,
    [Parameter(Mandatory)][string]$AmdFull,
    [Parameter(Mandatory)][string]$Receipt,
    [switch]$Network
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2
$setup=(Get-Item -LiteralPath $Installer).FullName
$gamePath=(Get-Item -LiteralPath $Game).FullName
$receiptPath=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Receipt)
if(Test-Path -LiteralPath $receiptPath){throw 'Escolha um recibo novo.'}
$lab=Join-Path ([IO.Path]::GetTempPath()) ('nexo15-installer-test-'+[guid]::NewGuid().ToString('N'))
$null=[IO.Directory]::CreateDirectory($lab)
$checks=New-Object 'System.Collections.Generic.List[Object]'
$session=[ordered]@{utc=[datetime]::UtcNow.ToString('o');installer=(Get-FileHash -LiteralPath $setup).Hash;launcher=(Get-FileHash -LiteralPath $Launcher).Hash;game_path=$gamePath;network_test=[bool]$Network;results=$checks;passed=$false}
$envInfo=Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion
$session.Add('adapters',@($envInfo))
function Check([string]$name,[bool]$good,[object]$data) {
    $checks.Add([ordered]@{test=$name;passed=$good;evidence=$data})
    if(!$good){throw "Controle falhou: $name"}
}
function RunSetup([string[]]$Argv){
    $psi=[Diagnostics.ProcessStartInfo]::new()
    $psi.UseShellExecute=$false
    $psi.FileName=$setup
    $psi.RedirectStandardError=$true
    $psi.RedirectStandardOutput=$true
    $psi.StandardOutputEncoding=[Text.Encoding]::UTF8
    $psi.StandardErrorEncoding=[Text.Encoding]::UTF8
    $quoted=foreach($value in $Argv){
        if($value.Contains('"') -or $value.EndsWith('\')) {throw "Argumento inadequado no controle."}
        '"'+$value+'"'
    }
    $psi.Arguments=($quoted -join ' ')
    $p=[Diagnostics.Process]::Start($psi)
    try {
        $out=$p.StandardOutput.ReadToEndAsync()
        $err=$p.StandardError.ReadToEndAsync()
        if(!$p.WaitForExit(180000)){throw "O instalador do controle excedeu 180 s. PID $($p.Id)"}
        return [pscustomobject]@{exit=$p.ExitCode;stdout=$out.Result.Trim();stderr=$err.Result.Trim()}
    }finally{$p.Dispose()}
}
$amdHash='31DC46A7A7C46732B7B8BCA0A7E2EFE91008FC9C763ECA566B15E85564D41E4B'
$nvidiaHash='486050EC3B81A4688138F298DB549116249FFE67E558EEB55B51638903C4115C'
try{
    foreach($channel in @('AMD','NVIDIA')){
        $zip=if($channel -eq 'AMD'){$AmdFull}else{$NvidiaFull}
        $dest=Join-Path $lab ("Instalação "+$channel)
        $argv=@('--install','--game',$gamePath,'--dest',$dest,'--channel','auto','--zip',(Get-Item -LiteralPath $zip).FullName)
        $run=RunSetup $argv
        Check "FULL-$channel" ($run.exit -eq 0) $run
        $engine=(Get-FileHash -LiteralPath (Join-Path $dest 'Larp\bin\larp.exe')).Hash
        $want=if($channel -eq 'AMD'){$amdHash}else{$nvidiaHash}
        Check "motor-$channel" ($engine -eq $want) $engine
        $launcherInstalled=(Get-FileHash -LiteralPath (Join-Path $dest 'NEXO.exe')).Hash
        Check "menu-$channel" ($launcherInstalled -eq $session.launcher) $launcherInstalled
        $ini=Get-Content -LiteralPath (Join-Path $dest 'nexo-portable.ini')
        $raw=[IO.File]::ReadAllBytes((Join-Path $dest 'nexo-portable.ini'))
        $isValidIni=($raw[0] -eq 255 -and $raw[1] -eq 254 -and $ini -contains 'Version=1.5' -and $ini -contains "Channel=$channel" -and $ini -contains 'Console=series-s' -and $ini -contains "GameDir=$gamePath" -and $ini -contains "EngineSHA256=$want" -and $ini -match '^TitleId=[0-9A-F]{8}$')
        Check "contrato-$channel" ([bool]$isValidIni) ($ini -join ' / ')
        foreach($sub in @('Data','Cache','Sessions')){if(!(Test-Path -LiteralPath (Join-Path $dest ("Dados\"+$sub)) -PathType Container)){throw "Subpasta privada ausente: $sub"}}
        Check "dados-privados-$channel" ($null -eq (Get-ChildItem -LiteralPath (Join-Path $dest 'Dados') -File -Recurse -Force | Select-Object -First 1)) 'Dados/Data, Cache e Sessions vazias ao instalar.'
        $saved=Join-Path $dest 'Dados\Data\teste-preservacao'
        [IO.File]::WriteAllText($saved,[guid]::NewGuid().ToString())
        $before=(Get-FileHash -LiteralPath $saved).Hash
        $retry=RunSetup $argv
        Check "reinstalacao-preserva-$channel" ($retry.exit -ne 0 -and $before -eq (Get-FileHash -LiteralPath $saved).Hash) $retry
    }
    $older=Join-Path $lab 'Minha instalação portátil anterior'
    $null=[IO.Directory]::CreateDirectory((Join-Path $older 'Dados\Cache'))
    $manifest=Join-Path $older 'nexo-portable.ini'
    [IO.File]::WriteAllText($manifest,"[Portable]`r`nVersion=1.4`r`n",[Text.Encoding]::Unicode)
    $manifestHash=(Get-FileHash -LiteralPath $manifest).Hash
    $cacheFile=Join-Path $older 'Dados\Cache\preservar.bin'
    [IO.File]::WriteAllBytes($cacheFile,[byte[]](1..32))
    $cacheHash=(Get-FileHash -LiteralPath $cacheFile).Hash
    $newBranch=Join-Path $older 'Dados\Cache\Nova pasta'
    $nested=RunSetup @('--install','--game',$gamePath,'--dest',(Join-Path $newBranch 'Menu'),'--zip',$AmdFull)
    $preserved=(!(Test-Path -LiteralPath $newBranch) -and (Get-FileHash -LiteralPath $manifest).Hash -eq $manifestHash -and (Get-FileHash -LiteralPath $cacheFile).Hash -eq $cacheHash)
    Check 'subpasta-portable-1.4-personalizada' ($nested.exit -ne 0 -and $nested.stderr -match 'instalação portátil existente' -and $preserved) $nested
    $bad=Join-Path $lab 'incorreto.zip'
    [IO.File]::WriteAllBytes($bad,[byte[]](1..8))
    $failedTarget=Join-Path $lab 'destino-rejeitado'
    $base=@('--install','--game',$gamePath,'--dest',$failedTarget,'--zip')
    $badZip=RunSetup ($base+@($bad))
    Check 'zip-invalido' ($badZip.exit -ne 0 -and !(Test-Path -LiteralPath $failedTarget)) $badZip
    $wrongChannel=RunSetup ($base+@($AmdFull,'--channel','NVIDIA'))
    Check 'canal-divergente' ($wrongChannel.exit -ne 0 -and !(Test-Path -LiteralPath $failedTarget)) $wrongChannel
    $noGame=RunSetup @('--install','--game',$lab,'--dest',(Join-Path ([IO.Path]::GetDirectoryName($lab)) ([IO.Path]::GetFileName($lab)+'-unused')),'--zip',$AmdFull)
    Check 'titulo-ausente' ($noGame.exit -ne 0 -and $noGame.stderr -match 'rpf') $noGame
    $protected=RunSetup @('--install','--game',$gamePath,'--dest',(Join-Path $gamePath 'separacao-do-jogo'),'--zip',$AmdFull)
    Check 'protecao-do-titulo' ($protected.exit -ne 0 -and $protected.stderr -match 'separado') $protected
    $aliasDir=Join-Path $lab 'atalho-titulo'
    $null=New-Item -ItemType Junction -Path $aliasDir -Target $gamePath
    try {
        $aliasCheck=RunSetup @('--install','--game',$aliasDir,'--dest',(Join-Path $gamePath 'separacao-do-jogo'),'--zip',$AmdFull)
        Check 'titulo-por-juncao' ($aliasCheck.exit -ne 0 -and $aliasCheck.stderr -match 'fisicamente separado') $aliasCheck
    } finally {
        [IO.Directory]::Delete($aliasDir,$false)
    }
    $both=RunSetup ($base+@($AmdFull,'--download'))
    Check 'selecao-ambigua' ($both.exit -ne 0 -and !(Test-Path -LiteralPath $failedTarget)) $both
    if($Network){
        $online=Join-Path $lab 'Completo online'
        $download=RunSetup @('--install','--game',$gamePath,'--dest',$online,'--download','--channel','NVIDIA')
        Check 'download-oficial' ($download.exit -eq 0) $download
        Check 'motor-do-download' ((Get-FileHash -LiteralPath (Join-Path $online 'Larp\bin\larp.exe')).Hash -eq $nvidiaHash) $nvidiaHash
    }
    Check 'limpeza-staging' ($null -eq (Get-ChildItem -LiteralPath $lab -Directory -Force -Filter '.nexo15-*' | Select-Object -First 1)) 'Nenhuma pasta de extração abandonada após rejeições.'
    $session.passed=$true
} finally {
    $stream=[IO.File]::Open($receiptPath,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try{$encoded=[Text.Encoding]::UTF8.GetBytes(($session | ConvertTo-Json -Depth 7));$stream.Write($encoded,0,$encoded.Length)}finally{$stream.Dispose()}
    if($session.passed){
        $resolved=[IO.Path]::GetFullPath($lab)
        $tempPrefix=[IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd('\')+'\'
        if($resolved.StartsWith($tempPrefix,[StringComparison]::OrdinalIgnoreCase) -and [IO.Path]::GetFileName($resolved) -match '^nexo15-installer-test-[0-9a-f]{32}$'){
            Remove-Item -LiteralPath $resolved -Recurse -Force
        }
    }else{Write-Warning "Cópias do teste preservadas em $lab."}
}
Write-Output "$($checks.Count) controles aprovados. $receiptPath"
