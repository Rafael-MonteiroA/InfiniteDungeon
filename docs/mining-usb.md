# Mineração USB experimental

## Pelo Companion Windows

Baixe o arquivo `Infinite-Dungeon-Companion-0.9.11-windows-x64.zip` na
[versão 0.9.11](https://github.com/Rafael-MonteiroA/InfiniteDungeon/releases/tag/v0.9.11).
Extraia o ZIP e abra o executável. O Windows precisa do Microsoft WebView2 Runtime.
O firmware da LilyGO deve ser 0.9.10 ou posterior.

1. Feche o minerador USB antigo e qualquer outro programa que use a porta serial.
2. Conecte a LilyGO pelo cabo de dados, selecione A na tela inicial e conecte a porta no Companion.
3. Abra **Mineração** no menu lateral. Informe a URL Stratum, o identificador da sua pool e a senha do worker, se exigida.
4. Clique em **Iniciar mineração**. As demais seções do Companion continuam disponíveis na mesma conexão USB.
5. Para encerrar, clique em **Parar mineração** ou desconecte a placa no Companion.

As configurações do painel ficam na memória da sessão e não são gravadas no projeto.
O painel mostra a taxa, a temperatura e as shares aceitas ou rejeitadas.
Uma falha de conexão interrompe a sessão e exibe um erro. Verifique os dados e inicie novamente.
Se a placa ficar desconectada do aplicativo, o firmware interrompe o cálculo após cerca de 10 segundos.

## Pela linha de comando

As instruções abaixo são para uso independente do Companion. A porta USB deve ficar livre.

A LilyGO T-Display S3 calcula os nonces SHA256d. O programa no computador recebe trabalhos da pool Stratum, prepara os cabeçalhos, encaminha os trabalhos por USB e verifica resultados antes de enviá-los à pool. O PC participa da comunicação e da preparação dos trabalhos, sem executar a busca de nonces. A placa precisa permanecer conectada ao PC durante a mineração USB. O jogo continua rodando na placa.

## Requisitos

- LilyGO T-Display S3 padrão e cabo USB de dados.
- Python 3 e o pacote pyserial.
- Firmware do projeto, versão 0.9.10 ou posterior.
- Endereço Stratum e identificador de trabalho ou pagamento aceitos pela pool. Consulte as instruções da pool para configurar sua própria carteira.

## Preparação no Windows

Na pasta raiz do repositório, instale o PlatformIO e grave o firmware conforme a seção Firmware do README. Feche o Companion e qualquer programa que esteja usando a porta serial antes de gravar ou minerar. Na tela inicial da placa, pressione A para selecionar USB. Sem seleção, o modo salvo inicia após 30 segundos.

Crie um ambiente Python e instale a dependência.

```powershell
py -m venv .venv
.\.venv\Scripts\python.exe -m pip install pyserial
.\.venv\Scripts\python.exe -m serial.tools.list_ports
```

Substitua os valores de exemplo abaixo pela porta, URL e identificador fornecidos pela sua pool. A URL deve incluir o esquema e a porta. Não use a chave privada ou a frase-semente. O identificador costuma ser um endereço público com um nome de worker, conforme a pool.

```powershell
.\.venv\Scripts\python.exe scripts/usb-miner.py --port COM5 --pool "stratum+ssl://HOST:PORTA" --user "SEU_IDENTIFICADOR" --password "x"
```

Para pools que exigem TCP sem TLS, use `stratum+tcp://HOST:PORTA`. Prefira TLS quando disponível. No Linux e macOS, use o Python do ambiente em `.venv/bin/python` e a porta serial correspondente.

Use `--help` para ver os parâmetros. Pressione Ctrl+C para parar. O programa solicita a parada na placa ao encerrar. Se a comunicação cair, o firmware interrompe o trabalho após cerca de 10 segundos sem heartbeat.

## Desempenho e temperatura

O firmware usa uma tarefa no núcleo 0 para o cálculo, com limite aproximado de 10.000 hashes por segundo. O núcleo do jogo continua responsável pela interface. A taxa real depende da carga e da temperatura. A medição publicada de cerca de 9,95 kH/s veio de um teste local de 13 segundos e não comprova estabilidade prolongada.

O firmware pausa o cálculo a 55 °C e retoma a 50 °C ou menos. A leitura é interna ao chip e pode diferir da temperatura da superfície. Use ventilação adequada e acompanhe a placa, especialmente nas primeiras sessões. Se ela aquecer excessivamente, interrompa o processo e deixe-a esfriar.

A tela mostra H/s e temperatura enquanto o cálculo está ativo. O terminal mostra a taxa e a temperatura periodicamente. O script é experimental e a compatibilidade depende da implementação Stratum da pool.

## Problemas comuns

- **Porta ocupada** — desconecte ou feche o Companion e encerre outros programas que usam a porta.
- **Porta não encontrada** — confira o cabo de dados e liste as portas novamente.
- **Sem hashes** — selecione A na inicialização, confira a versão do firmware e procure mensagens de pausa térmica ou de conexão.
- **Sem shares** — a dificuldade da pool pode ser alta demais para essa taxa. A espera pode ser muito longa e não há garantia de pagamento.
- **Falha de autorização** — confira o identificador, a senha de worker e o endereço com a documentação da pool.

Não publique suas configurações pessoais. O projeto não precisa de chaves privadas e não inclui uma carteira de pagamento padrão.
