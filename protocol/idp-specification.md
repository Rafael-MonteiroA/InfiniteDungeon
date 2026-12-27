# IDP 1.0
USB CDC a 115200, JSON UTF-8 por linha. Requisições contêm type, requestId numérico e payload opcional. Respostas contêm type RESPONSE, requestId, success e data ou error.

## Consultas
- GET_STATUS / GET_CHARACTER retornam estado, versão, nível, sala, bioma, perfil, aparência e desbloqueios. Na versão 0.4 incluem mapX, mapY, roomType e requestedDoor.
- GET_INVENTORY retorna poções e itens com id, kind, name, rarity, power e equipped.
- GET_SKILLS retorna pontos e definições de habilidades.
- GET_MAP retorna tiles como string de linhas contíguas, width, height, x, y, type, doors, heroX, heroY, chest, chestX, chestY e enemies. Coordenadas de objetos são índices de tile. Tiles usam # para parede, P para pilar, ! para armadilha e ponto para piso.

## Comandos
- PAUSE_GAME / RESUME_GAME
- SET_BEHAVIOR com payload.profile de 0 a 3.
- EQUIP_ITEM / DISCARD_ITEM com payload.id. UNEQUIP_ITEM com payload.slot.
- UNLOCK_SKILL / SET_APPEARANCE com payload.id.
- SET_ROUTE com payload.door. Oeste=1, leste=2, norte=4, sul=8. O retorno oeste na espinha não é selecionável. O comando é aplicado após combate e coleta.

O dispositivo valida alterações. Comandos desconhecidos retornam unsupported_command.
