# Infinite Dungeon

RPG automático em pixel art para a LilyGO T-Display S3. O herói explora salas, enfrenta chefes e evolui com equipamentos, habilidades, companheiros e relíquias.

## Baixar o aplicativo

[**Infinite Dungeon Companion para Windows**](https://github.com/Rafael-MonteiroA/InfiniteDungeon/releases/download/v0.9.12/Infinite-Dungeon-Companion-0.9.12-windows-x64.zip)

Extraia o ZIP e abra o executável. O aplicativo requer Microsoft WebView2 Runtime.

## Usar a LilyGO

1. Grave o firmware com PlatformIO, conforme abaixo.
2. Na tela inicial, pressione **A** para usar o Companion por USB ou **B** para usar Wi-Fi independente.
3. No modo Wi-Fi, conecte o celular à rede criada pela placa e abra o endereço mostrado na tela. Informe a rede doméstica e os dados da pool.

No modo USB, conecte a porta no Companion. O painel **Mineração** compartilha a conexão com as telas do personagem.

## Firmware

Na raiz do projeto, com PlatformIO instalado, execute

```sh
pio run -d firmware
pio run -d firmware -t upload --upload-port COM5
```

Substitua COM5 pela porta da placa e feche o Companion antes de gravar. A gravação normal preserva o progresso salvo.

## Mineração experimental

A busca SHA256d acontece na placa. No modo USB, o PC encaminha os trabalhos da pool. No modo Wi-Fi, a placa se conecta diretamente ao roteador e à pool. A mineração pausa a 55 °C e retoma a 50 °C ou menos.

A taxa é baixa para mineração Bitcoin. Shares e pagamentos podem nunca ocorrer. Não há carteira ou senha pessoal pré-configurada.

## Documentação

- [Configuração Wi-Fi](docs/mining-wifi.md)
- [Mineração USB e solução de problemas](docs/mining-usb.md)
- [Arquitetura](docs/ARCHITECTURE.md)
- [Planejamento](docs/ROADMAP.md)

Para compilar o Companion, instale Node.js, Rust e os pré-requisitos do Tauri 2. Na pasta `companion`, execute `npm ci` e `npm run tauri -- build --no-bundle`.
