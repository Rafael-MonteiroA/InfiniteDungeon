import React,{useMemo,useState} from 'react';
import {PixelArt,rarityColor} from './PixelArt';
const kinds=['Arma','Elmo','Armadura','Botas','Acessório'];
const rarityNames:Record<string,string>={Common:'Comum',Uncommon:'Incomum',Rare:'Raro',Epic:'Épico',Legendary:'Lendário',Mythic:'Mítico',Secret:'Secreto',Cosmic:'Cósmico'};
type Piece={id:number,kind:number,rarity:string,equipped:boolean,forged?:boolean,power?:number,name?:string};
type Props={items:Piece[],essence:number,classId:number,onAction:(cmd:string,p?:object)=>Promise<boolean>};
function art(kind:number,classId:number){
 return kind===0?(classId===2?'daggers':classId===3?'staff':'weapon'):['weapon','helmet','armor','boots','accessory'][kind]||'accessory';
}
function label(p:Piece){return p.name||kinds[p.kind]||'Equipamento';}
function fill(first:number,available:Piece[]):number[]{
 const base=available.find(p=>p.id===first);
 if(!base)return [0,0,0];
 const matches=available.filter(p=>p.id!==first&&p.kind===base.kind&&p.rarity===base.rarity)
  .sort((a,b)=>(a.power||0)-(b.power||0)||a.id-b.id);
 return [first,matches[0]?.id||0,matches[1]?.id||0];
}
export function Fusion({items,essence,classId,onAction}:Props){
 const [ids,setIds]=useState([0,0,0]),[automatic,setAutomatic]=useState(true);
 const [slot,setSlot]=useState(0),[kind,setKind]=useState('all'),[page,setPage]=useState(0);
 const [confirm,setConfirm]=useState(false),[busy,setBusy]=useState(false);
 const available=useMemo(()=>items.filter(i=>!i.equipped&&!i.forged&&i.rarity!=='Cosmic'&&i.kind<5),[items]);
 const selected=ids.map(id=>available.find(p=>p.id===id));
 const base=selected[0];
 const valid=!!base&&new Set(ids).size===3&&selected.every(p=>p&&p.kind===base.kind&&p.rarity===base.rarity);
 const candidates=available.filter(p=>(kind==='all'||p.kind===Number(kind))&&
  (slot===0||!base||(p.kind===base.kind&&p.rarity===base.rarity)));
 const pages=Math.max(1,Math.ceil(candidates.length/24)),current=Math.min(page,pages-1);
 function choose(id:number){
  setConfirm(false);
  if(slot===0){
   if(automatic){setIds(fill(id,available));setSlot(id?1:0);}
   else {const p=available.find(i=>i.id===id);setIds([id,...ids.slice(1).map(n=>{
    const q=available.find(i=>i.id===n);return p&&q&&q.id!==id&&q.kind===p.kind&&q.rarity===p.rarity?n:0;
   })]);setSlot(id?1:0);}
  } else {
   setIds(ids.map((n,i)=>i===slot?id:n===id?0:n));
   if(slot<2)setSlot(2);
  }
  setPage(0);setKind('all');
 }
 function toggle(value:boolean){
  setAutomatic(value);setConfirm(false);
  if(value&&base){setIds(fill(base.id,available));setSlot(1);}
 }
 async function fuse(){
  if(!valid||!essence)return;
  setBusy(true);
  try{if(await onAction('FUSE_GEAR',{a:ids[0],b:ids[1],c:ids[2]})){
   setIds([0,0,0]);setSlot(0);setConfirm(false);setPage(0);
  }}finally{setBusy(false);}
 }
 return <section className="fusion-panel"><div className="eyebrow">FORJA · FUSÃO</div>
 <h2>Fusão de equipamentos</h2>
 <p>Combine três peças guardadas do mesmo tipo e raridade. A peça resultante sobe uma raridade. Custo · 1 essência de elite.</p>
 <label className="check-line"><input type="checkbox" checked={automatic} onChange={e=>toggle(e.target.checked)}/>
 Selecionar automaticamente as outras duas peças</label>
 <div className="fusion-slots">{selected.map((p,i)=><button key={i} className={'fusion-slot '+(slot===i?'active':'')} onClick={()=>{setSlot(i);setPage(0);setKind('all');setConfirm(false);}}>
 <span className="slot-number">PEÇA {i+1}</span>
 {p?<><span className="fusion-art" style={{'--rarity':rarityColor(p.rarity)} as React.CSSProperties}><PixelArt kind={art(p.kind,classId)} rarity={p.rarity} size={64}/></span>
 <b>{label(p)}</b><small>{rarityNames[p.rarity]} · #{p.id}</small></>:<><span className="empty-slot">＋</span><small>Selecionar peça</small></>}
 </button>)}</div>
 <div className="fusion-picker-head"><h3>Escolher peça {slot+1}</h3>
 <select aria-label="Filtrar tipo de equipamento" value={kind} onChange={e=>{setKind(e.target.value);setPage(0);}}>
 <option value="all">Todos os tipos</option>{kinds.map((k,i)=><option key={k} value={i}>{k}</option>)}</select></div>
 <div className="fusion-picker">{candidates.slice(current*24,current*24+24).map(p=><button key={p.id}
  className={'fusion-choice '+(ids[slot]===p.id?'active':'')} style={{'--rarity':rarityColor(p.rarity)} as React.CSSProperties}
  disabled={ids.some((id,i)=>i!==slot&&id===p.id)} onClick={()=>choose(p.id)}>
  <PixelArt kind={art(p.kind,classId)} rarity={p.rarity} size={42}/><span><b>{label(p)}</b><small>{rarityNames[p.rarity]} · #{p.id}</small></span></button>)}</div>
 {!candidates.length&&<p>Nenhuma peça disponível para esta seleção.</p>}
 {pages>1&&<div className="row"><button disabled={!current} onClick={()=>setPage(current-1)}>Anterior</button>
 <small>{current+1} / {pages}</small><button disabled={current+1>=pages} onClick={()=>setPage(current+1)}>Próxima</button></div>}
 <div className="fusion-footer"><small>Essências disponíveis · {essence}</small>
 {!confirm?<button className="primary" disabled={!valid||!essence} onClick={()=>setConfirm(true)}>Preparar fusão</button>:
 <div className="delete-confirm"><p>As três peças e uma essência serão consumidas permanentemente.</p>
 <div className="row"><button className="danger" disabled={busy||!valid||!essence} onClick={()=>void fuse()}>Confirmar fusão</button>
 <button onClick={()=>setConfirm(false)}>Cancelar</button></div></div>}</div>
 </section>;
}
