# Instalador portátil do NEXO 1.5 R2

O instalador cria uma cópia portátil do menu NEXO e do motor LARP 1.3.0 para Windows x64. Ela usa o perfil Series S e aponta para os arquivos do título já presentes no computador.

**[Baixar o instalador NEXO 1.5 R2 para Windows x64](https://raw.githubusercontent.com/hygorzetty/hygorzetty/refs/heads/main/nexo-instalador/distribuicao/NEXO-1.5-Instalador-x64.exe)**

SHA-256 do instalador distribuído: `F87B33DCE8C2D514B571FA3D7959B887D1C572FEE0D5EEB7E425BD485B383119`. Confira o download com `Get-FileHash -Algorithm SHA256 .\NEXO-1.5-Instalador-x64.exe`. Para instalar, siga a seção **Instalar e voltar à versão anterior**. O repositório também contém o código correspondente ao menu e ao instalador.

## Compilar

Para compilar o menu, use Zig 0.14.1 no PATH ou configure a variável de ambiente `ZIG` com o caminho absoluto do compilador. A partir da raiz, execute no Windows x64:

```powershell
.\src\launcher\compilar.cmd
Get-FileHash -Algorithm SHA256 .\src\NEXO.exe
```

O menu R2 tem SHA-256 `87E64106BC161D9B56367779C2AED6E45EA1DB9C7AA4085245456B9BAC1A1B93`. Para compilação cruzada do menu com Zig, use `sh src/launcher/build.sh`. Os dois scripts geram `src/NEXO.exe`.

O instalador é compilado no Windows x64 com PowerShell 5.1 ou posterior e o compilador do .NET Framework 4.x disponível em `%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe`. Forneça o menu recompilado e um nome de saída ainda livre.

```powershell
.\Build.ps1 -Launcher '.\src\NEXO.exe' -Output '.\dist\NEXO-1.5-Instalador-x64.exe'
```

O instalador incorpora o menu fornecido e a licença que está em `LICENSE` na raiz. O parâmetro opcional `-License` aceita um caminho explícito para uma cópia da licença. O script informa o SHA-256 do instalador gerado e do menu incorporado.

## Instalar e voltar à versão anterior

1. Abra o instalador gerado. Selecione a pasta que contém o seu `game_scarlett_master.exe` e os arquivos `.rpf`.
2. Escolha um destino novo, fora da pasta do título e de qualquer instalação portátil existente.
3. Selecione um ZIP FULL oficial da versão 1.3.0 ou marque a opção de download. Com ZIP local, o canal automático usa o hash do pacote. No download, ele consulta a GPU. Para escolher o motor AMD em uma máquina NVIDIA, selecione AMD explicitamente. As identidades aceitas do pacote e do motor constam de `Install.cs`. [Pacotes oficiais de referência](https://github.com/larpcity/larp/releases/tag/v1.3.0)
4. Clique em **Instalar**. Ao término, **Abrir o menu** inicia o NEXO. Nas próximas partidas, use o `NEXO.exe` da pasta escolhida.

A instalação grava `nexo-portable.ini` e cria `Dados\Data`, `Dados\Cache` e `Dados\Sessions` privados. Para voltar, encerre a nova sessão normalmente e abra o lançador da instalação anterior. Guarde a pasta `Dados` se tiver criado progresso na nova instalação.

## Testar o menu e o instalador

Para testar o menu, configure `ZIG` e tenha Python 3 no PATH. Os controles exercitam modelos do painel, controles, perfis, diagnóstico e leitura do catálogo. O teste do adaptador portátil usa arquivos de controle e verifica também o ambiente entregue ao processo filho.

```powershell
.\src\Testar-Windows.ps1 -Zig $env:ZIG -Python python -Saida "$env:TEMP\nexo-testes-menu"
.\src\launcher\tests\Test-Portable14.ps1 -Zig $env:ZIG -Output "$env:TEMP\nexo-testes-menu"
```

Os controles requerem Windows com Direct3D 12, o mesmo menu usado na compilação, um diretório de título e os dois pacotes FULL locais. O script instala cópias temporárias nos canais AMD e NVIDIA, verifica hashes e testa a proteção de dados e destinos. O recibo deve usar um nome novo em uma pasta existente. Os testes offline exercitam o instalador pela linha de comando.

```powershell
.\Testar.ps1 -Installer '.\dist\NEXO-1.5-Instalador-x64.exe' -Launcher '.\src\NEXO.exe' -Game 'D:\Jogos\MeuJogo' -NvidiaFull 'D:\Pacotes\larp-v1.3.0-windows-FULL.zip' -AmdFull 'D:\Pacotes\larp-v1.3.0-amd-windows-amd-FULL.zip' -Receipt '.\dist\teste-offline.json'
```

Adicione `-Network` para exercitar também o download. O recibo registra caminhos locais e informações do adaptador. Guarde-o fora do histórico público.

## Licença

O código do menu e do instalador é distribuído sob GPL-3.0-or-later. A pasta `src` contém as fontes do menu R2 incorporado no instalador publicado. As imagens conservam seus direitos e têm autorização específica de publicação com o NEXO. O motor e o título são fornecidos separadamente sob seus próprios termos. [Licença do código](LICENSE) · [Créditos e direitos das imagens](src/launcher/assets/ARTE.md)
