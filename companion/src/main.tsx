import React,{useEffect,useState,useRef} from 'react';
import {createRoot} from 'react-dom/client';
import {invoke} from '@tauri-apps/api/core';
import {Gallery,FieldGuide} from './Gallery';
import {HeroArt} from './PixelArt';
import {DungeonMap,DungeonSnapshot} from './DungeonMap';
import {SkillTree,Skills} from './SkillTree';
import {Market,MarketData} from './Market';
import {ItemEnchant} from './ItemEnchant';
import {AutoDiscard} from './AutoDiscard';
import {AutoGear} from './AutoGear';
import {MiningPanel} from './MiningPanel';
import {HistoryPanel} from './HistoryPanel';
import {MonitorPanel} from './MonitorPanel';
import {CreateCharacter,CompanionSelect,Relics} from './AdventureSystems';
import {Fusion} from './Fusion';
import './style.css';
import './rpg.css';
import './atelier.css';
import './polish.css';
type Appearance={id:number,name:string,requirement:string,unlocked:boolean};
type Status={level:number,hp:number,maxHp:number,xp:number,room:number,gold:number,kills:number,deaths:number,potions:number,paused:boolean,saveFailed?:boolean,saveError?:string,workshopRevision?:number,skillPoints?:number,state:string,profile:number,biome:string,firmware?:string,floor?:number,chapter?:number,bestFloor?:number,bossKills?:number,appearance?:number,appearances?:Appearance[],roomType?:string,requestedDoor?:number,classId?:number,companion?:number,companionOwned?:number,companionLevels?:number[],companionGear?:number[],companionMissions?:number[],portalShards?:number,companionMaterials?:number,companionAccessories?:number[],companionAccessory?:number[],foundCompanion?:number,essence?:number,characterRequired?:boolean,specialBoss?:boolean};
type Gear={id:number,kind:number,name:string,rarity:string,power:number,effectivePower?:number,equipped:boolean,upgradePrice?:number,
 affix?:number,gem?:number,set?:number,forged?:boolean,enchantChance?:number,gemChance?:number};
