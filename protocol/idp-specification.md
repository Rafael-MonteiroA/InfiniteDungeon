# IDP 1.0 — protótipo
USB CDC, 115200, JSON UTF-8 por linha. O dispositivo controla o estado.
Cada pedido contém type, requestId numérico e payload opcional. A resposta contém type RESPONSE, requestId, success e data ou error. Limite de linha 511 bytes. Linhas maiores são descartadas.

Comandos implementados:
- GET_STATUS e GET_CHARACTER retornam nível, HP, XP, sala, ouro, vitórias, derrotas, poções, estado, perfil e versões.
- GET_INVENTORY retorna a contagem de poções e a lista items com id, kind, name, rarity, power e equipped.
- EQUIP_ITEM recebe payload.id. UNEQUIP_ITEM recebe payload.slot de 0 a 4. DISCARD_ITEM recebe payload.id e recusa itens equipados.
- GET_SKILLS retorna points e skills com id, name, description, level, prerequisite e unlocked. UNLOCK_SKILL recebe payload.id e valida requisitos no dispositivo.
- GET_STATUS inclui appearance e appearances com requisitos e disponibilidade. SET_APPEARANCE recebe payload.id e valida o desbloqueio.
- PAUSE_GAME e RESUME_GAME alteram a simulação.
- SET_BEHAVIOR recebe payload.profile de 0 a 3, na ordem agressivo, defensivo, tesouros, explorador.

Comandos desconhecidos retornam unsupported_command. Os identificadores correlacionam respostas. O protótipo não oferece deduplicação persistente. O PC deve consultar o estado após uma falha antes de repetir comandos.
