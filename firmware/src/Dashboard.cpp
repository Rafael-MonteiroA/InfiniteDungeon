#include "Dashboard.h"
#include "Diagnostics.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_system.h>
#include <memory>
namespace dungeon {
namespace {
std::unique_ptr<WebServer> server;
portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
DashboardAccess accessInfo{};
const char page[] PROGMEM=R"HTML(<!doctype html><html lang="pt-BR"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Infinite Dungeon</title><style>
*{box-sizing:border-box}body{margin:0;background:#21170e;color:#efdbb5;font:16px system-ui}
main{max-width:780px;margin:auto;padding:18px}h1,h2{font-family:Georgia;color:#e8ba65}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(135px,1fr));gap:10px}
article,section{background:#382619;border:1px solid #76552e;border-radius:9px;padding:14px;margin-bottom:10px}
b{display:block;font-size:24px;color:#f0ca7a}small,p{color:#c9ae80}#error{color:#ffaaa3}
canvas{display:block;width:100%;height:auto;background:#281b11;border-radius:5px;margin:8px 0}
</style></head><body><main><small>INFINITE DUNGEON</small><h1>Painel da LilyGO</h1>
<p id="connection">Conectando...</p><div class="grid">
<article><small>Hash</small><b id="rate">—</b></article>
<article><small>Temperatura</small><b id="temp">—</b></article>
<article><small>Tempo ligada</small><b id="uptime">—</b></article>
<article><small>Sessão de mineração</small><b id="session">—</b></article>
<article><small>Tempo minerando no boot</small><b id="miningTime">—</b></article>
<article><small>Memória livre</small><b id="heap">—</b></article></div>
<section><h2>Personagem</h2><p id="hero">—</p></section>
<section><h2>Histórico de 24 horas</h2><small>Hash médio a cada 5 minutos</small>
<canvas id="hashChart" width="640" height="180" aria-label="Gráfico de hash"></canvas>
<small>Temperatura média a cada 5 minutos</small>
<canvas id="tempChart" width="640" height="180" aria-label="Gráfico de temperatura"></canvas>
<p id="historyInfo">Carregando histórico...</p></section>
<section><h2>Registro de falhas</h2><ul id="events"></ul></section>
<section><h2>Pool Wi-Fi</h2><p id="pool">—</p></section>
<section><h2>Memória</h2><p id="memory">—</p></section>
<section><h2>Relatório das últimas 24 horas</h2><p id="daily">—</p></section>
<p id="error" role="alert"></p>
<script>
const el=id=>document.getElementById(id);
function duration(ms){let s=Math.floor(ms/1000);return Math.floor(s/3600)+'h '+Math.floor(s%3600/60)+'m'}
function chart(id,values,unit,times){let c=el(id),x=c.getContext('2d'),w=c.width,h=c.height;
x.clearRect(0,0,w,h);x.font='14px system-ui';x.fillStyle='#c9ae80';
let v=values.filter(Number.isFinite);if(!v.length){x.fillText('Sem amostras',18,30);return}
let lo=Math.min(...v),hi=Math.max(...v);if(hi===lo){lo-=1;hi+=1}
let left=80,top=15,bottom=h-24,right=w-12;
for(let i=0;i<=3;i++){let y=top+(bottom-top)*i/3;x.strokeStyle='#60482b';x.beginPath();x.moveTo(left,y);x.lineTo(right,y);x.stroke();x.fillText((hi-(hi-lo)*i/3).toFixed(1),4,y+5)}
x.strokeStyle='#e8ba65';x.lineWidth=2;x.beginPath();let started=false;
let timed=times.length>1&&times.every((t,i)=>t>=1700000000&&(!i||t>times[i-1]));
values.forEach((n,i)=>{if(!Number.isFinite(n)){started=false;return}
if(timed&&i&&times[i]-times[i-1]>450)started=false;
let fraction=timed?(times[i]-times[0])/(times[times.length-1]-times[0]):i/Math.max(1,values.length-1);
let px=left+(right-left)*fraction,py=bottom-(bottom-top)*(n-lo)/(hi-lo);
if(started)x.lineTo(px,py);else{x.moveTo(px,py);started=true} });x.stroke();x.fillText(unit,left,h-4)}
async function historyRefresh(){try{let r=await fetch('/api/history',{cache:'no-store'});if(!r.ok)throw Error();
let p=await r.json(),times=p.map(a=>a[0]);chart('hashChart',p.map(a=>a[1]),'H/s',times);chart('tempChart',p.map(a=>a[2]),'°C',times);
let stamp=t=>t>=1700000000?new Date(t*1000).toLocaleString('pt-BR'):'sem horário';
el('historyInfo').textContent=p.length+' amostras de 5 min · '+(p.length?stamp(times[0])+' até '+stamp(times[times.length-1]):'aguardando primeira amostra')+'.';}
catch(e){el('historyInfo').textContent='Histórico indisponível.'}setTimeout(historyRefresh,60000)}
function eventTime(t,up){return t>=1700000000?new Date(t*1000).toLocaleString('pt-BR'):'Boot + '+up+' s'}
async function eventRefresh(){try{let r=await fetch('/api/events',{cache:'no-store'});if(!r.ok)throw Error();
let events=await r.json(),list=el('events');list.replaceChildren();
if(!events.length){let li=document.createElement('li');li.textContent='Nenhuma falha registrada.';list.append(li)}
events.forEach(e=>{let li=document.createElement('li');li.textContent=eventTime(e.epoch,e.uptime)+' · '+e.name+' ×'+e.count;list.append(li)});
}catch(e){el('events').textContent='Registro indisponível.'}setTimeout(eventRefresh,30000)}
async function dailyRefresh(){try{let r=await fetch('/api/daily',{cache:'no-store'});if(!r.ok)throw Error();
let d=await r.json();el('daily').textContent=!d.clockReady?'Aguardando sincronização do relógio.':
'Cobertura '+duration(d.observedSeconds*1000)+' · Minerando '+duration(d.hashingSeconds*1000)+
' · Hash médio '+Math.round(d.averageRate)+' H/s · Shares '+d.accepted+' aceitas / '+d.rejected+' rejeitadas · Falhas '+d.failures+
(d.hasTemperature?' · Temperatura média '+d.averageTemperature.toFixed(1)+' °C ('+d.minimumTemperature.toFixed(1)+'–'+d.maximumTemperature.toFixed(1)+')':'')+
' · Valores aproximados nas bordas de hora.';
}catch(e){el('daily').textContent='Relatório indisponível.'}setTimeout(dailyRefresh,60000)}
async function refresh(){try{let r=await fetch('/api/status',{cache:'no-store'});if(!r.ok)throw Error();
let d=await r.json();el('rate').textContent=d.rate.toLocaleString('pt-BR')+' H/s';
el('temp').textContent=Number.isFinite(d.temperature)?d.temperature.toFixed(1)+' °C':'—';el('uptime').textContent=duration(d.uptimeMs);
el('session').textContent=d.sessionActive?duration(d.sessionMs):'Parada';el('miningTime').textContent=duration(d.miningMs);
el('pool').textContent=(d.poolConnected?'Conectada':'Desconectada')+' · Dificuldade '+(d.difficulty||'—')+' · Aceitas '+d.accepted+' · Rejeitadas '+d.rejected;
el('heap').textContent=Math.round(d.heap/1024)+' KB';
el('memory').textContent='Mínimo livre: '+Math.round(d.minimumHeap/1024)+' KB · Maior bloco interno: '+Math.round(d.largestHeap/1024)+' KB · PSRAM livre: '+Math.round(d.freePsram/1024)+' / '+Math.round(d.totalPsram/1024)+' KB';
el('hero').textContent='Nível '+d.level+' · Fase '+d.floor+' · Vida '+Math.round(d.hp)+'/'+Math.round(d.maxHp)+' · Vitórias '+d.kills+(d.paused?' · Pausado':'');
el('connection').textContent='Atualizado agora';el('error').textContent='';}
catch(e){el('connection').textContent='Sem resposta da placa';el('error').textContent='Confira a rede local.';}
setTimeout(refresh,3000)}refresh();historyRefresh();eventRefresh();dailyRefresh();
</script></main></body></html>)HTML";
bool authorized() {
 if(server->authenticate("admin",accessInfo.password)) return true;
 server->requestAuthentication(BASIC_AUTH,"Infinite Dungeon");return false;
}
void statusResponse() {
 if(!authorized())return;
 auto s=diagnosticsSnapshot();JsonDocument d;
 d["uptimeMs"]=s.uptimeMs;d["rate"]=s.rate;d["temperature"]=s.temperature;
 d["sessionMs"]=s.sessionMs;d["miningMs"]=s.miningMs;d["sessionActive"]=s.sessionActive;d["hashing"]=s.hashing;
 d["poolConnected"]=s.poolConnected;d["difficulty"]=s.difficulty;d["accepted"]=s.accepted;d["rejected"]=s.rejected;
 d["heap"]=s.heap;d["minimumHeap"]=s.minimumHeap;d["level"]=s.level;d["floor"]=s.floor;
 d["largestHeap"]=s.largestHeap;d["totalHeap"]=s.totalHeap;d["freePsram"]=s.freePsram;d["totalPsram"]=s.totalPsram;
 d["kills"]=s.kills;d["hp"]=s.hp;d["maxHp"]=s.maxHp;d["paused"]=s.paused;
 String body;serializeJson(d,body);server->sendHeader("Cache-Control","no-store");
 server->send(200,"application/json",body);
}
void historyResponse() {
 if(!authorized())return;
 // Only the Wi-Fi task serves requests, so this buffer can be reused safely.
 static HistoryPoint points[HistoryCapacity];
 size_t count=diagnosticsHistory(points,HistoryCapacity);
 server->sendHeader("Cache-Control","no-store");
 server->setContentLength(CONTENT_LENGTH_UNKNOWN);
 server->send(200,"application/json","");
 server->sendContent("[");
 char row[80],chunk[640];size_t used=0;
 for(size_t i=0;i<count;i++) {
  const auto &p=points[i];
  if(p.temperatureDeci==INT16_MIN) snprintf(row,sizeof(row),"%s[%lu,%lu,null]",i?",":"",(unsigned long)p.epoch,(unsigned long)p.rate);
  else snprintf(row,sizeof(row),"%s[%lu,%lu,%.1f]",i?",":"",(unsigned long)p.epoch,(unsigned long)p.rate,p.temperatureDeci/10.0);
  size_t len=strlen(row);
  if(used+len>=sizeof(chunk)) {chunk[used]=0;server->sendContent(chunk);used=0;}
  memcpy(chunk+used,row,len);used+=len;
 }
 if(used){chunk[used]=0;server->sendContent(chunk);}
 server->sendContent("]");server->sendContent("");
}
void eventsResponse() {
 if(!authorized())return;
 static DiagnosticEvent events[EventCapacity];
 size_t n=diagnosticsEvents(events,EventCapacity);JsonDocument doc;
 JsonArray rows=doc.to<JsonArray>();
 for(size_t i=0;i<n;i++) {
  JsonObject row=rows.add<JsonObject>();row["epoch"]=events[i].epoch;
  row["uptime"]=events[i].uptimeSeconds;row["count"]=events[i].count;
  row["name"]=diagnosticsEventName(events[i].code);
 }
 String body;serializeJson(doc,body);server->sendHeader("Cache-Control","no-store");
 server->send(200,"application/json",body);
}
void dailyResponse() {
 if(!authorized())return;
 auto r=diagnosticsDailyReport();JsonDocument d;
 d["clockReady"]=r.clockReady;d["observedSeconds"]=r.observedSeconds;
 d["hashingSeconds"]=r.hashingSeconds;d["accepted"]=r.accepted;d["rejected"]=r.rejected;
 d["failures"]=r.failures;d["averageRate"]=r.averageRate;d["hasTemperature"]=r.hasTemperature;
 d["averageTemperature"]=r.averageTemperature;d["minimumTemperature"]=r.minimumTemperature;
 d["maximumTemperature"]=r.maximumTemperature;
 String body;serializeJson(d,body);server->sendHeader("Cache-Control","no-store");
 server->send(200,"application/json",body);
}
}
void dashboardBegin() {
 if(server || WiFi.status()!=WL_CONNECTED)return;
 const char alphabet[]="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
 DashboardAccess a{};a.ready=true;
 for(unsigned i=0;i<12;i++)a.password[i]=alphabet[esp_random()%(sizeof(alphabet)-1)];
 strlcpy(a.address,WiFi.localIP().toString().c_str(),sizeof(a.address));
 portENTER_CRITICAL(&mux);accessInfo=a;portEXIT_CRITICAL(&mux);
 server.reset(new WebServer(80));
 server->on("/",HTTP_GET,[](){
  if(!authorized())return;
  server->sendHeader("Cache-Control","no-store");
  server->send_P(200,"text/html; charset=utf-8",page);
 });
 server->on("/api/status",HTTP_GET,statusResponse);
 server->on("/api/history",HTTP_GET,historyResponse);
 server->on("/api/events",HTTP_GET,eventsResponse);
 server->on("/api/daily",HTTP_GET,dailyResponse);
 server->onNotFound([](){server->send(404,"text/plain","Not found");});
 server->begin();
}
void dashboardPoll() {if(server)server->handleClient();}
void dashboardStop() {
 if(server){server->stop();server.reset();}
 portENTER_CRITICAL(&mux);accessInfo=DashboardAccess{};portEXIT_CRITICAL(&mux);
}
DashboardAccess dashboardAccess() {
 portENTER_CRITICAL(&mux);auto copy=accessInfo;portEXIT_CRITICAL(&mux);return copy;
}
}