type Inventory={potions:number,items:Gear[],fragments?:number,capacity?:number,totalItems?:number,pendingBossLoot?:Gear,pendingBossCount?:number,autoDiscardMask?:number,autoDiscardBoss?:boolean,autoDiscarded?:number,autoGear?:boolean,relics?:{index:number,family:number,rarity:string,count:number}[],relicSlots?:number[]};
const pages=[
 {id:'home',label:'Visão geral',icon:'M3 10l9-7 9 7v10H3z'},
 {id:'character',label:'Personagem',icon:'M12 3a4 4 0 1 0 0 8 4 4 0 0 0 0-8z M4 21v-3a8 8 0 0 1 16 0v3z'},
 {id:'companions',label:'Companheiros',icon:'M5 12l-2-6 6 3 3-2 3 2 6-3-2 6v5l-7 4-7-4z'},
 {id:'map',label:'Mapa',icon:'M3 5l6-2 6 3 6-2v15l-6 2-6-3-6 2z M9 3v15 M15 6v15'},
 {id:'inventory',label:'Inventário',icon:'M4 8h16v13H4z M8 8V5l4-2 4 2v3 M4 13h16'},
 {id:'relics',label:'Relíquias',icon:'M12 3l8 8-8 10-8-10z M4 11h16 M12 3l-3 8 3 10 3-10z'},
 {id:'journey',label:'Jornada',icon:'M6 3h12v18H6z M9 8h6 M9 12h6 M9 16h4'},
 {id:'skills',label:'Habilidades',icon:'M12 3v6 M5 15l7-6 7 6 M3 15h4v5H3z M17 15h4v5h-4z M10 2h4v5h-4z'},
 {id:'market',label:'Mercado e forja',icon:'M3 9h18l-2-5H5z M5 9v11h14V9 M9 20v-7h6v7'},
 {id:'mining',label:'Mineração',icon:'M5 5l4-2 12 12-3 3z M15 4l4 4 M3 21l10-10'},
 {id:'history',label:'Histórico',icon:'M3 20h18 M5 16l5-6 4 3 6-9'},
 {id:'monitor',label:'Monitor da placa',icon:'M3 12h4l3-7 4 14 3-7h4'},
 {id:'looks',label:'Aparências',icon:'M8 3h8l2 5-3 3v10H9V11L6 8z'}
] as const;
type Page=typeof pages[number]['id'];
const navGroups:{label:string,ids:Page[]}[]=[
 {label:'Jornada',ids:['home','character','companions','map','inventory','relics','journey','skills','looks']},
 {label:'Oficina',ids:['market']},
 {label:'Sistema',ids:['mining','history','monitor']}
];
function hasBulkPotions(version?:string){const v=version?.split('.').map(Number);return !!v&&(v[0]>0||v[1]>9||(v[1]===9&&v[2]>=23));}
function hasMarket(version?:string){const parts=version?.split('.').map(Number);return !!parts&&(parts[0]>0||(parts[0]===0&&parts[1]>=7));}
function hasExpeditions(version?:string){const parts=version?.split('.').map(Number);return !!parts&&(parts[0]>0||(parts[0]===0&&parts[1]>=8));}
function hasCharacterCreation(version?:string){const v=version?.split('.').map(Number);return !!v&&(v[0]>0||v[1]>9||(v[1]===9&&v[2]>=1));}
function Icon({path}:{path:string}){return <svg className="nav-icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="1.6" strokeLinecap="round" strokeLinejoin="round" aria-hidden="true"><path d={path}/></svg>;}
function Crest(){return <img src="/logo.png" alt="" aria-hidden="true" className="crest"/>;}
function App(){
 const [page,setPage]=useState<Page>('home');
 const [ports,setPorts]=useState<string[]>([]),[port,setPort]=useState(''),[active,setActive]=useState(false);
 const [linkState,setLinkState]=useState<'offline'|'connecting'|'online'|'reconnecting'>('offline');
 const [status,setStatus]=useState<Status|null>(null),[error,setError]=useState('');
 const [notice,setNotice]=useState('');
 const [inventory,setInventory]=useState<Inventory|null>(null),[skills,setSkills]=useState<Skills|null>(null);
 const [market,setMarket]=useState<MarketData|null>(null);
 const [confirmReset,setConfirmReset]=useState(false),[resetText,setResetText]=useState(''),[resetting,setResetting]=useState(false);
 const [map,setMap]=useState<DungeonSnapshot|null>(null);
 const actionBusy=useRef(false),revision=useRef(0),pageRef=useRef(page);
 const dirty=useRef({inventory:false,skills:false,market:false});
 pageRef.current=page;
 async function scan(){try{setPorts(await invoke<string[]>('ports'));}catch(e){setError(String(e));}}
 async function send<T=Status>(command:string,payload:object={}){
  const r=await invoke<{success:boolean,data:T,error?:string}>('request',{port,command,payload});
  if(!r.success)throw Error(r.error||'Comando recusado');return r.data;
 }
 async function loadInventory():Promise<Inventory>{
  const first=await send<Inventory>('GET_INVENTORY',{offset:0});
  if(first.totalItems===undefined)return first;
  const items=[...first.items];
  for(let offset=16;offset<first.totalItems;offset+=16){
   const part=await send<Inventory>('GET_INVENTORY',{offset});items.push(...part.items);
  }
  return {...first,items:[...new Map(items.map(i=>[i.id,i])).values()]};
 }
 function connect(){setLinkState('connecting');setActive(true);setError('');}
 function disconnect(){revision.current++;setActive(false);setLinkState('offline');setStatus(null);setInventory(null);setSkills(null);setMarket(null);setMap(null);setError('');void invoke('disconnect').catch(()=>{});}
 useEffect(()=>{void scan();},[]);
 useEffect(()=>{if(status?.characterRequired)setPage('character');},[status?.characterRequired]);
 useEffect(()=>{
  if(linkState!=='online'||!status?.firmware)return;
  const v=status.firmware.split('.').map(Number);
  if(v[0]>0||(v[1]>9)||(v[1]===9&&v[2]>=13))
   void invoke('request',{port,command:'SET_CLOCK',payload:{epoch:Math.floor(Date.now()/1000)}}).catch(()=>{});
 },[linkState,port,status?.firmware]);
 useEffect(()=>{
  if(page!=='market'||!active||!hasMarket(status?.firmware))return;
  let stopped=false;
  void send<MarketData>('GET_MARKET').then(m=>{if(!stopped)setMarket(m);}).catch(e=>{if(!stopped)setError(String(e));});
  return()=>{stopped=true;};
 },[page,active,port,status?.firmware]);
 useEffect(()=>{
  if(page!=='market'||!active||status?.portalShards===undefined)return;
  let stopped=false;void send<MarketData>('GET_MARKET').then(m=>{if(!stopped)setMarket(m);}).catch(()=>{});
  return()=>{stopped=true;};
 },[page,active,port,status?.portalShards,status?.companionMaterials]);
 useEffect(()=>{if(!active)return;let stopped=false,room=-1,level=-1,kills=-1,workshop=-1,points=-1,failures=0;let timer:ReturnType<typeof setTimeout>;
  async function poll(){
   if(actionBusy.current){timer=setTimeout(poll,500);return;}
   try{
    const current=revision.current;
    const s=await send('GET_STATUS');if(stopped)return;
    if(current!==revision.current){timer=setTimeout(poll,500);return;}
    if(actionBusy.current){timer=setTimeout(poll,500);return;}
    setStatus(s);setLinkState('online');setError('');failures=0;
    if(pageRef.current==='map'&&s.roomType){
     const m=await send<DungeonSnapshot>('GET_MAP');if(!stopped&&!actionBusy.current&&current===revision.current)setMap(m);
    }
    if(!actionBusy.current&&(s.room!==room||s.kills!==kills||(s.workshopRevision??0)!==workshop)){
     const inv=await loadInventory();
     if(!stopped&&!actionBusy.current&&current===revision.current){room=s.room;kills=s.kills;workshop=s.workshopRevision??0;setInventory(inv);}
    }
    if(!actionBusy.current&&(s.level!==level||(s.skillPoints!==undefined&&s.skillPoints!==points))){
     const tree=await send<Skills>('GET_SKILLS');
     if(!stopped&&!actionBusy.current&&current===revision.current){level=s.level;points=s.skillPoints??tree.points;setSkills(tree);}
    }
   }catch(e){if(!stopped&&!actionBusy.current){failures++;setLinkState('reconnecting');setError('USB interrompida. Reconectando automaticamente. '+String(e));}}
   if(!stopped)timer=setTimeout(poll,failures?Math.min(8000,1200*failures):1800);
  }
  void poll();return()=>{stopped=true;clearTimeout(timer);};
 },[active,port]);
 async function refreshAfterAction(cmd:string,current:number,marketPage:boolean){
  const fresh=()=>current===revision.current;
  try{
   if(!fresh())return;
   const s=await send('GET_STATUS');if(!fresh())return;setStatus(s);
   if(dirty.current.inventory){
    const inv=await loadInventory();if(!fresh())return;
    dirty.current.inventory=false;setInventory(inv);
   }
   if(dirty.current.skills){
    const tree=await send<Skills>('GET_SKILLS');if(!fresh())return;
    dirty.current.skills=false;setSkills(tree);
   }
   if(dirty.current.market&&marketPage){
    const m=await send<MarketData>('GET_MARKET');if(!fresh())return;
    dirty.current.market=false;setMarket(m);
   }
  }catch(e){if(fresh())setError(String(e));}
 }
 async function action(cmd:string,p:object={}):Promise<boolean>{
  if(linkState!=='online'){setError('Aguarde a reconexao antes de agir.');return false;}
  if(actionBusy.current)return false;
  actionBusy.current=true;
  const current=++revision.current;
  try{
   const response=await send<{forged?:boolean,purchased?:number,levelsUpgraded?:number}>(cmd,p);
   if(cmd==='BUY_MAX_POTIONS')setNotice((response.purchased||0)+' poção(ões) comprada(s).');
   if(cmd==='UPGRADE_GEAR_MAX')setNotice('Equipamento melhorado em '+(response.levelsUpgraded||0)+' nível(is).');
   if(cmd==='FORGE_ENCHANT'||cmd==='FORGE_GEM')setNotice(response.forged?'Melhoria aplicada com sucesso.':'A tentativa falhou. A peça foi preservada.');
   const inventoryCommands=['ATTUNE_PORTAL','EXCHANGE_PORTAL','CRAFT_COMPANION_ACCESSORY','EQUIP_COMPANION_ACCESSORY','UPGRADE_COMPANION_GEAR','SET_COMPANION_MISSION','EQUIP_ITEM','UNEQUIP_ITEM','DISCARD_ITEM','SET_AUTO_GEAR','SET_AUTO_DISCARD','EQUIP_RELIC','SET_COMPANION','FUSE_GEAR','BUY_MAX_POTIONS','BUY_POTION','BUY_GEAR','UPGRADE_GEAR','UPGRADE_GEAR_MAX','FORGE_ENCHANT','FORGE_GEM','CREATE_CHARACTER','NEW_CHARACTER','RESET_CHARACTER'];
   if(inventoryCommands.includes(cmd)){dirty.current.inventory=true;dirty.current.market=true;}
   if(['UNLOCK_SKILL','CREATE_CHARACTER','NEW_CHARACTER','RESET_CHARACTER'].includes(cmd))dirty.current.skills=true;
   setError('');
   void refreshAfterAction(cmd,current,page==='market');
   return true;
  }catch(e){setError(String(e));void refreshAfterAction(cmd,current,page==='market');return false;}
  finally{actionBusy.current=false;}
 }
 async function resetCharacter(){
  if(resetText!=='APAGAR'||resetting)return;
  setResetting(true);
  try{if(await action('RESET_CHARACTER',{confirmation:resetText})){
   setConfirmReset(false);setResetText('');setMap(null);setMarket(null);setPage('home');
  }}finally{setResetting(false);}
 }
 async function characterAction(cmd:string,p:object={}){
  const ok=await action(cmd,p);
  if(ok)setPage('home');
  return ok;
 }
 const adventureSupported=status?.classId!==undefined && linkState==='online';
 const showCreation=!!status?.characterRequired || page==='character';
 return <div className="app-shell"><aside className="sidebar"><div className="brand"><Crest/><div><b>Infinite Dungeon</b><small>Companion</small></div></div>
 <nav aria-label="Seções">{navGroups.map(group=><div className="nav-group" key={group.label}>
 <div className="nav-caption">{group.label.toUpperCase()}</div>
 {group.ids.map(id=>{const p=pages.find(v=>v.id===id)!;return <button key={p.id} disabled={!!status?.characterRequired&&p.id!=='character'} className={'nav-link '+(page===p.id?'current':'')} aria-current={page===p.id?'page':undefined} onClick={()=>setPage(p.id)}><Icon path={p.icon}/>{p.label}</button>;})}</div>)}</nav>
 <div className="connection"><div className="nav-caption">CONEXÃO USB</div><div className="connection-state"><i className={linkState==='online'?'online':''}/>{linkState==='online'?'Conectado':linkState==='connecting'?'Conectando':linkState==='reconnecting'?'Reconectando':'Desconectado'}</div>
 <select aria-label="Porta USB" value={port} disabled={active} onChange={e=>setPort(e.target.value)}><option value="">Selecionar porta</option>{ports.map(p=><option key={p}>{p}</option>)}</select>
 <div className="connection-actions"><button disabled={active} onClick={()=>void scan()}>Buscar</button><button className="primary" disabled={!port} onClick={()=>active?disconnect():void connect()}>{active?'Desconectar':'Conectar'}</button></div></div>
 </aside><main className="content"><header className="topbar"><div><div className="eyebrow">INFINITE DUNGEON · {navGroups.find(g=>g.ids.includes(page))?.label.toUpperCase()}</div><h1>{pages.find(p=>p.id===page)?.label}</h1></div><span className={'status-tag '+(linkState==='online'?'live':'')}>{linkState==='online'?'● Online':active?'● Reconectando':'● Offline'}</span></header>
 {error&&<p role="alert">{error}</p>}
 {notice&&<div className="row" role="status"><span>{notice}</span><button onClick={()=>setNotice('')}>Fechar</button></div>}
 {status?.saveFailed&&<p role="alert">{status.saveError==='storage_full_or_unavailable'?'O armazenamento da placa não aceitou a gravação. A jornada está pausada e tentará novamente.':status.saveError==='file_verify_failed'?'A gravação não passou na verificação. A jornada está pausada e tentará novamente.':'Falha ao salvar na placa. A jornada está pausada e tentará novamente.'}</p>}
 <div hidden={page!=='mining'}><MiningPanel connected={linkState==='online'} port={port} firmware={status?.firmware}/></div>
 {page==='history'&&<HistoryPanel connected={linkState==='online'} port={port}/>}
 {page==='monitor'&&<MonitorPanel connected={linkState==='online'} port={port}/>}
 {inventory?.pendingBossLoot&&<div className="skill-notice" role="status"><b>Recompensas de chefe guardadas · {inventory.pendingBossCount||1}</b><span>A expedição continua. Libere espaço no inventário quando quiser recolher as peças.</span><button onClick={()=>setPage('inventory')}>Abrir inventário</button></div>}
 {!status&&!showCreation&&<section className="empty"><h2>Conecte sua LilyGO</h2><p>Selecione a porta USB na barra lateral e conecte para acessar o personagem.</p></section>}
 {showCreation&&<CreateCharacter onAction={characterAction} existing={!!status&&!status.characterRequired} supported={adventureSupported&&hasCharacterCreation(status?.firmware)} current={status?.classId||1}/>}
 {!status&&page==='companions'&&<CompanionSelect id={0} supported={false} onAction={action}/>}
 {!status&&page==='relics'&&<Relics supported={false} onAction={action}/>}
 {status&&!status.characterRequired&&<>
 <div hidden={page!=='home'}><section className="hero-dashboard"><div className="hero-summary"><div className="portrait hero-frame"><HeroArt appearance={status.appearance||0} classId={status.classId||1} equippedKinds={inventory?.items.filter(i=>i.equipped).map(i=>i.kind)||[]}/></div><div className="hero-details"><div className="hero-heading"><div><div className="eyebrow">DIÁRIO DE AVENTURA</div><h2>Nível {status.level} <span className="hero-divider">·</span> Fase {status.floor??status.room}</h2></div><span className={'hero-state '+(status.paused?'paused':'')}>{status.paused?'Pausado':'Explorando'}</span></div>
 <p className="hero-class">{['','Guerreiro','Assassino','Mago'][status.classId||1]} <span>·</span> {status.biome}</p>
 <div className="health-label"><span>Vitalidade</span><b>{Math.round(status.hp)} <small>/ {status.maxHp}</small></b></div>
 <div className="bar"><i style={{width:Math.max(0,Math.min(100,100*status.hp/status.maxHp))+'%'}}/></div>
 <p className="hero-xp">Experiência <b>{status.xp} XP</b> <span>·</span> Sala atual <b>{status.room}</b></p>
 <div className="hero-shortcuts"><button onClick={()=>setPage('inventory')}>✦ Ver equipamento</button><button onClick={()=>setPage('skills')}>⌘ Árvore de habilidades</button></div>
 </div></div>
 <div className="stats">{[[status.gold,'Ouro'],[status.kills,'Vitórias'],[status.deaths,'Derrotas'],[status.potions,'Poções']].map(([n,l])=><div key={l}><b>{n}</b><small>{l}</small></div>)}</div>
 {status.classId&&<p>Classe · {['','Guerreiro','Assassino','Mago'][status.classId]}</p>}
 {status.bestFloor!==undefined&&<p>Capítulo {status.chapter} · Recorde {status.bestFloor} · Chefes derrotados {status.bossKills} · Próximo chefe na fase {Math.ceil((status.floor||1)/10)*10}</p>}</section>
 <section className="expedition-panel"><div className="section-heading"><div><div className="eyebrow">EXPEDIÇÃO ATUAL</div><h2>Exploração automática</h2></div><span className="expedition-mark">✦</span></div><p>O herói avança sozinho. Ajuste a postura quando quiser mudar como ele encara os perigos.</p>
 {status.specialBoss&&<p>♛ Chefe especial · recompensa de relíquia garantida</p>}
 {status.roomType==='Elite'&&<p>◆ Criatura elite · essência garantida</p>}
 <div className="row"><button className="primary" onClick={()=>void action(status.paused?'RESUME_GAME':'PAUSE_GAME')}>{status.paused?'Retomar':'Pausar'}</button>
 <select aria-label="Comportamento" value={status.profile} onChange={e=>void action('SET_BEHAVIOR',{profile:Number(e.target.value)})}>{['Agressivo','Defensivo','Caçador de tesouros','Explorador'].map((p,i)=><option key={p} value={i}>{p}</option>)}</select></div></section>
 </div>
 <div hidden={page!=='companions'}><CompanionSelect id={status.companion||0} owned={status.companionOwned||0} levels={status.companionLevels} gear={status.companionGear} missions={status.companionMissions} materials={status.companionMaterials} accessories={status.companionAccessories} equippedAccessories={status.companionAccessory} found={status.foundCompanion||0} supported={adventureSupported&&status.companionOwned!==undefined} onAction={action}/></div>
 <div hidden={page!=='map'}>{map?<DungeonMap snapshot={map} requested={status.requestedDoor||0} onRoute={door=>void action('SET_ROUTE',{door})}/>:<section>Carregando mapa…</section>}</div>
 <div hidden={page!=='inventory'}>
 {inventory&&<Gallery items={inventory.items} capacity={inventory.capacity} appearance={status.appearance||0} classId={status.classId||1} autoGear={!!inventory.autoGear} onEquip={id=>void action('EQUIP_ITEM',{id})}
 onRemove={slot=>void action('UNEQUIP_ITEM',{slot})} onDiscard={id=>action('DISCARD_ITEM',{id})}/>}
 {inventory&&<AutoGear enabled={inventory.autoGear} onChange={enabled=>action('SET_AUTO_GEAR',{enabled,confirmed:true})}/>}
 {inventory&&<AutoDiscard inventory={inventory} onSave={(mask,includeBoss,purgeExisting)=>action('SET_AUTO_DISCARD',{mask,includeBoss,purgeExisting})}/>}
 <Relics relics={inventory?.relics} slots={inventory?.relicSlots} supported={adventureSupported} onAction={action}/>
 </div>
 <div hidden={page!=='relics'}><Relics relics={inventory?.relics} slots={inventory?.relicSlots} supported={adventureSupported} onAction={action}/></div>
 <div hidden={page!=='journey'}><FieldGuide level={status.level} room={status.bestFloor??status.room} kills={status.kills}/>
 <section><h2>Personagem</h2><p>Apagar o personagem remove nível, habilidades, ouro, equipamentos e recorde permanentemente.</p>
 {!confirmReset?<button className="danger" disabled={!hasExpeditions(status.firmware)} onClick={()=>setConfirmReset(true)}>Apagar personagem</button>:<>
 <label>Digite APAGAR para confirmar <input value={resetText} onChange={e=>setResetText(e.target.value)} autoComplete="off"/></label>
 <div className="row"><button className="danger" disabled={resetText!=='APAGAR'||resetting} onClick={()=>void resetCharacter()}>Confirmar exclusão</button>
 <button disabled={resetting} onClick={()=>{setConfirmReset(false);setResetText('');}}>Cancelar</button></div></>}
 </section></div>
 <div hidden={page!=='skills'}>{skills&&<SkillTree data={skills} level={status.level} onUnlock={id=>void action('UNLOCK_SKILL',{id})}/>}</div>
 <div hidden={page!=='market'}><Market data={market} bulkSupported={hasBulkPotions(status.firmware)} supported={hasMarket(status.firmware)} gold={status.gold} potions={status.potions} classId={status.classId||1} items={inventory?.items||[]} onAction={action}/>
 {inventory&&<ItemEnchant items={inventory.items} fragments={inventory.fragments} onAction={action}/>}
 {status.essence!==undefined&&<Fusion items={inventory?.items||[]} essence={status.essence} classId={status.classId||1} onAction={action}/>}</div>
 <div hidden={page!=='looks'}><section><h2>Aparências</h2><div className="appearance-grid">
 {status.appearances?.map(a=><article className="achievement" key={a.id}><HeroArt appearance={a.id} classId={status.classId||1} equippedKinds={[0,1,2,3]}/><b>{a.name}</b><small>{a.requirement}</small><button disabled={!a.unlocked||status.appearance===a.id} onClick={()=>void action('SET_APPEARANCE',{id:a.id})}>{status.appearance===a.id?'Selecionada':a.unlocked?'Selecionar':'Bloqueada'}</button></article>)}
 </div></section></div></>}
 </main></div>;
}
createRoot(document.getElementById('root')!).render(<App/>);
