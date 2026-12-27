# Arquitetura
WorldGenerator deriva a sala da seed e das coordenadas da espinha. As portas laterais conectam a salas de retorno. Physics resolve colisões e busca o próximo tile com BFS. Game escolhe objetivos e portas. Combat move inimigos e resolve ataques. Renderer desenha a sala em framebuffer de 320 × 170.

O registro NVS versão 5 acrescenta coordenadas e portas laterais visitadas. A leitura migra versões 1 a 4 e valida checksum. O save ocorre nas transições e em alterações explícitas de equipamentos, habilidades e aparência.

O protocolo IDP 1.0 transporta estado e comandos por JSON por linha. O Companion consulta GET_MAP para desenhar a sala e mantém um histórico visual da sessão. A autoridade permanece no firmware.
