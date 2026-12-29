import React,{useState} from 'react';
import {PixelArt} from './PixelArt';
type Item={id:number,kind:number,name:string,rarity:string,power:number,effectivePower?:number,equipped:boolean,upgradePrice?:number};
const rarityIndex:Record<string,number>={Common:0,Uncommon:1,Rare:2,Epic:3,Legendary:4,Mythic:5,Secret:6,Cosmic:7};
function maxUpgradePlan(item:Item,gold:number,maxPower:number){
 let power=item.power,cost=0,levels=0;
 while(power<maxPower){
  const next=power*15+(rarityIndex[item.rarity]??0)*5;
  if(gold-cost<next)break;
  cost+=next;power++;levels++;
 }
 return {levels,cost,power};
}
export type MarketData={portalShards?:number,portalAttunement?:number,potionPrice:number,gearPrice:number,maxPotions:number,maxPower:number,gearSpace:boolean,upgrades:{id:number,price:number}[]};
const art=['weapon','helmet','armor','boots','accessory'];
const names=['Arma','Elmo','Armadura','Botas','Acessório'];
export function Market({data,supported,gold,potions,items,classId=1,bulkSupported=false,onAction}:{data:MarketData|null,supported:boolean,gold:number,potions:number,items:Item[],classId?:number,bulkSupported?:boolean,onAction:(cmd:string,p?:object)=>Promise<boolean>}){
 const [busy,setBusy]=useState(false);
 async function trade(cmd:string,p:object={}){if(busy)return;setBusy(true);try{await onAction(cmd,p);}finally{setBusy(false);}}
 if(!supported)return <section><h2>Mercado e forja</h2><p>Atualize o firmware da LilyGO para 0.7 para usar o mercado e a forja.</p></section>;
 if(!data)return <section>Carregando mercado…</section>;
 return <section><div className="section-heading"><div><div className="eyebrow">COMÉRCIO</div><h2>Mercado e forja</h2></div><div className="point-pill">{gold} ouro</div></div>
 <p>Compre suprimentos ou melhore seus equipamentos com ouro.</p>
 <div className="equipped-showcase"><div className="equipped-showcase-heading"><div><div className="eyebrow">CONFIGURAÇÃO ATUAL</div><h3>Equipado no personagem</h3></div><span>{items.filter(item=>item.equipped).length} / 5</span></div>
 <div className="equipped-showcase-grid">{names.map((name,kind)=>{
  const item=items.find(i=>i.equipped&&i.kind===kind);
  const artKind=kind===0?(classId===2?'daggers':classId===3?'staff':'weapon'):art[kind];
  return <article className={'equipped-piece '+(item?'filled':'empty')} key={kind}>
   <PixelArt kind={artKind} rarity={item?.rarity} size={50}/>
   <div className="equipped-piece-info"><small>{name}</small><b>{item?(item.kind===0?(classId===2?'Adagas':classId===3?'Cajado':'Espada'):item.name||name):'Vazio'}</b>
   {item&&<><span>+{item.effectivePower??item.power} poder</span>{(()=>{
    const price=item.upgradePrice??data.upgrades.find(u=>u.id===item.id)?.price??0;
    const plan=maxUpgradePlan(item,gold,data.maxPower);
    return <div className="equipped-upgrades" aria-label={'Melhorias de '+(item.name||name)}>
     <button disabled={busy||!price||gold<price} title={price?'Aumentar um nível por '+price+' ouro':'Esta peça já chegou ao limite'} onClick={()=>void trade('UPGRADE_GEAR',{id:item.id})}>+1 · {price} ouro</button>
     <button className="primary" disabled={busy||plan.levels===0} title={plan.levels?'Subir '+plan.levels+' nível(is) usando '+plan.cost+' ouro':'Sem saldo para outra melhoria'} onClick={()=>void trade('UPGRADE_GEAR_MAX',{id:item.id})}>Máximo · +{plan.levels}</button>
    </div>;
   })()}</>}</div>
  </article>;
 })}</div></div>
 <div className="skill-group"><div className="skill-group-heading"><span className="skill-seal">◆</span><h3>Mercado</h3></div>
 <div className="skill-grid">
 <article className="skill-card"><b>Poção de cura</b><small>{potions} / {data.maxPotions} no inventário</small>
 <button className="primary" disabled={busy||gold<data.potionPrice||potions>=data.maxPotions} onClick={()=>void trade('BUY_POTION')}>Comprar · {data.potionPrice} ouro</button>
 {bulkSupported&&<button disabled={busy||Math.min(data.maxPotions-potions,Math.floor(gold/data.potionPrice))<=0}
 onClick={()=>void trade('BUY_MAX_POTIONS')}>Comprar máximo · {Math.max(0,Math.min(data.maxPotions-potions,Math.floor(gold/data.potionPrice)))}</button>}
 {bulkSupported&&<small>Usa até {Math.max(0,Math.min(data.maxPotions-potions,Math.floor(gold/data.potionPrice)))*data.potionPrice} de ouro.</small>}</article>
 <article className="skill-card"><b>Equipamento surpresa</b><small>Peça aleatória para o inventário.</small>
 <button className="primary" disabled={busy||gold<data.gearPrice||!data.gearSpace} onClick={()=>void trade('BUY_GEAR')}>Comprar · {data.gearPrice} ouro</button></article>
 </div></div>
 {data.portalShards!==undefined&&<div className="skill-group"><h3>Relicário dimensional</h3>
 <p>Troque 3 fragmentos dos guardiões dimensionais por um equipamento mítico, secreto ou cósmico. Fragmentos disponíveis · {data.portalShards}</p>
 <p>Ressonância dimensional · nível {data.portalAttunement||0}/10. Cada nível concede 2 de vida máxima permanente.</p>
 <button disabled={busy||(data.portalAttunement||0)>=10||data.portalShards<3+(data.portalAttunement||0)} onClick={()=>void trade('ATTUNE_PORTAL')}>Aumentar ressonância · {3+(data.portalAttunement||0)} fragmentos</button>
 <button disabled={busy||data.portalShards<3||!data.gearSpace} onClick={()=>void trade('EXCHANGE_PORTAL')}>Abrir recompensa dimensional</button></div>}
 <div className="skill-group"><div className="skill-group-heading"><span className="skill-seal">✦</span><h3>Forja</h3></div>
 <p>Melhore o poder de uma peça equipada ou guardada até +{data.maxPower}.</p>
 <div className="skill-grid">{items.map(item=>{
 const price=item.upgradePrice??data.upgrades.find(u=>u.id===item.id)?.price??0;
 const plan=maxUpgradePlan(item,gold,data.maxPower);
 return <article className={'skill-card forge-piece '+(item.equipped?'is-equipped':'')} key={item.id}>
 <div className="row forge-piece-heading"><PixelArt kind={item.kind===0?(classId===2?'daggers':classId===3?'staff':'weapon'):art[item.kind]} rarity={item.rarity} size={44}/><div><b>{item.kind===0?(classId===2?'Adagas':classId===3?'Cajado':'Espada'):item.name||names[item.kind]} · +{item.effectivePower??item.power}</b><small>{item.equipped?'◆ Equipado no personagem':'Na mochila'} · {item.rarity}</small></div></div>
 <div className="forge-piece-actions"><button disabled={busy||!price||gold<price} onClick={()=>void trade('UPGRADE_GEAR',{id:item.id})}>{price?'Melhorar +1 · '+price+' ouro':'Poder máximo'}</button>
 <button className="primary" disabled={busy||plan.levels===0} title={plan.levels?'Eleva até +'+plan.power+' usando '+plan.cost+' ouro':'Sem ouro para a próxima melhoria'} onClick={()=>void trade('UPGRADE_GEAR_MAX',{id:item.id})}>{plan.levels?'Melhoria máxima · +'+plan.levels:'Melhoria máxima'}</button></div>
 <small>{plan.levels?'Até +'+plan.power+' com '+plan.cost+' ouro disponível.':item.power>=data.maxPower?'Esta peça já atingiu o limite.':'Ouro insuficiente para a próxima melhoria.'}</small></article>;
 })}</div>{!items.length&&<p>Encontre ou compre uma peça para melhorar.</p>}</div>
 </section>;
}
