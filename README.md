# Infinite Dungeon
RPG de plataforma autônomo para LilyGO T-Display S3 padrão. O firmware executa a simulação e o Companion consulta o dispositivo por USB.

## Primeiro marco
Salas determinísticas, plataformas sólidas, salto automático, combate, baús, poções, níveis, chefe periódico e salvamento de progresso por sala. O Companion oferece painel, seleção de porta, pausa e perfil. A lista de recursos pendentes está em docs/ROADMAP.md.

## Hardware
A configuração assume LCD paralelo ST7789 de 170 × 320 da versão padrão. A revisão física precisa ser confirmada antes de gravar. A porta USB identifica Espressif e não comprova o modelo. Consulte a [documentação da LilyGO](https://github.com/Xinyuan-LilyGO/T-Display-S3). GPIO15 alimenta periféricos, GPIO38 controla iluminação, GPIO14 alterna pausa e GPIO0 é BOOT. Não use RESET como controle.

## Firmware
Instale PlatformIO e execute `pio run -d firmware` na raiz. Para gravar na placa confirmada, use `pio run -d firmware -t upload --upload-port COMx`. A gravação substitui o firmware existente. Não execute erase. A configuração USB CDC é feita no platformio.ini.

## Desktop
Instale Node.js, Rust e os pré-requisitos do Tauri 2 para Windows. Em companion, execute npm install e npm run tauri dev. O aplicativo usa portas seriais reais. Feche outros monitores seriais antes de conectar.

Equipamentos são encontrados em baús e podem ser equipados no Companion. Armas e acessórios aumentam o dano, armaduras e elmos reduzem dano e botas aumentam a velocidade. O inventário comporta 12 itens. O descarte exige confirmação e não remove itens equipados.

A cada 16 salas o bioma muda entre cripta, caverna, castelo, inferno e masmorra congelada. Cada nível concede um ponto de habilidade. O Companion permite desbloquear habilidades respeitando nível e pré-requisitos.

O Companion mostra itens em pixel art, compara bônus e exibe os equipamentos no retrato. Aparências de capa são desbloqueadas por nível, profundidade e vitórias. O bestiário e as conquistas ficam na seção Jornada.

## Testes do motor
Com um compilador C++17, na raiz execute `g++ -std=c++17 -Ifirmware/include -Ifirmware/src tests/engine.cpp firmware/src/Game.cpp firmware/src/WorldGenerator.cpp firmware/src/Physics.cpp firmware/src/Combat.cpp firmware/src/Equipment.cpp firmware/src/Skills.cpp firmware/src/Appearance.cpp -o engine-test` e execute engine-test. Os testes não substituem verificação em hardware.

## Limitações
O salvamento restaura o início da última sala concluída e mantém duas cópias com checksum em NVS. O jogo não precisa do PC. A taxa de 30 FPS é uma meta ainda não medida na placa. Wi-Fi, equipamentos, árvore de habilidades e economia de compras estão no roteiro.
