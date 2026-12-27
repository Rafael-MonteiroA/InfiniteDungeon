import React,{useEffect,useRef,useState} from 'react';
import {invoke} from '@tauri-apps/api/core';

type MiningStatus={state:'stopped'|'connecting'|'mining'|'error',rate:number,
 temperature?:number|null,thermal?:boolean,accepted:number,rejected:number,error?:string|null};
const stopped:MiningStatus={state:'stopped',rate:0,accepted:0,rejected:0};

export function MiningPanel({connected,port,firmware}:{connected:boolean,port:string,firmware?:string}){
 const [pool,setPool]=useState(''),[user,setUser]=useState(''),[password,setPassword]=useState('x');
 const [status,setStatus]=useState<MiningStatus>(stopped),[busy,setBusy]=useState(false),[error,setError]=useState('');
 const busyRef=useRef(false);
 const version=firmware?.split('.').map(Number);
 const supported=!!version&&(version[0]>0||version[1]>9||(version[1]===9&&version[2]>=10));
 useEffect(()=>{
  if(!connected){setStatus(stopped);return;}
  let closed=false,reading=false;
  async function refresh(){
   if(reading||busyRef.current)return;
   reading=true;
   try{const s=await invoke<MiningStatus>('mining_status');if(!closed)setStatus(s);}
   catch(e){if(!closed)setError(String(e));}
   finally{reading=false;}
  }
  void refresh();const timer=setInterval(()=>void refresh(),1500);
  return()=>{closed=true;clearInterval(timer);};
 },[connected,port]);
 async function toggle(){
  if(busyRef.current)return;
  busyRef.current=true;setBusy(true);setError('');
  try{
   if(status.state==='mining'||status.state==='connecting')await invoke('mining_stop');
   else await invoke('mining_start',{port,pool,user,password});
   setStatus(await invoke<MiningStatus>('mining_status'));
  }catch(e){setError(String(e));}
  finally{busyRef.current=false;setBusy(false);}
 }
 const running=status.state==='mining'||status.state==='connecting';
 return <section><div className="eyebrow">LILYGO · USB</div><h2>Mineração</h2>
  <p>O Companion compartilha a conexão USB com o jogo. O cálculo acontece na placa e a conexão com a pool passa pelo computador.</p>
  {!connected&&<p>Conecte a LilyGO na barra lateral para iniciar.</p>}
  {connected&&!supported&&<p>Atualize o firmware para 0.9.10 ou posterior.</p>}
  <div className="mining-form">
   <label>URL da pool<input value={pool} onChange={e=>setPool(e.target.value)} placeholder="stratum+ssl://servidor:porta" disabled={running} autoComplete="off"/></label>
   <label>Identificador de pagamento ou worker<input value={user} onChange={e=>setUser(e.target.value)} placeholder="Identificador fornecido à pool" disabled={running} autoComplete="off" spellCheck={false}/></label>
   <label>Senha do worker<input type="password" value={password} onChange={e=>setPassword(e.target.value)} disabled={running} autoComplete="off"/></label>
  </div>
  <div className="row"><button className="primary" disabled={busy||(!running&&(!connected||!supported||!pool.trim()||!user.trim()))} onClick={()=>void toggle()}>
   {busy?'Aguarde…':running?'Parar mineração':'Iniciar mineração'}</button>
   <span>{status.thermal?'Pausa térmica':({stopped:'Parada',connecting:'Conectando à pool',mining:'Ativa',error:'Erro'}[status.state])}</span>
  </div>
  <div className="stats mining-stats">
   <div><b>{Math.round(status.rate||0).toLocaleString('pt-BR')}</b><small>H/s</small></div>
   <div><b>{status.temperature==null?'—':status.temperature.toFixed(1)+' °C'}</b><small>Temperatura</small></div>
   <div><b>{status.accepted}</b><small>Shares aceitas</small></div>
   <div><b>{status.rejected}</b><small>Shares rejeitadas</small></div>
  </div>
  {(error||status.error)&&<p role="alert">{error||status.error}</p>}
  <p>Os dados ficam apenas nesta sessão. Não informe chaves privadas ou frases-semente. A placa pausa a 55 °C e retoma a 50 °C ou menos.</p>
 </section>;
}
