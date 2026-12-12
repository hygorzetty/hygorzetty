param([Parameter(Mandatory)][string]$Zig,[Parameter(Mandatory)][string]$Saida,[Parameter(Mandatory)][string[]]$Logs)
$ErrorActionPreference='Stop'
$target=[IO.Directory]::CreateDirectory([IO.Path]::GetFullPath($Saida)).FullName
$inputFiles=@(foreach($f in $Logs){(Get-Item -LiteralPath $f).FullName})
Push-Location (Join-Path $PSScriptRoot '..')
try {
    $exe=Join-Path $target 'test_poll15.exe'
    & $Zig cc -target x86_64-windows-gnu -std=c11 -DUNICODE -D_UNICODE -O2 -UNDEBUG -Wall -Wextra -Werror -municode tests/test_poll15.c src/model.c src/painel.c src/controles.c src/fluxo.c ../profile.c ../diagnostic.c -luser32 -lshell32 -lole32 -lcomdlg32 -lbcrypt -ldxgi -ldxguid -luuid -o $exe
    if($LASTEXITCODE){throw 'A compilação do controle de leitura falhou'}
    & $exe @inputFiles | Tee-Object (Join-Path $target 'replay.log')
    if($LASTEXITCODE){throw 'Divergência entre os leitores'}
} finally {Pop-Location}
