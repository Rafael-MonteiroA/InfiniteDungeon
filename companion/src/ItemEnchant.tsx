import React,{useState} from 'react';

export type EnchantItem={id:number,kind:number,rarity:string,affix?:number,gem?:number,set?:number,
 forged?:boolean,enchantChance?:number,gemChance?:number,equipped:boolean};
export const rarityList=['Common','Uncommon','Rare','Epic','Legendary','Mythic','Secret','Cosmic'];
const labels=['Nenhum','Ataque','Crítico','Roubo de vida','Defesa','Vida','Cura de poção','Velocidade','Esquiva','Sorte'];
export const choices=[[1,2,3],[4,5,6],[4,5,6],[7,8,6],[9,5,6]];
export const setNames=['Sem conjunto','Bastião','Caminhante','Explorador'];
export const setBonuses=[
 ['', ''],
 ['2 peças · +2 defesa','4 peças · +15 vida'],
 ['2 peças · +3 velocidade','4 peças · +3 cura de poção'],
 ['2 peças · +3% sorte','4 peças · +4% esquiva']
];
export function statText(stat:number,rarity:string){
 const rank=Math.max(1,rarityList.indexOf(rarity)+1);
 const amount=stat===1||stat===2?rank*2:stat===5?rank*5:rank;
 return '+'+amount+([2,3,8,9].includes(stat)?'% ':' ')+(labels[stat]||'Atributo');
}
export function ItemEnchant({items,fragments,onAction}:{items:EnchantItem[],fragments?:number,
 onAction:(cmd:string,p?:object)=>Promise<boolean>}){
 const [id,setId]=useState(0),[choice,setChoice]=useState(0),[gem,setGem]=useState(false);
 const [confirm,setConfirm]=useState(false),[busy,setBusy]=useState(false);
 const item=items.find(i=>i.id===id);
 const options=item?(choices[item.kind]||[]).filter(s=>s!==(gem?item.gem:item.affix)):[];
 const selected=options[choice]??options[0];
 const chance=gem?item?.gemChance:item?.enchantChance;
 const cost=gem?2:1;
 function reset(){setConfirm(false);setChoice(0);}
 async function forge(){
  if(!item||selected===undefined)return;
  if(!confirm){setConfirm(true);return;}
  setBusy(true);
  try{if(await onAction(gem?'FORGE_GEM':'FORGE_ENCHANT',{id:item.id,choice:choices[item.kind].indexOf(selected)}))setConfirm(false);}
  finally{setBusy(false);}
 }
 return <section><div className="eyebrow">FORJA</div><h2>Encantamentos e gemas</h2>
 {fragments===undefined?<p>Atualize o firmware para usar fragmentos de chefes.</p>:<>
 <p>Chefes comuns deixam 1 fragmento e chefes especiais deixam 3. A raridade determina a força do atributo e a chance de sucesso.</p>
 <b>Fragmentos disponíveis · {fragments}</b>
 <div className="row"><label><input type="radio" checked={!gem} onChange={()=>{setGem(false);reset();}}/> Encantar</label>
 <label><input type="radio" checked={gem} onChange={()=>{setGem(true);reset();}}/> Encaixar gema</label></div>
 <label>Equipamento<select value={id} onChange={e=>{setId(Number(e.target.value));reset();}}>
 <option value={0}>Selecione uma peça</option>
 {items.map(i=><option key={i.id} value={i.id}>#{i.id} · {['Arma','Elmo','Armadura','Botas','Acessório'][i.kind]} · {i.rarity}</option>)}</select></label>
 {item&&<><label>Atributo<select value={selected??''} onChange={e=>{setChoice(options.indexOf(Number(e.target.value)));setConfirm(false);}}>
 {options.map(s=><option key={s} value={s}>{statText(s,item.rarity)}</option>)}</select></label>
 <p>Chance de sucesso · {chance}% · Custo · {cost} fragmento(s). Em caso de falha, os fragmentos são consumidos e a peça permanece intacta.</p>
 {confirm&&<p>Confirmar a tentativa? {gem&&item.gem?'A gema atual será substituída se a tentativa funcionar.':!gem?'O encantamento atual será substituído se a tentativa funcionar.':''}</p>}
 <div className="row"><button className="primary" disabled={busy||fragments<cost||selected===undefined} onClick={()=>void forge()}>{confirm?'Confirmar tentativa':'Preparar melhoria'}</button>
 {confirm&&<button onClick={()=>setConfirm(false)}>Cancelar</button>}</div></>}
 </>}
 </section>;
}
