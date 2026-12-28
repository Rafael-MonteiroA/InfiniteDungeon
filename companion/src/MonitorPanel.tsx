import React,{useEffect,useState} from 'react';
import {invoke} from '@tauri-apps/api/core';
type Snapshot={uptimeMs:number,sessionMs:number,miningMs:number,sessionActive:boolean,hashing:boolean,
 rate:number,temperature:number|null,heap:number,minimumHeap:number,largestHeap:number,totalHeap:number,freePsram:number,totalPsram:number,poolConnected:boolean,difficulty:number,accepted:number,rejected:number};
type EventRow={epoch:number,uptime:number,count:number,name:string};
type Daily={clockReady:boolean,observedSeconds:number,hashingSeconds:number,accepted:number,rejected:number,failures:number,
 averageRate:number,hasTemperature:boolean,averageTemperature:number,minimumTemperature:number,maximumTemperature:number};
function DailyPanel({connected,port}:{connected:boolean,port:string}){
 const [data,setData]=useState<Daily|null>(null),[error,setError]=useState('');
 useEffect(()=>{
  if(!connected){setData(null);return;}
  let stopped=false;let timer:ReturnType<typeof setTimeout>;
  async function read(){
   try{
    const r=await invoke<{success:boolean,data:Daily,error?:string}>('request',{port,command:'GET_DAILY',payload:{}});
    if(!r.success||r.data.clockReady===undefined)throw Error(r.error||'Atualize o firmware.');
    if(!stopped){setData(r.data);setError('');}
   }catch(e){if(!stopped)setError(String(e));}
   if(!stopped)timer=setTimeout(read,60000);
  }
  void read();return()=>{stopped=true;clearTimeout(timer);};
 },[connected,port]);
 return <section><h2>Relatório das últimas 24 horas</h2>{error&&<p role="alert">{error}</p>}
  {data&&!data.clockReady&&<p>Aguardando sincronização do relógio.</p>}
  {data?.clockReady&&<><p>Cobertura registrada · {formatDuration(data.observedSeconds*1000)}</p>
   <div className="stats">
    <div><b>{formatDuration(data.hashingSeconds*1000)}</b><small>Tempo minerando</small></div>
    <div><b>{Math.round(data.averageRate)} H/s</b><small>Hash médio</small></div>
    <div><b>{data.accepted} / {data.rejected}</b><small>Shares aceitas / rejeitadas</small></div>
    <div><b>{data.failures}</b><small>Falhas registradas</small></div>
    {data.hasTemperature&&<div><b>{data.averageTemperature.toFixed(1)} °C</b><small>Temperatura média</small></div>}
   </div><p>As bordas de hora são estimadas. A cobertura depende do tempo ligado e do relógio sincronizado.</p>
  </>}
 </section>;
}
function EventLog({connected,port}:{connected:boolean,port:string}){
 const [events,setEvents]=useState<EventRow[]>([]),[error,setError]=useState(''),[revision,setRevision]=useState(0),[busy,setBusy]=useState(false);
 useEffect(()=>{
  if(!connected){setEvents([]);return;}
  let stopped=false;setBusy(true);
  async function read(){
   const rows:EventRow[]=[];let total=1;
   for(let offset=0;offset<total&&!stopped;offset+=16){
    const r=await invoke<{success:boolean,data:{total:number,events:EventRow[]},error?:string}>('request',{port,command:'GET_EVENTS',payload:{offset}});
    if(!r.success||r.data.total===undefined)throw Error(r.error||'Atualize o firmware.');
    total=r.data.total;rows.push(...r.data.events);
   }
   if(!stopped){setEvents(rows);setError('');}
  }
  void read().catch(e=>{if(!stopped)setError(String(e));}).finally(()=>{if(!stopped)setBusy(false);});
  return()=>{stopped=true;};
 },[connected,port,revision]);
 return <section><h2>Registro de falhas</h2>{error&&<p role="alert">{error}</p>}
  {!events.length&&<p>Nenhum evento registrado.</p>}
  <ul>{events.map((e,i)=><li key={i}>{e.epoch>=1700000000?new Date(e.epoch*1000).toLocaleString('pt-BR'):'Boot + '+e.uptime+' s'} · {e.name} ×{e.count}</li>)}</ul>
  <button disabled={!connected||busy} onClick={()=>setRevision(r=>r+1)}>Atualizar registro</button>
 </section>;
}
export function formatDuration(ms:number){
 const s=Math.max(0,Math.floor(ms/1000));
 return Math.floor(s/3600)+'h '+String(Math.floor(s%3600/60)).padStart(2,'0')+'m '+String(s%60).padStart(2,'0')+'s';
}
export function MonitorPanel({connected,port}:{connected:boolean,port:string}){
 const [data,setData]=useState<Snapshot|null>(null),[error,setError]=useState('');
 useEffect(()=>{
  if(!connected){setData(null);return;}
  let stopped=false;let timer:ReturnType<typeof setTimeout>;
  async function poll(){
   try{
    const r=await invoke<{success:boolean,data:Snapshot,error?:string}>('request',{port,command:'GET_DIAGNOSTICS',payload:{}});
    if(!r.success||r.data.uptimeMs===undefined)throw Error(r.error||'Atualize o firmware para usar o monitor.');
    if(!stopped){setData(r.data);setError('');}
   }catch(e){if(!stopped)setError(String(e));}
   if(!stopped)timer=setTimeout(poll,5000);
  }
  void poll();return()=>{stopped=true;clearTimeout(timer);};
 },[connected,port]);
 return <><section><h2>Monitor da placa</h2>
  {!connected&&<p>Conecte a LilyGO por USB para consultar.</p>}{error&&<p role="alert">{error}</p>}
  {data&&<div className="stats">
   <div><b>{formatDuration(data.uptimeMs)}</b><small>Tempo ligada</small></div>
   <div><b>{data.sessionActive?formatDuration(data.sessionMs):'Parada'}</b><small>Sessão de mineração</small></div>
   <div><b>{formatDuration(data.miningMs)}</b><small>Tempo minerando neste boot</small></div>
  </div>}
  {data&&<p>Pool Wi-Fi · {data.poolConnected?'Conectada':'Desconectada'} · Dificuldade {data.difficulty||'—'} · Aceitas {data.accepted} · Rejeitadas {data.rejected}</p>}
  {data&&<><h3>Memória</h3><div className="stats">
   <div><b>{Math.round(data.heap/1024)} KB</b><small>RAM interna livre</small></div>
   <div><b>{Math.round(data.minimumHeap/1024)} KB</b><small>Mínimo livre no boot</small></div>
   <div><b>{Math.round(data.largestHeap/1024)} KB</b><small>Maior bloco livre</small></div>
   <div><b>{data.totalPsram?Math.round(data.freePsram/1024)+' KB':'Indisponível'}</b><small>PSRAM livre</small></div>
  </div></>}
 </section><EventLog connected={connected} port={port}/><DailyPanel connected={connected} port={port}/></>;
}
