# NEXO 1.5 R2 para Windows

O NEXO reúne os ajustes gráficos e de controle em um menu que você abre antes de jogar. O instalador prepara o menu e o motor LARP 1.3.0 com o perfil **Series S** em uma pasta própria. O jogo continua na pasta em que você já o instalou.

**[Baixar o instalador para Windows x64 · 1,53 MiB](https://github.com/hygorzetty/hygorzetty/releases/download/nexo-v1.5-r2/NEXO-1.5-Instalador-x64.exe)**

[Notas da versão R2](https://github.com/hygorzetty/hygorzetty/releases/tag/nexo-v1.5-r2) · [Compilar e testar a partir do código-fonte](DESENVOLVIMENTO.md)

## Instalar

Você precisa de Windows de 64 bits com suporte a **Direct3D 12**, dos seus arquivos do jogo e de um pacote **FULL do LARP 1.3.0**. Se ainda precisar do FULL, o próprio instalador oferece o download. [Pacotes oficiais do LARP](https://github.com/larpcity/larp/releases/tag/v1.3.0)

1. Abra `NEXO-1.5-Instalador-x64.exe`. Em **Pasta do jogo**, selecione a pasta que contém `game_scarlett_master.exe` e os arquivos `.rpf`.
2. Em **Instalar em**, indique uma pasta nova e separada da instalação atual. Você também pode usar o destino sugerido, `%LOCALAPPDATA%\NEXO-1.5-Portable`.
3. Em **ZIP FULL 1.3.0**, selecione seu pacote local ou marque **Baixar o pacote FULL oficial do GitHub**. Com um ZIP local, **Motor → auto** identifica o canal pelo SHA-256. No download, **auto** usa a GPU detectada. Se você usa o motor AMD em uma placa NVIDIA, selecione **AMD** para baixar esse canal.
4. Clique em **Instalar**. Quando aparecer **Abrir o menu**, clique para iniciar o NEXO. Nas próximas partidas, abra `NEXO.exe` na pasta escolhida.

![Janela do instalador NEXO com as pastas de exemplo, o motor automático e um ZIP FULL local selecionado](docs/instalador.png)

## Dados da partida e recuperação

A pasta `Dados` da nova instalação reúne os dados da partida (`Data`), o cache (`Cache`) e os registros de sessão (`Sessions`). O arquivo `INSTALACAO.txt` informa qual canal foi instalado e os hashes dos executáveis.

Para voltar à versão anterior, encerre a sessão normalmente e abra seu lançador habitual. Guarde a pasta `Dados` da R2 para preservar o progresso criado nela.

## Conferir o download

Na pasta em que salvou o instalador, execute o comando abaixo no PowerShell.

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath .\NEXO-1.5-Instalador-x64.exe
```

O SHA-256 esperado é `F87B33DCE8C2D514B571FA3D7959B887D1C572FEE0D5EEB7E425BD485B383119`. [Baixar o arquivo de verificação](https://github.com/hygorzetty/hygorzetty/releases/download/nexo-v1.5-r2/SHA256SUMS.txt)

## Validação e licença

Os **20 controles offline do instalador** passaram com os pacotes AMD e NVIDIA. Eles verificam, entre outros pontos, a integridade dos arquivos instalados, o perfil Series S e a proteção de destinos existentes. Os passos para reproduzir esses testes e os controles do menu estão no [guia de desenvolvimento](DESENVOLVIMENTO.md).

O código do NEXO usa GPL-3.0-or-later. O ícone e a imagem do menu têm autorização de distribuição com o projeto. [Licença do código](LICENSE) · [Créditos da arte](src/launcher/assets/ARTE.md)
