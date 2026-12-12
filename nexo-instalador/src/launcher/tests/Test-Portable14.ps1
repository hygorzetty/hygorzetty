param([Parameter(Mandatory)][string]$Zig, [Parameter(Mandatory)][string]$Output)
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath($Output)
$run = Join-Path $root ('portable-' + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($run)
$binary = Join-Path $run 'test_portable14.exe'
Push-Location (Join-Path $PSScriptRoot '..')
try {
    & $Zig cc -target x86_64-windows-gnu -std=c11 -DUNICODE -D_UNICODE -O2 -UNDEBUG -Wall -Wextra -Werror -municode tests/test_portable14.c src/model.c src/painel.c src/controles.c src/fluxo.c ../profile.c ../diagnostic.c -luser32 -lshell32 -lole32 -lcomdlg32 -lbcrypt -ldxgi -ldxguid -luuid -o $binary
    if ($LASTEXITCODE) {throw "Falha na compilação do controle ($LASTEXITCODE)."}
    & $binary | Tee-Object -FilePath (Join-Path $run 'results.txt')
    if ($LASTEXITCODE) {throw "Falha no controle do adaptador ($LASTEXITCODE)."}
    Write-Output "Evidências em $run"
} finally {Pop-Location}
