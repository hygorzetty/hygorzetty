#requires -Version 5.1
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Launcher,
    [Parameter(Mandatory=$true)][string]$Output,
    [string]$License
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2
if(!$License){$License=Join-Path $PSScriptRoot 'LICENSE'}
$launcherPath=(Get-Item -LiteralPath $Launcher).FullName
$licensePath=(Get-Item -LiteralPath $License).FullName
$outputPath=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
if(Test-Path -LiteralPath $outputPath){throw "O arquivo de saída já existe: $outputPath"}
$destDir=[IO.Path]::GetDirectoryName($outputPath)
$null=[IO.Directory]::CreateDirectory($destDir)
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if(!(Test-Path -LiteralPath $csc -PathType Leaf)){throw 'Compilador .NET Framework 4.x x64 ausente.'}
$prefix=[IO.Path]::GetFullPath([IO.Path]::GetTempPath())
$temp=[IO.Path]::Combine($prefix,'nexo15-build-'+[guid]::NewGuid().ToString('N'))
$null=[IO.Directory]::CreateDirectory($temp)
try {
    Copy-Item -LiteralPath $launcherPath -Destination (Join-Path $temp 'launcher.bin')
    Copy-Item -LiteralPath $licensePath -Destination (Join-Path $temp 'license.txt')
    $hash=(Get-FileHash -LiteralPath (Join-Path $temp 'launcher.bin')).Hash
    $pin='internal static class BuildPins { internal const string Launcher="'+$hash+'"; }'
    [IO.File]::WriteAllText((Join-Path $temp 'buildpins.cs'),$pin)
    Push-Location -LiteralPath $temp
    try {
        $refs=@('/r:System.Core.dll','/r:System.Xml.dll','/r:System.IO.Compression.dll','/r:System.Windows.Forms.dll','/r:System.Drawing.dll','/r:System.Management.dll')
        & $csc /nologo /optimize+ /platform:x64 /target:winexe /codepage:65001 /warnaserror+ /out:setup.exe "/win32manifest:$(Join-Path $PSScriptRoot 'app.manifest')" @refs /resource:launcher.bin,NEXO.exe /resource:license.txt,COPYING-NEXO.txt buildpins.cs (Join-Path $PSScriptRoot 'Install.cs') (Join-Path $PSScriptRoot 'SetupUI.cs')
        if($LASTEXITCODE -ne 0){throw "csc.exe saiu com código $LASTEXITCODE."}
    } finally {Pop-Location}
    [IO.File]::Copy((Join-Path $temp 'setup.exe'),$outputPath,$false)
    [pscustomobject]@{installer=$outputPath;sha256=(Get-FileHash -LiteralPath $outputPath).Hash;launcher_sha256=$hash;compiler=(Get-Item -LiteralPath $csc).VersionInfo.FileVersion}
} finally {
    $resolved=[IO.Path]::GetFullPath($temp)
    if($resolved.StartsWith((Join-Path $prefix 'nexo15-build-'),[StringComparison]::OrdinalIgnoreCase) -and ([IO.Path]::GetFileName($resolved) -match '^nexo15-build-[0-9a-f]{32}$')){
        Remove-Item -LiteralPath $resolved -Recurse -Force
    }
}
