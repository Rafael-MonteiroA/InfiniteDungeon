import React,{useEffect,useState} from 'react';
type Item={id:number,rarity:string,equipped:boolean};
type Inventory={items:Item[],autoDiscardMask?:number,autoDiscardBoss?:boolean,autoDiscarded?:number};
const rarities=[
 ['Common','Comum'],['Uncommon','Incomum'],['Rare','Raro'],['Epic','Épico'],
 ['Legendary','Lendário'],['Mythic','Mítico'],['Secret','Secreto'],['Cosmic','Cósmico']
] as const;
export function AutoDiscard({inventory,onSave}:{inventory:Inventory,onSave:(mask:number,boss:boolean,purge:boolean)=>Promise<boolean>}){
 const [mask,setMask]=useState(0),[boss,setBoss]=useState(false),[purge,setPurge]=useState(false);
 const [confirm,setConfirm]=useState(false),[busy,setBusy]=useState(false);
 useEffect(()=>{
  setMask(inventory.autoDiscardMask||0);setBoss(inventory.autoDiscardBoss||false);
  setPurge(false);setConfirm(false);
 },[inventory.autoDiscardMask,inventory.autoDiscardBoss]);
 if(inventory.autoDiscardMask===undefined)return <section><h2>Descarte automático</h2><p>Atualize o firmware para 0.8.3 para configurar o filtro.</p></section>;
 const matching=inventory.items.filter(i=>!i.equipped&&rarities.some(([key],n)=>i.rarity===key&&!!(mask&(1<<n)))).length;
 const changed=mask!==inventory.autoDiscardMask||boss!==!!inventory.autoDiscardBoss;
 async function save(){
  if(purge&&!confirm){setConfirm(true);return;}
  setBusy(true);
  try{if(await onSave(mask,boss,purge)){setConfirm(false);setPurge(false);}}finally{setBusy(false);}
 }
 function toggle(n:number){setMask(m=>m^(1<<n));setConfirm(false);}
 return <section><div className="eyebrow">ORGANIZAÇÃO</div><h2>Descarte automático</h2>
 <p>Selecione as raridades que serão excluídas ao coletar novos itens. Sem seleções, o filtro fica desligado.</p>
 <div className="rarity-checks">{rarities.map(([key,label],n)=><label key={key}>
 <input type="checkbox" checked={!!(mask&(1<<n))} onChange={()=>toggle(n)}/>{label}</label>)}</div>
 <label className="check-line"><input type="checkbox" checked={boss} onChange={e=>{setBoss(e.target.checked);setConfirm(false);}}/>
 Incluir novos itens de chefes no filtro</label>
 <label className="check-line"><input type="checkbox" checked={purge} onChange={e=>{setPurge(e.target.checked);setConfirm(false);}}/>
 Excluir também itens já guardados que correspondem ao filtro ({matching})</label>
 <p>Equipados e recompensas reservadas ficam protegidos. Compras no mercado não passam pelo filtro de coleta. A limpeza opcional inclui peças compradas guardadas. A exclusão é permanente.</p>
 {confirm&&<div className="delete-confirm"><b>Excluir permanentemente {matching} item(ns) do inventário?</b></div>}
 <div className="row"><button className={confirm?'danger':'primary'} disabled={busy||(!changed&&!purge)} onClick={()=>void save()}>
 {confirm?'Confirmar exclusão':'Salvar filtro'}</button>
 {confirm&&<button disabled={busy} onClick={()=>setConfirm(false)}>Cancelar</button>}</div>
 <small>Descartados automaticamente · {inventory.autoDiscarded||0}</small>
 </section>;
}
