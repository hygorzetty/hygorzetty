param([string]$Zig = 'zig', [string]$Python = 'python', [Parameter(Mandatory)][string]$Saida)
$ErrorActionPreference = 'Stop'
$Saida = [IO.Path]::GetFullPath($Saida)
[void][IO.Directory]::CreateDirectory($Saida)
$cases = [ordered]@{
    controle = @('engine/controle.c','tests/test_controle.c')
    fluxo = @('src/fluxo.c','tests/test_fluxo.c')
    modelo = @('src/model.c','src/ui.c','src/fluxo.c','src/painel.c','src/controles.c','tests/test_model.c')
    entrada = @('src/controles.c','tests/test_controles.c')
    painel = @('src/painel.c','src/model.c','src/controles.c','tests/test_painel.c')
    perfil = @('-DNEXO_PROFILE_INTEROP','-Isrc','../test_profile.c','../profile.c','src/painel.c','src/model.c','src/controles.c')
    diagnostico = @('../test_diagnostic.c','../diagnostic.c')
}
Push-Location (Join-Path $PSScriptRoot 'launcher')
try {
    foreach ($name in $cases.Keys) {
        $output = Join-Path $Saida "$name.exe"
        $sources = $cases[$name]
        & $Zig cc -target x86_64-windows-gnu -std=c11 -O2 -UNDEBUG -Wall -Wextra -Werror @sources -o $output
        if ($LASTEXITCODE) { throw "Compilação de $name falhou ($LASTEXITCODE)" }
        & $output
        if ($LASTEXITCODE) { throw "Controle $name falhou ($LASTEXITCODE)" }
        Write-Output "PASS $name"
    }
    & $Python tests/catalogo.py
    if ($LASTEXITCODE) { throw "Catálogo inválido ($LASTEXITCODE)" }
} finally { Pop-Location }
