# Certificados TLS

`firmware/src/TlsRoots.h` contém certificados públicos selecionados do pacote
certifi (Mozilla CA certificate bundle), versão 2026.11.20. O arquivo
[certifi-LICENSE.txt](certifi-LICENSE.txt) contém a licença distribuída com o pacote.
As raízes são usadas para validar o servidor TLS da pool. Atualize a seleção
quando necessário e revise a licença e a cadeia de confiança.
