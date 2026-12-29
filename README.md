# Infinite Dungeon

**Um RPG de exploração automática, com salas top-down, classes e progressão para a LilyGO T-Display S3.** O projeto reúne o firmware da placa e um aplicativo Companion para Windows.

**Versão de lançamento 1.0.0 · Firmware 1.0.0 · Companion 1.0.0 · ESP32-S3**

🌐 **[Visite a página do projeto](https://rafael-monteiroa.github.io/InfiniteDungeon/)** · [Código-fonte no GitHub](https://github.com/Rafael-MonteiroA/InfiniteDungeon)

![Prévia ilustrativa de uma sala top-down de Infinite Dungeon](docs/images/gameplay-preview.png)

A imagem acima é uma ilustração representativa do estilo e das mecânicas. A sala é gerada durante o jogo.

## O que vem no projeto

- **Jogo na placa** — exploração automática, salas geradas, dificuldade progressiva, chefes, elites, classes, equipamentos, relíquias e companheiros.
- **Companion para Windows** — inventário, equipamentos, melhorias, habilidades, jornada, diagnóstico e monitoramento por USB.
- **Modo Wi-Fi** — configuração local pelo celular e painel de telemetria da placa.
- **Mineração experimental** — a placa calcula hashes enquanto joga. O computador encaminha trabalhos no modo USB.

## Aplicativo Companion

A criação de personagem permite escolher guerreiro, assassino ou mago. O inventário separa equipamentos equipados da mochila. A forja permite melhorar uma peça um nível ou usar o ouro disponível para avançar até o limite.

![Tela de criação de personagem com os retratos atuais](docs/images/class-selection-preview.png)

A imagem de seleção foi montada a partir da tela do aplicativo e dos retratos atuais. Os dados de personagem mostrados no aplicativo dependem da placa conectada.

![Retratos dos personagens e companheiros](docs/images/character-companion-art.png)

### Baixar

- [Companion 1.0.0 para Windows](https://github.com/Rafael-MonteiroA/InfiniteDungeon/releases/download/v1.0.0/Infinite-Dungeon-Companion-1.0.0-windows-x64.zip)
- [Firmware 1.0.0 para LilyGO T-Display S3](https://github.com/Rafael-MonteiroA/InfiniteDungeon/releases/download/v1.0.0/Infinite-Dungeon-Firmware-1.0.0-lilygo-t-display-s3.bin)

Extraia o ZIP e abra infinite-dungeon-companion.exe. O WebView2 Runtime é necessário no Windows.

## Requisitos

- LilyGO T-Display S3 com ESP32-S3 e cabo USB de dados.
- Windows 10 ou 11 para usar o Companion pronto.
- PlatformIO para compilar ou gravar o firmware.
- Node.js e Rust para compilar o Companion.

## Instalação

Na raiz do projeto, compile o firmware com PlatformIO:

    pio run -d firmware

Para gravar a placa, feche o Companion e use a porta serial correta:

    pio run -d firmware -t upload --upload-port COM5

A gravação normal do firmware preserva o progresso salvo. Ao iniciar a placa, pressione A para o modo USB ou B para o modo Wi-Fi.

No Companion, escolha a porta USB e conecte. Para o painel Wi-Fi, conecte o celular à mesma rede da placa e abra o endereço exibido na LilyGO.

## Compilar o Companion

Na pasta companion, instale as dependências e gere o aplicativo:

    npm ci
    npm run tauri -- build --no-bundle

## Mineração experimental

A mineração Bitcoin é um recurso educativo e experimental. A capacidade da ESP32-S3 é muito baixa para mineração lucrativa, e uma pool pode não receber shares nem pagar recompensas. O Companion encaminha os trabalhos da pool por USB, enquanto a placa realiza os cálculos. No modo Wi-Fi, a placa conecta diretamente à pool.

O projeto não inclui carteira, senha de worker ou credenciais pessoais. Nunca informe uma chave privada ou frase-semente. No Windows, o Companion protege localmente os dados da pool com DPAPI. Eles não são incluídos neste repositório.

## Estrutura

- companion — aplicativo para Windows e interface do Companion.
- firmware — jogo e comunicação USB/Wi-Fi para a LilyGO.
- protocol — especificação das mensagens entre placa e aplicativo.
- docs — arquitetura e guias de mineração.
- tests — testes automatizados do jogo e do salvamento.

## Documentação

- [Arquitetura do projeto](docs/ARCHITECTURE.md)
- [Configuração de mineração por Wi-Fi](docs/mining-wifi.md)
- [Mineração por USB e solução de problemas](docs/mining-usb.md)
- [Protocolo USB](protocol/idp-specification.md)

O código está público para consulta. Uma licença de uso e redistribuição ainda não foi definida.
