# Compilar e testar o NEXO 1.5 R2

O projeto gera dois executáveis para Windows x64. `NEXO.exe` é o menu que inicia as partidas. O instalador incorpora esse menu, sua licença e o SHA-256 usado para conferir a cópia instalada. Para instalar a versão publicada, siga o [guia de instalação](README.md).

## Preparar o ambiente

Abra o PowerShell na pasta `nexo-instalador` do repositório. Use **Zig 0.14.1** para reproduzir o menu R2. O instalador exige PowerShell 5.1 ou posterior e o compilador de 64 bits do .NET Framework 4.x em `%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe`. Os controles do catálogo também usam Python 3.

```powershell
$env:ZIG = (Get-Command zig -CommandType Application -ErrorAction Stop).Source
& $env:ZIG version
```

## Compilar o menu e o instalador

1. Gere o menu e confira seu SHA-256.

   ```powershell
   .\src\launcher\compilar.cmd
   if ($LASTEXITCODE -ne 0) { throw 'Falha na compilação do menu.' }
   Get-FileHash -Algorithm SHA256 -LiteralPath .\src\NEXO.exe
   ```

   O SHA-256 do menu da R2 é `87E64106BC161D9B56367779C2AED6E45EA1DB9C7AA4085245456B9BAC1A1B93`. A alternativa com shell POSIX, `sh src/launcher/build.sh`, também gera `src/NEXO.exe`. As duas rotas reproduziram esse hash em cópias limpas no Windows, usando Git sh na segunda.

2. Use o menu recém-compilado para gerar o instalador. Escolha um nome de saída livre. O script cria a pasta de destino e recusa sobrescrever um arquivo existente.

   ```powershell
   .\Build.ps1 -Launcher .\src\NEXO.exe -Output .\dist\NEXO-1.5-Instalador-x64.exe
   ```

   A saída informa o compilador e os hashes do menu e do instalador local. Na verificação da R2, o menu foi reproduzido byte a byte. O instalador recompilado teve hash próprio e passou pelos controles de instalação. O hash indicado na [página de download](README.md) identifica o instalador publicado.

## Testar o menu

Os comandos abaixo usam uma pasta temporária nova. O primeiro compila e executa sete suítes C que cobrem controle, fluxo, modelo, entrada, painel, perfil e diagnóstico, e confere o catálogo com Python. O segundo exercita seis cenários do adaptador portátil, incluindo identidade do motor, dados privados e argumentos e configurações entregues ao processo filho.

```powershell
$lab = Join-Path $env:TEMP ('nexo-r2-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $lab | Out-Null
.\src\Testar-Windows.ps1 -Zig $env:ZIG -Python python -Saida $lab
.\src\launcher\tests\Test-Portable14.ps1 -Zig $env:ZIG -Output $lab
```

## Testar o instalador offline

Em uma máquina Windows x64 com suporte a Direct3D 12, separe os dois ZIPs FULL oficiais do LARP 1.3.0. O teste executa o instalador pela linha de comando. Para reproduzir o controle com um título sintético, crie dois arquivos pequenos na pasta de teste. O jogo permanece fechado durante todo o procedimento.

```powershell
$titulo = Join-Path $lab 'titulo-sintetico'
New-Item -ItemType Directory -Path $titulo | Out-Null
[IO.File]::WriteAllBytes((Join-Path $titulo 'game_scarlett_master.exe'), [byte[]](1))
[IO.File]::WriteAllBytes((Join-Path $titulo 'controle.rpf'), [byte[]](1))

# Ajuste estas duas entradas para os seus pacotes oficiais.
$nvidia = 'D:\Pacotes\larp-v1.3.0-windows-FULL.zip'
$amd = 'D:\Pacotes\larp-v1.3.0-amd-windows-amd-FULL.zip'
$recibo = Join-Path $lab 'instalacao-offline.json'
.\Testar.ps1 -Installer .\dist\NEXO-1.5-Instalador-x64.exe -Launcher .\src\NEXO.exe -Game $titulo -NvidiaFull $nvidia -AmdFull $amd -Receipt $recibo
(Get-Content -Raw -LiteralPath $recibo | ConvertFrom-Json).passed
```

Os **20 controles offline da R2 passaram**. Eles verificam os hashes do motor e do menu instalado nos dois canais, o perfil Series S, as pastas de dados e a preservação do destino após uma tentativa de reinstalação. Também exercitam recusas de pacote inválido, canal incompatível e destino dentro da instalação anterior ou da pasta do título.

O recibo registra configuração e resultados por teste, além de caminhos locais e informações do adaptador. Use um nome novo a cada execução e revise o conteúdo antes de compartilhá-lo. A opção `-Network` acrescenta um teste de download do pacote NVIDIA e a conferência do motor baixado. As medições de desempenho em partidas exigem uma execução separada.
