import React,{useEffect,useState} from 'react';
import {createRoot} from 'react-dom/client';
import {invoke} from '@tauri-apps/api/core';
import {Gallery,FieldGuide} from './Gallery';
import {HeroArt} from './PixelArt';
import {DungeonMap,DungeonSnapshot} from './DungeonMap';
import './style.css';
type Appearance={id:number,name:string,requirement:string,unlocked:boolean};
type Status={level:number,hp:number,maxHp:number,xp:number,room:number,gold:number,kills:number,deaths:number,potions:number,paused:boolean,state:string,profile:number,biome:string,appearance?:number,appearances?:Appearance[],roomType?:string,mapX?:number,mapY?:number,requestedDoor?:number};
type Gear={id:number,kind:number,name:string,rarity:string,power:number,equipped:boolean};
type Inventory={potions:number,items:Gear[]};
type Skill={id:number,name:string,description:string,level:number,prerequisite:number,unlocked:boolean};
type Skills={points:number,skills:Skill[]};
function App(){
 const [ports,setPorts]=useState<string[]>([]),[port,setPort]=useState(''),[active,setActive]=useState(false);
 const [status,setStatus]=useState<Status|null>(null),[error,setError]=useState('');
 const [inventory,setInventory]=useState<Inventory|null>(null);
 const [skills,setSkills]=useState<Skills|null>(null);
 const [map,setMap]=useState<DungeonSnapshot|null>(null);
 async function scan(){try{setPorts(await invoke<string[]>('ports'));}catch(e){setError(String(e));}}
 async function send<T=Status>(command:string,payload:object={}){
  const r=await invoke<{success:boolean,data:T,error?:string}>('request',{port,command,payload});
  if(!r.success) throw Error(r.error||'Comando recusado'); return r.data;
 }
 async function connect(){try{const s=await send('GET_STATUS');setStatus(s);setActive(true);setError('');}catch(e){setError(String(e));setActive(false);}}
 useEffect(()=>{void scan();},[]);
 useEffect(()=>{if(!active)return;let stopped=false,room=-1,level=-1;let timer:ReturnType<typeof setTimeout>;
  async function poll(){try{const s=await send('GET_STATUS');if(!stopped){setStatus(s);setError('');}
   if(s.roomType){const m=await send<DungeonSnapshot>('GET_MAP');if(!stopped)setMap(m);}
   if(s.room!==room){const inv=await send<Inventory>('GET_INVENTORY');room=s.room;if(!stopped)setInventory(inv);}
   if(s.level!==level){const tree=await send<Skills>('GET_SKILLS');level=s.level;if(!stopped)setSkills(tree);}
  }catch(e){if(!stopped)setError('Reconectando: '+String(e));}
   if(!stopped)timer=setTimeout(poll,1200);}
  void poll();return()=>{stopped=true;clearTimeout(timer);};
 },[active,port]);
 async function action(cmd:string,p:object={}){try{await send(cmd,p);setStatus(await send('GET_STATUS'));setInventory(await send<Inventory>('GET_INVENTORY'));setSkills(await send<Skills>('GET_SKILLS'));setError('');}catch(e){setError(String(e));}}
 return <main><header><div className="eyebrow">LILYGO · COMPANION</div><h1>Infinite Dungeon</h1><p>Console de exploração</p></header>
 <section><h2>Conexão USB</h2><div className="row"><select value={port} disabled={active} onChange={e=>setPort(e.target.value)}><option value="">Selecione a porta</option>{ports.map(p=><option key={p}>{p}</option>)}</select>
 <button onClick={()=>void scan()}>Atualizar</button><button disabled={!port} onClick={()=>active?(setActive(false),setStatus(null),setInventory(null),setSkills(null),setMap(null)):void connect()}>{active?'Desconectar':'Conectar'}</button></div>
 {error&&<p role="alert">{error}</p>}</section>
 {status&&<><section><div className="eyebrow">HERÓI</div><h2>Nível {status.level} · Sala {status.room}</h2><div className="bar"><i style={{width:(100*status.hp/status.maxHp)+'%'}}/></div><p>HP {Math.round(status.hp)} / {status.maxHp} · XP {status.xp} · {status.biome}</p>
 <div className="stats"><b>{status.gold}<small>Ouro</small></b><b>{status.kills}<small>Vitórias</small></b><b>{status.deaths}<small>Derrotas</small></b><b>{status.potions}<small>Poções</small></b></div></section>
 <section><h2>Exploração</h2><p>Estado · {status.paused?'Pausado':status.state}</p><div className="row"><button onClick={()=>void action(status.paused?'RESUME_GAME':'PAUSE_GAME')}>{status.paused?'Retomar':'Pausar'}</button>
 <select value={status.profile} onChange={e=>void action('SET_BEHAVIOR',{profile:Number(e.target.value)})}>{['Agressivo','Defensivo','Caçador de tesouros','Explorador'].map((p,i)=><option key={p} value={i}>{p}</option>)}</select></div></section>
 {map&&<DungeonMap snapshot={map} requested={status.requestedDoor||0} onRoute={door=>void action('SET_ROUTE',{door})}/>}
 {inventory&&<Gallery items={inventory.items} appearance={status.appearance||0} onEquip={id=>void action('EQUIP_ITEM',{id})}
 onRemove={slot=>void action('UNEQUIP_ITEM',{slot})} onDiscard={id=>void action('DISCARD_ITEM',{id})}/>}
 {status.appearances&&<section><h2>Aparências</h2><div className="appearance-grid">
 {status.appearances.map(a=><article className="achievement" key={a.id}><HeroArt appearance={a.id} equippedKinds={[0,1,2,3]}/>
 <b>{a.name}</b><small>{a.requirement}</small><button disabled={!a.unlocked||status.appearance===a.id} onClick={()=>void action('SET_APPEARANCE',{id:a.id})}>{status.appearance===a.id?'Selecionada':a.unlocked?'Selecionar':'Bloqueada'}</button></article>)}
 </div></section>}
 <FieldGuide level={status.level} room={status.room} kills={status.kills}/>
 {skills&&<section><h2>Habilidades</h2><p>Pontos disponíveis · {skills.points}</p>
 {skills.skills.map(s=><div className="row gear" key={s.id}><span><b>{s.name}</b> · {s.description} · Nível {s.level}</span>
 <button disabled={s.unlocked||!skills.points||status.level<s.level||(s.prerequisite>=0&&!skills.skills[s.prerequisite].unlocked)} onClick={()=>void action('UNLOCK_SKILL',{id:s.id})}>{s.unlocked?'Desbloqueada':'Desbloquear'}</button></div>)}</section>}</>}
 </main>;
}
createRoot(document.getElementById('root')!).render(<App/>);
