#pragma once
#include <Arduino.h>
namespace dungeon {
static const char MobilePage[] PROGMEM=R"HTML(<!doctype html>
<html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#352214">
<link rel="manifest" href="/manifest.webmanifest">
<link rel="icon" href="/icon.svg" type="image/svg+xml">
<title>Infinite Dungeon Mobile</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#21170f;color:#ead4ac;font:15px system-ui,sans-serif}
header{padding:16px 16px 10px;background:linear-gradient(#49301c,#2a1a10);border-bottom:2px solid #8d6534;position:sticky;top:0;z-index:2}
h1,h2,h3{font-family:Georgia,serif;color:#f0c779;margin:0 0 9px}h1{font-size:23px}h2{font-size:22px}h3{font-size:17px}
small,.muted{color:#c3a577}p{line-height:1.45;margin:8px 0 13px}.eyebrow{font-size:10px;letter-spacing:.17em;color:#d5a85c;font-weight:700}
main{padding:12px 12px 95px;max-width:850px;margin:auto}section,.card{background:repeating-linear-gradient(0deg,#352316,#352316 3px,#392719 4px);border:1px solid #765431;border-radius:8px;padding:14px;margin-bottom:12px}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(132px,1fr));gap:9px}.card{margin:0;padding:10px;overflow-wrap:anywhere}
button,select,input{font:inherit;color:#f1d49c;background:#49321f;border:1px solid #906936;border-radius:6px;padding:10px;max-width:100%}
button{cursor:pointer;font-weight:600;min-height:40px}button:disabled{opacity:.45;cursor:default}.primary{background:#94652a;color:#fff0c4}.danger{border-color:#bc6552;color:#ffc0a7}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}.bar{height:9px;border:1px solid #785336;background:#21170f;border-radius:6px;overflow:hidden}.bar i{display:block;background:#c85c45;height:100%}
nav{position:fixed;bottom:0;left:0;right:0;z-index:3;background:#2c1c12;border-top:2px solid #805a31;display:flex;overflow-x:auto;padding:5px 5px calc(5px + env(safe-area-inset-bottom));gap:3px}
nav button{flex:0 0 auto;display:flex;flex-direction:column;align-items:center;gap:2px;font-size:11px;padding:5px 9px;border-color:transparent;background:transparent;min-width:55px}
nav button b{font-size:19px}nav button.active{background:#59391e;border-color:#a67939;color:#ffe1a0}
#notice{font-size:13px;color:#eab77a}#error{color:#ffad91;white-space:pre-wrap}.portrait{width:68px;height:68px;image-rendering:pixelated;display:block;margin-bottom:8px}
canvas{width:100%;image-rendering:pixelated;border:1px solid #765431}label{display:block;margin:8px 0}input[type=checkbox]{width:auto}input:not([type=checkbox]),select{width:100%;margin-top:4px}
.pill{display:inline-block;border:1px solid #8a6435;border-radius:20px;padding:3px 9px;font-size:12px}.selected{border-color:#e0ad55}
</style></head><body>
<header><div class="eyebrow">INFINITE DUNGEON · MOBILE</div><h1 id="title">Jornada</h1><div id="notice">Conectando à LilyGO…</div></header>
<main><div id="error" role="alert"></div><div id="content"></div></main><nav id="nav" aria-label="Seções"></nav>
<script>
const pages=[['home','⚔','Jornada'],['map','▦','Mapa'],['gear','🎒','Itens'],['pets','🐾','Companheiros'],['relic','◆','Relíquias'],['skills','✦','Habilidades'],['shop','🏪','Mercado'],['hero','♙','Personagem'],['wifi','⌁','Wi-Fi']];
const classes=['','Guerreiro','Assassino','Mago'], weapons=['','Espada','Adagas','Cajado'];
const pets=['Nenhum','Guardião','Fagulha','Batedor'], petDesc=['','Cura 3 de vida a cada 5 segundos.','Acrescenta 2 de dano aos ataques.','Encontra 2 ouros extras por vitória.'];
const rarities=['Common','Uncommon','Rare','Epic','Legendary','Mythic','Secret','Cosmic'], rarityPt=['Comum','Incomum','Raro','Épico','Lendário','Mítico','Secreto','Cósmico'];
const families=['Guardião','Fúria','Prosperidade'];
let page='home',status={},inv={},map=null,skills=null,market=null,connection={},busy=false,timer=0,chosenClass=1;
const el=id=>document.getElementById(id);
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const btn=(label,cmd,p={},cls='')=>'<button class="'+cls+'" data-cmd="'+esc(cmd)+'" data-p="'+esc(JSON.stringify(p))+'">'+esc(label)+'</button>';
const section=(title,body)=>'<section><h2>'+esc(title)+'</h2>'+body+'</section>';
const card=(title,body)=>'<article class="card"><h3>'+esc(title)+'</h3>'+body+'</article>';
function petArt(n){const colors=['','#65bc91','#ef7842','#ddb64f'];return '<svg class="portrait" viewBox="0 0 32 32" shape-rendering="crispEdges" aria-label="Retrato"><path fill="#21170f" d="M0 0h32v32H0z"/><path fill="#49321f" d="M2 2h28v28H2z"/><path fill="'+colors[n]+'" d="M6 13h3V7h3v5h8V7h3v6h3v3h2v8h-3v4H8v-4H5v-8h1z"/><path fill="#ffe5a4" d="M10 14h10v2H10z"/><path fill="#251b18" d="M10 18h3v4h-3z M19 18h3v4h-3z"/></svg>';}
async function api(type,payload={}){
 const r=await fetch('/api',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({type,payload})});
 if(!r.ok)throw Error('Falha de comunicação');const j=await r.json();
 if(!j.success)throw Error(j.error||'Ação recusada');return j.data;
}
async function load(){
 status=await api('GET_STATUS');
 if(page==='gear'||page==='relic'||page==='shop')inv=await api('GET_INVENTORY');
 if(page==='map')map=await api('GET_MAP');
 if(page==='skills')skills=await api('GET_SKILLS');
 if(page==='shop')market=await api('GET_MARKET');
 if(page==='wifi')connection=await (await fetch('/connection')).json();
}
function navigation(){
 el('nav').innerHTML=pages.map(([id,icon,name])=>'<button data-page="'+id+'" class="'+(id===page?'active':'')+'"><b>'+icon+'</b>'+name+'</button>').join('');
 el('title').textContent=pages.find(p=>p[0]===page)[2];
}
function gearName(i){return i.kind===0?weapons[status.classId]||'Arma':i.name;}
function rarity(r){return rarityPt[rarities.indexOf(r)]||r;}
function render(){
 navigation();el('notice').textContent='● LilyGO conectada · '+Math.round(status.temperature||0)+' °C';
 let h='';
 if(status.characterRequired||page==='hero'){
  h+=section('Personagem','<p>Escolha uma classe para iniciar uma jornada. Uma nova jornada apaga o progresso anterior.</p><label>Classe<select id="classChoice">'+classes.slice(1).map((c,i)=>'<option value="'+(i+1)+'" '+(chosenClass===i+1?'selected':'')+'>'+c+'</option>').join('')+'</select></label><label><input id="newAfk" type="checkbox" checked> Iniciar com equipamentos 100% AFK</label><button class="primary" data-new="1">'+(status.characterRequired?'Iniciar jornada':'Nova jornada')+'</button>');
  if(status.characterRequired){el('content').innerHTML=h;return;}
 }
 if(page==='home'){
  h+=section(classes[status.classId]||'Personagem','<p>Nível '+status.level+' · Fase '+status.floor+' · '+esc(status.biome)+'</p><div class="bar"><i style="width:'+Math.max(0,Math.min(100,100*status.hp/status.maxHp))+'%"></i></div><p>Vida '+Math.round(status.hp)+' / '+status.maxHp+' · Ouro '+status.gold+' · Poções '+status.potions+'</p><div class="row">'+btn(status.paused?'Retomar':'Pausar',status.paused?'RESUME_GAME':'PAUSE_GAME',{},'primary')+'</div>');
  h+=section('Comportamento','<select id="profile">'+['Agressivo','Defensivo','Tesouros','Explorador'].map((n,i)=>'<option value="'+i+'" '+(i===status.profile?'selected':'')+'>'+n+'</option>').join('')+'</select>');
 }
 if(page==='map'&&map){
  h+=section('Mapa da sala','<p>'+esc(map.type)+' · '+map.x+', '+map.y+'</p><canvas id="mapCanvas"></canvas><div class="row">'+[[2,'Leste'],[4,'Norte'],[8,'Sul']].filter(([b])=>map.doors&b).map(([b,n])=>btn(n,'SET_ROUTE',{door:b})).join('')+'</div>');
 }
 if(page==='gear'){
  h+=section('Modo 100% AFK','<p>Equipa o maior poder por espaço e apaga peças inferiores. Empates usam raridade. Companheiros e relíquias ficam intactos.</p>'+btn(inv.autoGear?'Desativar':'Ativar', 'AFK_TOGGLE',{enabled:!inv.autoGear},'primary'));
  h+=section('Equipamentos','<div class="grid">'+(inv.items||[]).map(i=>card(gearName(i),'<span class="pill">'+esc(rarity(i.rarity))+'</span><p>Poder '+i.power+(i.equipped?' · Equipado':'')+'</p><div class="row">'+(!inv.autoGear?btn(i.equipped?'Retirar':'Equipar',i.equipped?'UNEQUIP_ITEM':'EQUIP_ITEM',i.equipped?{slot:i.kind}:{id:i.id}):'')+(!i.equipped?btn('Excluir','DISCARD_ITEM',{id:i.id},'danger'):'')+'</div>')).join('')+'</div>');
  h+=section('Descarte por raridade','<p>Usado quando o modo AFK está desligado.</p>'+rarityPt.map((n,i)=>'<label><input type="checkbox" class="rar" value="'+i+'" '+(inv.autoDiscardMask&(1<<i)?'checked':'')+'> '+n+'</label>').join('')+'<label><input id="bossFilter" type="checkbox" '+(inv.autoDiscardBoss?'checked':'')+'> Incluir chefes</label><button data-filter="1">Salvar filtro</button>');
 }
 if(page==='pets'){
  h+=section('Companheiros','<p>Chance de descoberta de 0,1% por sala. Derrote os monstros para recrutar.</p><div class="grid">'+pets.slice(1).map((n,i)=>{let id=i+1,owned=status.companionOwned&(1<<i);return card(n,petArt(id)+'<p>'+petDesc[id]+'</p>'+(owned?btn(status.companion===id?'Equipado':'Equipar','SET_COMPANION',{id}):'<small>Não encontrado</small>'));}).join('')+'</div>'+btn('Sem companheiro','SET_COMPANION',{id:0}));
 }
 if(page==='relic'){
  let rows=inv.relics||[];
  h+=section('Relíquias','<p>Recompensas de chefes especiais.</p>'+(inv.relicSlots||[0,0,0]).map((v,s)=>'<label>Espaço '+(s+1)+'<select class="relicSlot" data-slot="'+s+'"><option value="0">Vazio</option>'+rows.map(r=>'<option value="'+r.index+'" '+(v===r.index?'selected':'')+'>'+families[r.family]+' · '+esc(rarity(r.rarity))+'</option>').join('')+'</select></label>').join(''));
 }
 if(page==='skills'&&skills){
  h+=section('Habilidades','<p>Pontos disponíveis · '+skills.points+'</p><div class="grid">'+skills.skills.map(s=>card(s.name,'<small>Nível '+s.level+'</small><p>'+esc(s.description)+'</p>'+(s.unlocked?'<small>Desbloqueada</small>':btn('Desbloquear','UNLOCK_SKILL',{id:s.id})))).join('')+'</div>');
 }
 if(page==='shop'&&market){
  h+=section('Mercado','<p>Ouro · '+status.gold+'</p><div class="row">'+btn('Poção · '+market.potionPrice,'BUY_POTION')+btn('Equipamento · '+market.gearPrice,'BUY_GEAR')+'</div>');
  h+=section('Forja','<div class="grid">'+(inv.items||[]).map(i=>card(gearName(i),'<p>Poder '+i.power+'</p>'+btn('Melhorar','UPGRADE_GEAR',{id:i.id}))).join('')+'</div>');
  let options=(inv.items||[]).filter(i=>!i.equipped&&i.rarity!=='Cosmic').map(i=>'<option value="'+i.id+'">#'+i.id+' · '+esc(gearName(i))+' · '+esc(rarity(i.rarity))+'</option>').join('');
  h+=section('Fusão','<p>Consome três peças iguais em tipo e raridade e uma essência de elite.</p>'+[1,2,3].map(n=>'<label>Peça '+n+'<select class="fusion"><option value="0">Selecionar</option>'+options+'</select></label>').join('')+'<button data-fuse="1">Confirmar fusão</button>');
 }
 if(page==='wifi'){
  h+=section('Rede doméstica','<p>Conecte a placa à sua rede para usar o endereço local exibido abaixo.</p><p>'+esc(connection.ip||'Sem conexão à rede doméstica')+'</p><form id="wifiForm"><label>Nome da rede<input name="ssid" required maxlength="32"></label><label>Senha da rede<input name="pass" type="password" maxlength="63"></label><button class="primary">Salvar conexão</button></form><p>O acesso direto pela rede InfiniteDungeon continua disponível.</p>');
 }
 el('content').innerHTML=h;
 if(page==='map'&&map)drawMap();
}
function drawMap(){
 let c=el('mapCanvas');if(!c)return;c.width=map.width*16;c.height=map.height*16;let ctx=c.getContext('2d');
 Array.from(map.tiles).forEach((t,i)=>{ctx.fillStyle=t==='#'?'#625268':t==='P'?'#8b7893':t==='!'?'#9d5041':'#352c3c';ctx.fillRect(i%map.width*16,Math.floor(i/map.width)*16,15,15);});
 const dot=(x,y,color,r)=>{ctx.fillStyle=color;ctx.beginPath();ctx.arc(x*16+8,y*16+8,r,0,Math.PI*2);ctx.fill();};
 if(map.chest)dot(map.chestX,map.chestY,'#eab759',5);
 if(map.companion)dot(map.companionX,map.companionY,'#a2ef80',5);
 map.enemies.forEach(e=>dot(e.x,e.y,'#ef7272',4));dot(map.heroX,map.heroY,'#8cdeed',6);
}
async function refresh(force=false){
 if(busy)return;busy=true;
 try{await load();el('error').textContent='';
  if(force||!['gear','hero','wifi','relic','shop'].includes(page)||!el('content').contains(document.activeElement))render();
 }catch(e){el('error').textContent='Falha na conexão: '+e.message;el('notice').textContent='Reconectando…';}
 finally{busy=false;}
}
async function act(cmd,p){
 if(busy)return;
 if(['DISCARD_ITEM','RESET_CHARACTER','NEW_CHARACTER'].includes(cmd)&&!confirm('Esta ação é permanente. Confirmar?'))return;
 if(cmd==='AFK_TOGGLE'){if(p.enabled&&!confirm('Ativar AFK e excluir equipamentos inferiores permanentemente?'))return;cmd='SET_AUTO_GEAR';p={enabled:p.enabled,confirmed:true};}
 busy=true;
 try{await api(cmd,p);await load();el('error').textContent='';render();}
 catch(e){el('error').textContent=e.message;}
 finally{busy=false;}
}
document.addEventListener('click',e=>{
 let b=e.target.closest('button');if(!b)return;
 if(b.dataset.page){page=b.dataset.page;el('content').innerHTML='';navigation();void refresh(true);}
 if(b.dataset.cmd)void act(b.dataset.cmd,JSON.parse(b.dataset.p||'{}'));
 if(b.dataset.new){if(!status.characterRequired&&!confirm('Apagar o personagem atual e iniciar uma nova jornada?'))return;chosenClass=Number(el('classChoice').value);let p={classId:chosenClass,autoGear:el('newAfk').checked,confirmation:'APAGAR'};void act(status.characterRequired?'CREATE_CHARACTER':'NEW_CHARACTER',p);}
 if(b.dataset.filter){let mask=0;document.querySelectorAll('.rar:checked').forEach(x=>mask|=1<<Number(x.value));void act('SET_AUTO_DISCARD',{mask,includeBoss:el('bossFilter').checked,purgeExisting:false});}
 if(b.dataset.fuse){let ids=Array.from(document.querySelectorAll('.fusion')).map(x=>Number(x.value));if(new Set(ids).size!==3||ids.includes(0)){el('error').textContent='Selecione três peças diferentes.';return;}if(confirm('Consumir as três peças e uma essência?'))void act('FUSE_GEAR',{a:ids[0],b:ids[1],c:ids[2]});}
});
document.addEventListener('change',e=>{
 let t=e.target;
 if(t.id==='classChoice')chosenClass=Number(t.value);
 if(t.id==='profile')void act('SET_BEHAVIOR',{profile:Number(t.value)});
 if(t.classList.contains('relicSlot'))void act('EQUIP_RELIC',{slot:Number(t.dataset.slot),index:Number(t.value)});
});
document.addEventListener('submit',async e=>{
 if(e.target.id!=='wifiForm')return;e.preventDefault();let f=new FormData(e.target);
 try{let r=await fetch('/network',{method:'POST',body:new URLSearchParams(f)});el('error').textContent=await r.text();}catch(err){el('error').textContent=err.message;}
});
navigation();void refresh(true);setInterval(()=>void refresh(),3000);
</script></body></html>)HTML";
}
