#pragma once
#include <Arduino.h>
static const char WifiSetupPage[] PROGMEM=R"HTML(<!doctype html>
<html lang="pt-BR"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Infinite Dungeon</title><style>
body{background:#24170e;color:#f0d7a5;font:16px system-ui;margin:0;padding:20px}main{max-width:460px;margin:auto}
h1{font: bold 27px Georgia;color:#edbd63}label{display:block;margin:14px 0 4px}input,select,button{box-sizing:border-box;width:100%;padding:11px;border:1px solid #946c35;border-radius:6px;background:#402b1a;color:#f5dfb7;font:inherit}
button{margin-top:20px;background:#e0ad52;color:#26180c;font-weight:bold}p{color:#d1b484;line-height:1.4}
</style></head><body><main><h1>Infinite Dungeon</h1><p>Configure a rede e a pool. Os dados ficam na memoria da placa.</p>
<form action="/save" method="post"><input type="hidden" name="token" value="%TOKEN%">
<label>Nome da rede Wi-Fi</label><input name="ssid" maxlength="32" required autocomplete="off">
<label>Senha do Wi-Fi</label><input name="wifiPass" type="password" maxlength="63" autocomplete="new-password">
<label>Servidor da pool</label><input name="host" value="pool.nerdminers.org" maxlength="120" required>
<label>Porta</label><input name="port" type="number" min="1" max="65535" value="3333" required>
<label>Conexao</label><select name="tls"><option value="0" selected>TCP (pool para micro-mineradores)</option><option value="1">TLS verificado</option></select>
<label>Endereco publico BTC e worker</label><input name="user" placeholder="endereco.worker" maxlength="128" required autocomplete="off">
<label>Senha do worker</label><input name="poolPass" value="x" type="password" maxlength="64" autocomplete="new-password">
<p>Use somente o endereco publico. Nunca informe chave privada ou frase-semente.</p>
<p>Ao conectar ao Wi-Fi, o modo 100% AFK é ativado. Ele gasta ouro, essências e pontos de habilidade em melhorias e pode excluir equipamentos inferiores. Relíquias e companheiros são preservados.</p>
<button type="submit">Salvar e iniciar</button></form></main></body></html>)HTML";
