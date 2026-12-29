import React,{useEffect,useRef,useState} from 'react';
import {invoke} from '@tauri-apps/api/core';

type MiningStatus={state:'stopped'|'connecting'|'mining'|'error',rate:number,
 temperature?:number|null,thermal?:boolean,accepted:number,rejected:number,difficulty?:number,sessionMs?:number,error?:string|null};
type MiningProfile={pool:string,user:string,password:string};
const stopped:MiningStatus={state:'stopped',rate:0,accepted:0,rejected:0};

export function MiningPanel({connected,port,firmware}:{connected:boolean,port:string,firmware?:string}){
 const [pool,setPool]=useState(''),[user,setUser]=useState(''),[password,setPassword]=useState('x');
 const [status,setStatus]=useState<MiningStatus>(stopped),[busy,setBusy]=useState(false),[error,setError]=useState('');
 const [loaded,setLoaded]=useState(false),[notice,setNotice]=useState(''),[confirmClear,setConfirmClear]=useState(false);
 const busyRef=useRef(false);
 const version=firmware?.split('.').map(Number);
 const supported=!!version&&(version[0]>0||version[1]>9||(version[1]===9&&version[2]>=10));
 useEffect(()=>{
  let active=true;
  void invoke<MiningProfile|null>('mining_profile_load').then(saved=>{
   if(active&&saved){
    const microPool=/public-pool\.io/i.test(saved.pool)||/pool\.nerdminers\.org/i.test(saved.pool);
    const nextPool=/public-pool\.io/i.test(saved.pool)?'stratum+tcp://pool.nerdminers.org:3333':saved.pool;
    const nextUser=microPool&&!saved.user.includes('.')?`${saved.user}.lilygo`:saved.user;
    setPool(nextPool);setUser(nextUser);setPassword(saved.password);
    if(nextPool!==saved.pool||nextUser!==saved.user)setNotice('Configuração ajustada para uma pool compatível com micro-mineradores. Clique em Salvar neste PC.');
   }
  }).catch(e=>{if(active)setError(String(e));}).finally(()=>{if(active)setLoaded(true);});
  return()=>{active=false;};
 },[]);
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
   else {
    await invoke('mining_start',{port,pool,user,password});
    try{await invoke('mining_profile_save',{pool,user,password});setNotice('Dados salvos neste PC.');}
    catch(e){setNotice('Mineração iniciada, mas os dados não foram salvos. '+String(e));}
   }
   setStatus(await invoke<MiningStatus>('mining_status'));
  }catch(e){setError(String(e));}
  finally{busyRef.current=false;setBusy(false);}
 }
 const running=status.state==='mining'||status.state==='connecting';
 async function save(){
  setError('');setNotice('');setBusy(true);busyRef.current=true;
  try{await invoke('mining_profile_save',{pool,user,password});setNotice('Dados salvos neste PC.');}
  catch(e){setError(String(e));}
  finally{setBusy(false);busyRef.current=false;}
 }
 async function clear(){
  setError('');setNotice('');setBusy(true);busyRef.current=true;
  try{await invoke('mining_profile_clear');setPool('');setUser('');setPassword('x');setConfirmClear(false);setNotice('Dados salvos apagados.');}
  catch(e){setError(String(e));}
  finally{setBusy(false);busyRef.current=false;}
 }
 const editable=loaded&&!busy&&!running;
 const stateLabel=status.thermal?'Pausa térmica':({stopped:'Parada',connecting:'Conectando',mining:'Minerando',error:'Falha'}[status.state]);
 return <section className="mining-panel">
  <header className="mining-panel-head">
   <div><div className="eyebrow">LILYGO · USB</div><h2>Mineração</h2></div>
   <span className={`mining-status-pill ${status.thermal?'thermal':status.state}`} role="status"><i aria-hidden="true"/>{stateLabel}</span>
  </header>
  <p className="mining-intro">A LilyGO calcula os hashes. Por USB, o Companion encaminha os trabalhos entre a placa e a pool; o computador não minera.</p>
  {!connected&&<div className="mining-notice"><b>Placa desconectada</b><span>Conecte a LilyGO pela barra lateral para iniciar a sessão.</span></div>}
  {connected&&!supported&&<div className="mining-notice warning"><b>Firmware incompatível</b><span>Atualize a placa para o firmware 0.9.10 ou posterior.</span></div>}

  <div className="mining-card">
   <div className="mining-card-heading"><div><span className="mining-step">01</span><div><h3>Conexão com a pool</h3><p>Preencha os dados informados pelo serviço de mineração.</p></div></div></div>
   <div className="mining-form">
    <label className="mining-field"><span>URL da pool<small>Endereço Stratum e porta</small></span><input value={pool} onChange={e=>setPool(e.target.value)} placeholder="stratum+tcp://pool.nerdminers.org:3333" disabled={!editable} autoComplete="off" spellCheck={false}/></label>
    <label className="mining-field"><span>Carteira.worker<small>Carteira seguida por um nome de worker</small></span><input value={user} onChange={e=>setUser(e.target.value)} placeholder="bc1...nome-do-worker" disabled={!editable} autoComplete="off" spellCheck={false}/></label>
    <label className="mining-field"><span>Senha do worker<small>Use x</small></span><input type="password" value={password} onChange={e=>setPassword(e.target.value)} disabled={!editable} autoComplete="new-password"/></label>
   </div>
   <div className="mining-form-actions">
    <button disabled={!editable||!pool.trim()||!user.trim()} onClick={()=>void save()}>Salvar neste PC</button>
    <button className="mining-link-button" disabled={!editable} onClick={()=>setConfirmClear(true)}>Apagar dados salvos</button>
   </div>
   {confirmClear&&<div className="mining-confirm"><span>Apagar os dados de mineração salvos neste PC?</span><div><button className="danger" disabled={!editable} onClick={()=>void clear()}>Sim, apagar</button><button onClick={()=>setConfirmClear(false)}>Cancelar</button></div></div>}
   {notice&&<div className="mining-notice success" role="status">{notice}</div>}
  </div>

  <div className="mining-run-row">
   <button className="primary mining-start" disabled={busy||(!running&&(!connected||!supported||!pool.trim()||!user.trim()))} onClick={()=>void toggle()}>
    <span aria-hidden="true">{running?'■':'▶'}</span>{busy?'Aguarde…':running?'Parar mineração':'Iniciar mineração'}
   </button>
   <span className="mining-run-hint">{running?'Sessão conectada à pool':connected?'Pronto para iniciar':'Aguardando a placa'}</span>
  </div>

  <div className="mining-stats" aria-label="Métricas da sessão">
   <div className="mining-metric"><small>Hashrate</small><b>{Math.round(status.rate||0).toLocaleString('pt-BR')} <i>H/s</i></b></div>
   <div className="mining-metric"><small>Temperatura</small><b>{status.temperature==null?'—':status.temperature.toFixed(1)+' °C'}</b></div>
   <div className="mining-metric"><small>Dificuldade da pool</small><b>{running&&status.difficulty!=null?status.difficulty:'—'}</b></div>
   <div className="mining-metric"><small>Shares aceitas</small><b>{status.accepted}</b></div>
   <div className="mining-metric"><small>Shares rejeitadas</small><b>{status.rejected}</b></div>
  </div>
  {(error||status.error)&&<div className="mining-notice error" role="alert"><b>Não foi possível concluir a ação</b><span>{error||status.error}</span></div>}
  <footer className="mining-footnote"><span aria-hidden="true">ⓘ</span><p>Os dados da pool são salvos localmente neste usuário do Windows. Use somente endereço público e dados de worker; nunca informe chave privada ou frase-semente. A placa pausa a mineração a 55 °C e retoma a 50 °C ou menos.</p></footer>
 </section>;
}
