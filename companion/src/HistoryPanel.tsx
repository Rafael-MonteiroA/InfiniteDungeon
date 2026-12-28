import React,{useEffect,useState} from 'react';
import {invoke} from '@tauri-apps/api/core';
type Point=[number,number,number|null];
function Chart({points,field,unit}:{points:Point[],field:1|2,unit:string}){
 const values=points.map(p=>p[field]);
 const valid=values.filter((v):v is number=>v!==null&&Number.isFinite(v));
 if(!valid.length)return <p>Sem amostras disponíveis.</p>;
 let lo=Math.min(...valid),hi=Math.max(...valid);
 if(lo===hi){lo-=1;hi+=1;}
 const segments:string[]=[];let current='';
 const timed=points.length>1&&points.every((p,i)=>p[0]>=1700000000&&(!i||p[0]>points[i-1][0]));
 values.forEach((v,i)=>{
  if(timed&&i&&points[i][0]-points[i-1][0]>450){if(current)segments.push(current);current='';}
  if(v===null){if(current)segments.push(current);current='';return;}
  const fraction=timed?(points[i][0]-points[0][0])/(points[points.length-1][0]-points[0][0]):i/Math.max(1,values.length-1);
  const x=65+Math.max(0,520*fraction),y=145-125*(v-lo)/(hi-lo);
  current+=(current?' L':'M')+x.toFixed(1)+' '+y.toFixed(1);
 });
 if(current)segments.push(current);
 const stamp=(n:number)=>n>=1700000000?new Date(n*1000).toLocaleString('pt-BR',{dateStyle:'short',timeStyle:'short'}):'Sem horário';
 return <div><svg viewBox="0 0 600 170" role="img" aria-label={'Histórico em '+unit} style={{width:'100%',background:'#281b11',borderRadius:6}}>
  {[0,1,2,3].map(i=><g key={i}><line x1="65" x2="585" y1={20+125*i/3} y2={20+125*i/3} stroke="#60482b"/>
  <text x="4" y={25+125*i/3} fill="#c9ae80" fontSize="13">{(hi-(hi-lo)*i/3).toFixed(1)}</text></g>)}
  {segments.map((d,i)=><path key={i} d={d} fill="none" stroke="#e8ba65" strokeWidth="2"/>)}
  <text x="65" y="164" fill="#c9ae80" fontSize="12">{unit}</text>
 </svg><small>{stamp(points[0][0])} até {stamp(points[points.length-1][0])}</small></div>;
}
export function HistoryPanel({connected,port}:{connected:boolean,port:string}){
 const [points,setPoints]=useState<Point[]>([]),[error,setError]=useState(''),[loading,setLoading]=useState(false);
 const [revision,setRevision]=useState(0);
 useEffect(()=>{
  if(!connected){setPoints([]);setLoading(false);return;}
  let stopped=false;setLoading(true);setError('');
  async function read(){
   const all:Point[]=[];let total=1;
   for(let offset=0;offset<total&&!stopped;offset+=24){
    const r=await invoke<{success:boolean,data:{total:number,points:Point[]},error?:string}>('request',{port,command:'GET_HISTORY',payload:{offset}});
    if(!r.success)throw Error(r.error||'Falha ao ler histórico');
    total=r.data.total;all.push(...r.data.points);
   }
   if(!stopped)setPoints(all);
  }
  void read().catch(e=>{if(!stopped)setError(String(e));}).finally(()=>{if(!stopped)setLoading(false);});
  return()=>{stopped=true;};
 },[connected,port,revision]);
 return <section><h2>Histórico de 24 horas</h2><p>Médias de 5 minutos, preservadas em checkpoints na placa.</p>
  {!connected&&<p>Conecte a LilyGO por USB para consultar.</p>}
  {loading&&<p>Carregando…</p>}{error&&<p role="alert">{error}</p>}
  {!loading&&<><h3>Hash</h3><Chart points={points} field={1} unit="H/s"/>
  <h3>Temperatura</h3><Chart points={points} field={2} unit="°C"/></>}
  <button disabled={!connected||loading} onClick={()=>setRevision(r=>r+1)}>Atualizar histórico</button>
 </section>;
}
