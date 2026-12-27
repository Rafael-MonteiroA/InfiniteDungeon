# Arquitetura
Game atualiza a simulação em passos de 1/60 s. Physics resolve colisões com blocos e chão. WorldGenerator produz uma sala a partir de seed e índice. Combat aplica ataques e progressão. Renderer desenha em um sprite de tela e envia ao LCD. Input lê os botões com debounce. SaveManager alterna registros NVS com versão e checksum. Communication processa linhas IDP com orçamento por ciclo.

O Companion usa React e TypeScript na interface Tauri. Rust mantém a porta serial e encaminha pedidos ao firmware. O firmware possui a autoridade sobre o estado. A desconexão não altera o jogo.

Equipment gerencia cinco slots e os bônus aplicados por Combat e Game. A versão 4 do registro NVS inclui aparência, habilidades, itens e slots. Registros das versões 1 a 3 são migrados em memória na leitura. Skills define requisitos, custos e efeitos. O bioma é derivado do índice da sala. HeroSprite renderiza o herói e Appearance valida os desbloqueios cosméticos.
