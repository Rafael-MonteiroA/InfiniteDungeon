# Infinite Dungeon

RPG automático em pixel art para a LilyGO T-Display S3. O herói explora salas, enfrenta chefes e evolui com equipamentos, habilidades, companheiros e relíquias.

## Correção de salvamento 0.9.25

A LilyGO grava os checkpoints em dois arquivos alternados no LittleFS e verifica cada gravação. Isso evita travar quando a NVS fica sem espaço. Os saves antigos são lidos e continuam migrando durante a gravação. Se o arquivo mais recente falhar na verificação, o firmware carrega o checkpoint anterior íntegro.

A correção foi instalada e conferida na placa. O progresso, o inventário e os equipamentos foram mantidos após reiniciar.

## Companion 0.9.25

O aplicativo informa a causa quando a placa rejeita ou não consegue verificar um salvamento. A tela da jornada continua pausada durante novas tentativas automáticas.

[**Infinite Dungeon Companion 0.9.25 para Windows**](https://github.com/Rafael-MonteiroA/InfiniteDungeon/releases/download/v0.9.25/Infinite-Dungeon-Companion-0.9.25-windows-x64.zip)

Extraia o ZIP e abra o executável. O aplicativo requer Microsoft WebView2 Runtime.

## Companion 0.9.23

O aplicativo recebeu uma revisão visual com navegação por Jornada, Oficina e Sistema, novos painéis e controles. Em **Mercado e forja**, a fusão mostra os sprites e pode selecionar automaticamente duas peças do mesmo tipo e raridade da primeira. Peças equipadas, encantadas ou cósmicas ficam fora da seleção.

**Comprar máximo** adquire de uma vez a quantidade de poções permitida pelo ouro disponível e pelo limite de 99 poções. A operação requer firmware 0.9.23.

## Exploração e companheiros

A versão 0.9.21 adiciona passagens secretas reveladas após o combate e portais dimensionais com três salas. O guardião do portal deixa um fragmento dimensional. No mercado, troque fragmentos por equipamentos ou ressonância permanente de vida.

Santuários, mercadores e desafios são resolvidos automaticamente. Chefes podem usar escudos, regeneração, invocações e uma fase de fúria. A floresta amaldiçoada, o abismo cristalino, as ruínas celestiais e o reino sombrio aparecem a partir dos capítulos 6 a 9.

Companheiros ganham experiência ao vencer inimigos e evoluem visualmente nos níveis 5 e 15. Crie e melhore acessórios com materiais obtidos de elites, desafios e missões. As missões duram cinco transições de sala e retiram temporariamente o companheiro da equipe.

## Equipamentos e descarte

Desde a versão 0.9.20, cada equipamento recebe um atributo natural compatível com seu tipo e pode pertencer a um conjunto. Dois e quatro equipamentos do mesmo conjunto ativam bônus. Peças antigas também recebem atributos calculados a partir de seus identificadores.

Chefes comuns deixam um fragmento e chefes especiais deixam três. Em **Mercado e forja**, use um fragmento para trocar o encantamento ou dois para encaixar uma gema. A raridade determina a força e a chance da tentativa. Uma falha consome os fragmentos e preserva a peça. Encantamentos e gemas bem-sucedidos ficam protegidos da fusão e da exclusão automática do modo AFK.

Poções são usadas quando a vida perdida alcança a cura da poção, incluindo os bônus de habilidades e equipamentos.

O Companion mostra sprites por tipo de equipamento e raridade. Míticos, secretos e cósmicos recebem bônus intrínsecos de poder de 5, 9 e 13, respectivamente. O poder exibido inclui esse bônus no firmware 0.9.18. Melhorias na forja continuam usando o nível original da peça.

Em **Descarte automático**, selecione as raridades. O filtro inclui recompensas de chefes. A limpeza de itens já guardados pede confirmação e preserva os equipados. Compras passam pelo filtro apenas durante a limpeza manual. Companheiros e relíquias ficam preservados.

## Monitoramento

Na versão 0.9.13, pressione **B** na inicialização para usar o Wi-Fi. Com a placa conectada ao roteador, pressione **B** durante o jogo para ver o endereço do painel, o usuário e a senha temporária. Abra o endereço no celular conectado à mesma rede. A senha muda ao reconectar. O painel usa HTTP e autenticação básica, portanto utilize-o em uma rede local confiável e evite expor a porta da placa à internet.

O painel mostra hash, temperatura, tempo ligada, sessão, falhas, dados da pool Wi-Fi, memória e relatório de 24 horas. No modo **A**, o Companion oferece as telas **Histórico** e **Monitor da placa** por USB. A tela **Mineração** mostra as estatísticas da pool usada pelo computador.

O histórico registra médias de 5 minutos e salva checkpoints a cada 15 minutos. O relatório usa o relógio sincronizado pela rede ou pelo Companion e indica o tempo coberto. As bordas do relatório são estimadas por hora. Dados desde o último checkpoint podem ser perdidos ao desligar a placa. Shares são contadas quando a pool responde.

## Mochila e chefes especiais

A mochila começa com 20 espaços e ganha mais 20 nos níveis 15, 30, 45 e seguintes. No modo Wi-Fi, a conexão ativa o modo 100% AFK e retoma o jogo. O AFK exclui permanentemente equipamentos inferiores, preservando relíquias e companheiros.

Cada sala de chefe tem 30% de chance de gerar um chefe especial. Os chefes das fases 40, 80, 120 e seguintes são especiais garantidos. Cada chefe especial derruba uma relíquia de raridade lendária ou superior.

No modo AFK, o ateliê distribui pontos de habilidade, funde três equipamentos do mesmo tipo e raridade usando uma essência e melhora peças equipadas com ouro. Ele mantém 24 de ouro em reserva e verifica melhorias a cada cinco segundos. O filtro de raridade continua ativo. A árvore inclui talentos que aumentam as chances de itens secretos e cósmicos de chefes e relíquias.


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
