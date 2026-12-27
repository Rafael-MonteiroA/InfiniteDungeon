# Mineração independente por Wi-Fi

O firmware 0.9.12 permite que a LilyGO execute o jogo e se conecte diretamente a uma pool Stratum V1. Após configurar, basta alimentar a placa por USB com um carregador ou power bank. A rede Wi-Fi precisa ter acesso à internet.

## Primeira configuração

1. Ligue a LilyGO e pressione **B** na tela inicial para escolher Wi-Fi.
2. Sem configuração salva, a placa cria uma rede `InfiniteDungeon-XXXX`. A tela mostra o nome, a senha temporária e o endereço da página.
3. Conecte o celular a essa rede. Se o celular avisar que ela não tem internet, mantenha a conexão.
4. Abra no navegador o endereço mostrado na placa, normalmente `http://192.168.4.1`.
5. Informe o nome e a senha da sua rede doméstica, o servidor e a porta da pool, o identificador público de pagamento e a senha do worker.
6. Toque em **Salvar e iniciar**. A placa reinicia e tenta conectar. Escolha B novamente ou aguarde o modo padrão salvo após 30 segundos.

Para a Public Pool solo, o servidor é `public-pool.io`, a porta TLS é `4333` e o identificador segue o formato `SEU_ENDERECO_BTC.NOME_DO_WORKER`. A senha do worker pode ser `x`. Confira os dados na [página oficial](https://web.public-pool.io/). Use somente o endereço público de pagamento. Nunca informe chave privada ou frase-semente.

## Uso e manutenção

- **A** seleciona USB para usar o Companion no PC. **B** seleciona Wi-Fi independente. A última escolha fica salva como padrão.
- Para alterar a configuração Wi-Fi, segure **B** por três segundos durante o jogo no modo Wi-Fi. A mineração é interrompida e a página de configuração é aberta.
- A tela mostra H/s e a temperatura interna. A mineração pausa a 55 °C e retoma a 50 °C ou menos.
- A placa verifica o certificado TLS com um conjunto de autoridades certificadoras incluído no firmware. Servidores com outras autoridades podem falhar na validação. TCP sem TLS está disponível na configuração e transmite os dados sem criptografia.
- Se a rede ou a pool cair, a placa tenta reconectar. Falhas de horário, TLS e autorização aparecem na tela. TLS depende de sincronização de horário pela internet.
- O modo Wi-Fi independente desativa a comunicação USB com o Companion. Escolha A para voltar ao aplicativo de PC.

As credenciais ficam na memória NVS da placa. A rede de configuração usa uma senha aleatória por sessão. Evite compartilhar a senha exibida e configure a placa em local confiável. O firmware não inclui uma carteira ou senha pessoal.

O código Wi-Fi foi compilado e a criação do ponto de acesso foi testada na LilyGO. A conexão à rede doméstica e à pool depende da configuração fornecida pelo usuário. A taxa de hash e a temperatura com Wi-Fi ativo ainda precisam ser medidas em uso prolongado.
