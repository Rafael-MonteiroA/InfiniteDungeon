import React,{useState} from 'react';
import {PixelArt,HeroArt,rarityColor} from './PixelArt';
import {statText,setNames,setBonuses} from './ItemEnchant';
type Gear={id:number,kind:number,name:string,rarity:string,power:number,effectivePower?:number,equipped:boolean,effect?:string,
 affix?:number,gem?:number,set?:number,forged?:boolean};
type Props={items:Gear[],capacity?:number,appearance:number,classId:number,autoGear:boolean,onEquip:(id:number)=>void,onRemove:(slot:number)=>void,onDiscard:(id:number)=>Promise<boolean>};
const kinds=['Arma','Elmo','Armadura','Botas','Acessório'];
const art=['weapon','helmet','armor','boots','accessory'];
const rarityNames:Record<string,string>={Common:'Comum',Uncommon:'Incomum',Rare:'Raro',Epic:'Épico',Legendary:'Lendário',Mythic:'Mítico',Secret:'Secreto',Cosmic:'Cósmico'};
function bonus(g:Gear){return (g.effectivePower??g.power)*(g.kind===0||g.kind===3?2:1);}
function stat(k:number){return k===0||k===4?'ATK':k===3?'SPD':'DEF';}
export function Gallery({items,capacity,appearance,classId,autoGear,onEquip,onRemove,onDiscard}:Props){
 const [category,setCategory]=useState(0);
 const [filter,setFilter]=useState('all');
 const [pendingDelete,setPendingDelete]=useState<number|null>(null);
 const [deleting,setDeleting]=useState(false);
 const equipped=items.filter(i=>i.equipped);
 const stored=items.filter(i=>!i.equipped);
 const shown=stored.filter(i=>i.kind===category&&(filter==='all'||i.rarity===filter));
 const weapon=classId===2?'Adagas':classId===3?'Cajado':'Espada';
 const categories=[classId===2?'Adagas':classId===3?'Cajados':'Espadas','Elmos','Armaduras','Botas','Acessórios'];
 const artFor=(k:number)=>k===0?(classId===2?'daggers':classId===3?'staff':'weapon'):art[k];
 return <section className="gallery"><div className="eyebrow">ARSENAL</div><h2>Herói e equipamentos</h2>
 <h3 className="inventory-heading">Equipados</h3>
 <div className="loadout"><div className="portrait"><HeroArt appearance={appearance} classId={classId} equippedKinds={equipped.map(i=>i.kind)}/><small>HERÓI</small></div>
 <div className="slots">{kinds.map((name,k)=>{const item=equipped.find(i=>i.kind===k);return <div className="slot" key={k}>
 <PixelArt kind={artFor(k)} rarity={item?.rarity} size={38}/><span><b>{item?(item.name||(k===0?weapon:name)):(k===0?weapon:name)}</b><small>{item?(rarityNames[item.rarity]||item.rarity)+' · +'+bonus(item)+' '+stat(k):'Espaço vazio'}</small></span>
 {item&&!autoGear&&<button onClick={()=>onRemove(k)}>Remover</button>}</div>})}</div></div>
 {equipped.some(i=>i.set)&&<div className="skill-grid">{setNames.slice(1).map((name,n)=>{
  const count=equipped.filter(i=>i.set===n+1).length;
  return count>0&&<div className="skill-card" key={name}><b>Conjunto {name} · {count}/5</b>
   {setBonuses[n+1].map((b,j)=><small key={b}>{count>=(j===0?2:4)?'◆':'◇'} {b}</small>)}</div>;
 })}</div>}
 <div className="gallery-head"><div><h3 className="inventory-heading">Mochila</h3><small>{capacity===undefined?items.length+' itens':items.length+' / '+capacity+' espaços'}</small></div>
 <select aria-label="Filtrar por raridade" value={filter} onChange={e=>{setFilter(e.target.value);setPendingDelete(null);}}>
 <option value="all">Todas as raridades</option>
 {Object.entries(rarityNames).map(([v,n])=><option key={v} value={v}>{n}</option>)}</select></div>
 <div className="inventory-categories" role="group" aria-label="Categorias de equipamentos">
 {categories.map((name,k)=><button key={k} className={'inventory-category '+(category===k?'selected':'')}
 aria-pressed={category===k} onClick={()=>{setCategory(k);setPendingDelete(null);}}>
 <PixelArt kind={artFor(k)} size={36}/><span><b>{name}</b><small>{stored.filter(i=>i.kind===k).length} guardados</small></span>
 </button>)}</div>
 <div className="inventory-category-title"><h3>{categories[category]}</h3><small>{shown.length} exibido(s)</small></div>
 <div className="item-grid">{shown.map(item=>{const current=equipped.find(i=>i.kind===item.kind);
 const delta=bonus(item)-(current?bonus(current):0);
 return <article className="item-card" key={item.id} style={{'--rarity':rarityColor(item.rarity)} as React.CSSProperties}>
 <div className="item-image"><PixelArt kind={artFor(item.kind)} rarity={item.rarity} size={80}/></div>
 <small>{rarityNames[item.rarity]||item.rarity}</small><h3>{item.kind===0?weapon:item.name||kinds[item.kind]}</h3>
 <strong>+{bonus(item)} {stat(item.kind)}</strong>
 {!!item.affix&&<small>✦ {statText(item.affix,item.rarity)}</small>}
 {!!item.gem&&<small>◆ Gema · {statText(item.gem,item.rarity)}</small>}
 {!!item.set&&<small>Conjunto {setNames[item.set]}</small>}
 {item.effect&&<small>{item.effect==='leech'?'Roubo de vida · 8% do dano':'Gelo · desacelera inimigos'}</small>}
 <p className={delta>=0?'gain':'loss'}>{item.equipped?'Equipado':current?(delta>0?'+':'')+delta+' '+stat(item.kind)+' vs. atual':'Slot livre'}</p>
 <div className="row">{!autoGear&&<button onClick={()=>item.equipped?onRemove(item.kind):onEquip(item.id)}>{item.equipped?'Remover':'Equipar'}</button>}
 {!item.equipped&&pendingDelete!==item.id&&<button className="subtle" onClick={()=>setPendingDelete(item.id)}>Descartar</button>}</div>
 {pendingDelete===item.id&&<div className="delete-confirm" role="group" aria-label="Confirmar exclusão">
 <small>Excluir este item permanentemente?</small><div className="row">
 <button className="danger" disabled={deleting} onClick={async()=>{setDeleting(true);try{if(await onDiscard(item.id))setPendingDelete(null);}finally{setDeleting(false);}}}>Confirmar</button>
 <button disabled={deleting} onClick={()=>setPendingDelete(null)}>Cancelar</button></div></div>}
 </article>})}</div>
 {!shown.length&&<p>{stored.some(i=>i.kind===category)?'Nenhum item desta raridade na categoria.':'Nenhum item guardado nesta categoria.'}</p>}
 </section>;
}
export function FieldGuide({level,room,kills}:{level:number,room:number,kills:number}){
 const achievements=[['Primeiro combate','Derrote 1 inimigo',kills>=1],['Explorador','Alcance a sala 10',room>=10],['Veterano','Alcance o nível 5',level>=5],['Além da cripta','Alcance a sala 17',room>=17],['Caçador','Derrote 50 inimigos',kills>=50]] as const;
 return <section><h2>Jornada</h2><h3>Conquistas</h3><div className="achievement-grid">
 {achievements.map(([name,desc,done])=><div className={'achievement '+(done?'earned':'')} key={name}><b>{done?'◆':'◇'} {name}</b><small>{desc}</small></div>)}</div>
 <h3>Bestiário</h3><div className="bestiary">
 {([['skull','Esqueleto'],['bat','Morcego'],['slime','Slime'],['skull','Rei Esqueleto']] as const).map(([art,name],i)=><div key={name} className="beast"><PixelArt kind={art} rarity={i===3?'Epic':'Common'} size={52}/><span>{name}</span></div>)}
 </div></section>;
}
