import React,{useState} from 'react';
import {PixelArt} from './PixelArt';
type Item={id:number,kind:number,name:string,rarity:string,power:number,effectivePower?:number,equipped:boolean,upgradePrice?:number};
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
 return <article className="skill-card" key={item.id}>
 <div className="row"><PixelArt kind={item.kind===0?(classId===2?'daggers':classId===3?'staff':'weapon'):art[item.kind]} rarity={item.rarity} size={40}/><b>{item.kind===0?(classId===2?'Adagas':classId===3?'Cajado':names[0]):names[item.kind]} +{item.effectivePower??item.power}</b></div>
 <small>{item.equipped?'Equipado':'No inventário'}</small>
 <button disabled={busy||!price||gold<price} onClick={()=>void trade('UPGRADE_GEAR',{id:item.id})}>{price?'Melhorar · '+price+' ouro':'Poder máximo'}</button></article>;
 })}</div>{!items.length&&<p>Encontre ou compre uma peça para melhorar.</p>}</div>
 </section>;
}
