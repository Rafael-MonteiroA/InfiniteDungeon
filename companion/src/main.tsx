import React,{useEffect,useState} from 'react';
import {createRoot} from 'react-dom/client';
import {invoke} from '@tauri-apps/api/core';
import './style.css';
type Status={level:number,hp:number,maxHp:number,xp:number,room:number,gold:number,kills:number,deaths:number,potions:number,paused:boolean,state:string,profile:number};
function App(){
 const [ports,setPorts]=useState<string[]>([]),[port,setPort]=useState(''),[active,setActive]=useState(false);
 const [status,setStatus]=useState<Status|null>(null),[error,setError]=useState('');
 async function scan(){try{setPorts(await invoke<string[]>('ports'));}catch(e){setError(String(e));}}
 async function send(command:string,payload:object={}){
  const r=await invoke<{success:boolean,data:Status,error?:string}>('request',{port,command,payload});
  if(!r.success) throw Error(r.error||'Comando recusado'); return r.data;
 }
 async function connect(){try{const s=await send('GET_STATUS');setStatus(s);setActive(true);setError('');}catch(e){setError(String(e));setActive(false);}}
 useEffect(()=>{void scan();},[]);
 useEffect(()=>{if(!active)return;let stopped=false;let timer:ReturnType<typeof setTimeout>;
  async function poll(){try{const s=await send('GET_STATUS');if(!stopped){setStatus(s);setError('');}}catch(e){if(!stopped)setError('Reconectando: '+String(e));}
   if(!stopped)timer=setTimeout(poll,1200);}
  void poll();return()=>{stopped=true;clearTimeout(timer);};
 },[active,port]);
 async function action(cmd:string,p:object={}){try{await send(cmd,p);setStatus(await send('GET_STATUS'));setError('');}catch(e){setError(String(e));}}
 return <main><header><div className="eyebrow">LILYGO · COMPANION</div><h1>Infinite Dungeon</h1><p>Console de exploração</p></header>
 <section><h2>Conexão USB</h2><div className="row"><select value={port} disabled={active} onChange={e=>setPort(e.target.value)}><option value="">Selecione a porta</option>{ports.map(p=><option key={p}>{p}</option>)}</select>
 <button onClick={()=>void scan()}>Atualizar</button><button disabled={!port} onClick={()=>active?(setActive(false),setStatus(null)):void connect()}>{active?'Desconectar':'Conectar'}</button></div>
 {error&&<p role="alert">{error}</p>}</section>
 {status&&<><section><div className="eyebrow">HERÓI</div><h2>Nível {status.level} · Sala {status.room}</h2><div className="bar"><i style={{width:(100*status.hp/status.maxHp)+'%'}}/></div><p>HP {Math.round(status.hp)} / {status.maxHp} · XP {status.xp}</p>
 <div className="stats"><b>{status.gold}<small>Ouro</small></b><b>{status.kills}<small>Vitórias</small></b><b>{status.deaths}<small>Derrotas</small></b><b>{status.potions}<small>Poções</small></b></div></section>
 <section><h2>Exploração</h2><p>Estado · {status.paused?'Pausado':status.state}</p><div className="row"><button onClick={()=>void action(status.paused?'RESUME_GAME':'PAUSE_GAME')}>{status.paused?'Retomar':'Pausar'}</button>
 <select value={status.profile} onChange={e=>void action('SET_BEHAVIOR',{profile:Number(e.target.value)})}>{['Agressivo','Defensivo','Caçador de tesouros','Explorador'].map((p,i)=><option key={p} value={i}>{p}</option>)}</select></div></section></>}
 </main>;
}
createRoot(document.getElementById('root')!).render(<App/>);