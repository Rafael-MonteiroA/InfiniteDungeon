# Infinite Dungeon — Dungeon Realms 0.9

RPG autônomo top-down para LilyGO T-Display S3, com Companion Windows por USB.

## Atualização 0.9.10

### Companion 0.9.11 para Windows

Baixe o aplicativo em [Releases](https://github.com/Rafael-MonteiroA/InfiniteDungeon/releases/tag/v0.9.11).
O painel **Mineração** usa a mesma conexão USB das telas do personagem.
Feche o minerador externo antes de conectar a placa. Consulte o
[guia de configuração](docs/mining-usb.md) para informar sua pool e seu identificador.

O firmware inclui mineração experimental SHA256d na própria placa, com meta de aproximadamente 10 kH/s e pausa térmica automática. Um teste curto na T-Display S3 mediu cerca de 9,95 kH/s. A taxa e a temperatura variam conforme a unidade e a carga do jogo. A mineração USB exige um programa no computador para conversar com a pool.

Leia [o guia de mineração USB](docs/mining-usb.md) para instalar dependências, configurar sua própria carteira e pool, iniciar e parar o processo e resolver problemas. Nenhuma carteira vem configurada no projeto.

RPG autônomo top-down em pixel art para LilyGO T-Display S3. O firmware executa o jogo. O Companion Windows mostra o estado por USB e permite configurar o herói e a rota.

## Jogabilidade
O herói percorre salas vistas de cima, combate inimigos, coleta baús e escolhe portas. A espinha principal avança para leste. Portas laterais levam a salas de tesouro ou descanso e retornam à espinha. O perfil Agressivo prioriza o avanço. Os demais exploram os desvios disponíveis. O Companion pode solicitar a próxima porta após o combate e a coleta.

As salas têm paredes, pilares, armadilhas e cinco biomas. Há salas normais, de tesouro, elite, armadilha, descanso e chefe. O mapa mostra a sala atual e as salas visitadas nesta sessão do Companion. Equipamentos, habilidades e aparências continuam disponíveis.

## Expedições
A fase avança pela rota principal. Cada décima fase contém um chefe. Após vencê-lo, o próximo capítulo muda o cenário, os padrões de sala e os inimigos. A vida e o dano dos inimigos crescem gradualmente com a fase e consideram parte do nível do herói. Há cura ao entrar no chefe e ao alcançar salas de descanso.

Ao cair, o herói retorna à fase 1 com nível, XP, ouro, habilidades, equipamentos e poções restantes. O recorde fica salvo. Chefes concedem uma peça épica ou superior. As chances são 53% épico, 35% lendário, 10% mítico, 1,9% secreto e 0,1% cósmico. Com o inventário cheio, até oito recompensas ficam na reserva e a expedição continua. Excedentes são convertidos em ouro. Ao liberar espaço, as recompensas são recolhidas automaticamente.

O botão **Apagar personagem** na seção Jornada inicia uma nova jornada após digitar APAGAR. Essa ação remove o progresso anterior. O formato de save 7 migra os formatos 1 a 6.

## Classes e sistemas da versão 0.9
Na versão 0.9.3, cada classe usa equipamentos próprios. Guerreiros usam espadas e couraças, assassinos usam adagas e armaduras furtivas, e magos usam cajados e túnicas. O cajado amplia o alcance do mago. Os equipamentos antigos assumem o tipo da classe atual.

Em Inventário, o **Modo 100% AFK** equipa a melhor peça de cada espaço, comparando poder e depois raridade. Peças inferiores e peças substituídas são excluídas permanentemente. O modo pode ser escolhido na criação do personagem ou ativado depois com confirmação. Tem prioridade sobre o filtro de raridade e também avalia recompensas de chefes e compras. Relíquias e companheiros ficam intactos.

O canto superior direito da tela da LilyGO mostra a temperatura interna do chip em graus Celsius. A leitura pode diferir da temperatura ambiente.

Em uma jornada nova, o Companion abre a criação de personagem. Escolha guerreiro, assassino ou mago antes de iniciar a exploração. A classe fica fixa até apagar o personagem. Saves antigos são migrados como guerreiro, preservando o progresso.

O guerreiro tem resistência e fúria com pouca vida. O assassino ataca mais rápido e ganha dano a cada terceiro golpe. O mago ataca à distância e lança uma flecha glacial a cada quarto golpe.

Na versão 0.9.2, cada sala tem 0,1% de chance de esconder um companheiro enquanto houver criaturas não recrutadas. O herói derrota os inimigos e se aproxima da criatura para recrutá-la automaticamente. O primeiro companheiro recrutado é equipado. Em Companheiros, escolha entre os recrutados e veja seus retratos em pixel art. O companheiro equipado em saves anteriores é preservado como recrutado.

Em Inventário, abaixo dos equipamentos, há três espaços de relíquias. Cada sala de chefe tem 5% de chance de gerar um chefe especial mais forte, que garante uma relíquia. As oito raridades usam a escala existente. Em cada família, apenas a relíquia equipada mais rara fornece seu bônus.

Salas sem chefe têm 5% de chance de conter uma única criatura elite. Ela concede uma essência ao morrer. Em Mercado e forja, a fusão consome três peças não equipadas do mesmo tipo e raridade e uma essência, criando uma peça da raridade seguinte. Novas receitas e itens específicos ficam para uma etapa futura.

Armas de raridade lendária ou superior podem ter roubo de vida ou efeito de gelo. O efeito aparece no cartão da arma.

O save 10 migra os formatos 1 a 9. A escolha de classe e a seleção de companheiros recrutados são validadas pelo firmware.

## Firmware
Instale PlatformIO. Na raiz execute `pio run -d firmware`. Para gravar na placa confirmada T-Display S3 padrão, execute `pio run -d firmware -t upload --upload-port COM5`, substituindo a porta pela real. Feche a conexão do Companion antes de gravar. A gravação substitui o firmware. Evite apagar toda a flash se quiser preservar o progresso.

A versão 5 do save migra os registros 1 a 4. O índice antigo é usado como posição na espinha. O herói reinicia na entrada da sala atual. A migração mantém nível, equipamentos, habilidades e aparência disponíveis no save anterior.

GPIO14 alterna pausa. BOOT abre e fecha informações durante a execução. A pinagem é a da [LilyGO T-Display S3 padrão](https://github.com/Xinyuan-LilyGO/T-Display-S3).

## Companion
O menu lateral separa a visão geral, o mapa, o inventário, a jornada, as habilidades e as aparências. A interface usa tons de couro, madeira e bronze. No inventário, itens não equipados podem ser excluídos após confirmação no próprio cartão. A árvore oferece 32 habilidades em quatro caminhos, com requisitos de nível e de habilidades anteriores. Cada nível após o primeiro concede um ponto.

As oito habilidades adicionais exigem o firmware 0.6. O Companion também aceita versões anteriores, exibindo as habilidades informadas pela placa. O save mantém os mesmos 32 bits de habilidades da versão 0.5. A compilação do firmware não grava a placa automaticamente.

O catálogo do Companion mostra todas as 32 habilidades mesmo com firmware antigo. Talentos ausentes na placa aparecem sinalizados e só podem ser desbloqueados após a atualização. Ao alterar as definições em `firmware/src/Skills.cpp`, execute `python scripts/generate-skill-catalog.py` para atualizar o catálogo. Use `--check` para verificar a sincronização.

Em Mercado e forja, com firmware 0.7, é possível comprar poções e equipamentos aleatórios e melhorar peças com ouro. Os preços e limites são validados pela placa e as alterações são salvas.

Na versão 0.8.2, a placa envia respostas USB em pequenos blocos sem interromper o jogo quando o computador demora a ler. O Companion tenta reconectar automaticamente. Ações de compra e exclusão não são repetidas automaticamente após falhas de comunicação.

Em **Inventário → Descarte automático**, selecione as raridades e salve o filtro na placa. Por padrão ele está desligado. Itens equipados, compras do mercado e recompensas já reservadas são protegidos. Novos itens de chefes só entram no filtro se a opção correspondente for ativada. A limpeza de itens já guardados exige confirmação e inclui peças compradas que não estejam equipadas.

Instale Node.js, Rust e os pré-requisitos do Tauri 2 para Windows. Em `companion`, execute `npm install` e `npm run tauri -- dev`. Para compilar um executável use `npm run tauri -- build --no-bundle`. Selecione a porta USB e conecte.

## Testes
Na raiz, com C++17 execute:
```
g++ -O2 -std=c++17 -Ifirmware/include -Ifirmware/src tests/engine.cpp firmware/src/Game.cpp firmware/src/WorldGenerator.cpp firmware/src/Physics.cpp firmware/src/Combat.cpp firmware/src/Equipment.cpp firmware/src/Skills.cpp firmware/src/Appearance.cpp firmware/src/AdventureSystems.cpp -o engine-test
```
Execute `engine-test`. Os testes cobrem conectividade de salas, movimento, combate, progressão e desbloqueios. A validação visual e de desempenho na placa permanece necessária para a versão top-down.

Para testar a migração de saves em memória, compile também:
```
g++ -std=c++17 -Itests/fakes -Ifirmware/include -Ifirmware/src tests/save.cpp firmware/src/SaveManager.cpp -o save-test
```
O teste usa uma implementação em memória de Preferences e verifica a migração dos formatos 1 a 9 e o ciclo de gravação e leitura do formato 10. O arquivo tests/adventure.cpp cobre classes, companheiros, relíquias, fusão e distribuição dos encontros.
