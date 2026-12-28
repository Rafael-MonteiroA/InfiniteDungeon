import React,{useState} from 'react';
import {HeroArt} from './PixelArt';
import {CompanionPortrait} from './CompanionPortrait';
type Action=(cmd:string,p?:object)=>Promise<boolean>;
type Relic={index:number,family:number,rarity:string,count:number};

const classes=[
 {name:'Guerreiro',desc:'Couraça reduz o dano recebido em 8%. Fúria aumenta o dano em 10% abaixo de metade da vida.'},
 {name:'Assassino',desc:'Ataca mais rápido. Golpe furtivo causa 25% de dano extra a cada terceiro ataque.'},
 {name:'Mago',desc:'Ataca de longe. Flecha glacial causa 30% de dano extra e desacelera a cada quarto ataque.'}
];
const companions=[
 {name:'Guardião',desc:'Emite uma aura de cura a cada 5 segundos. A cura cresce com o nível.'},
 {name:'Fagulha',desc:'Concede escudo periódico ao herói e aumenta o dano dos ataques.'},
 {name:'Batedor',desc:'Encontra ouro extra por vitória. A coleta melhora com o nível.'}
];
const families=['Guardião · reduz dano','Fúria · aumenta dano','Prosperidade · ouro extra'];
const rarity:Record<string,string>={Common:'Comum',Uncommon:'Incomum',Rare:'Raro',Epic:'Épico',Legendary:'Lendário',Mythic:'Mítico',Secret:'Secreto',Cosmic:'Cósmico'};
export function CreateCharacter({onAction,existing=false,supported=true,current=1}:{onAction:Action,existing?:boolean,supported?:boolean,current?:number}){
 const [choice,setChoice]=useState(current||1),[busy,setBusy]=useState(false);
 const [confirm,setConfirm]=useState(false),[text,setText]=useState('');
 const [autoGear,setAutoGear]=useState(true);
 return <section className="creation-panel"><div className="eyebrow">NOVA JORNADA</div><h2>Criação de personagem</h2>
 <p>Escolha sua classe. Ela permanece fixa durante toda a jornada.</p>
 {!supported&&<p role="status">Conecte a LilyGO com o firmware 0.9.1 ou superior para iniciar uma jornada.</p>}
 {existing&&<p>Seu personagem atual é {classes[current-1]?.name||'Guerreiro'}. Iniciar uma nova jornada apaga o progresso atual.</p>}
 <div className="skill-grid">{classes.map((c,i)=><article className={'skill-card '+(choice===i+1?'selected-class':'')} key={c.name}>
 <HeroArt appearance={i} classId={i+1} equippedKinds={[0,1,2,3]}/><h3>{c.name}</h3><p>{c.desc}</p>
 <button onClick={()=>setChoice(i+1)}>{choice===i+1?'Selecionada':'Selecionar'}</button></article>)}</div>
 <label className="check-line"><input type="checkbox" checked={autoGear} onChange={e=>setAutoGear(e.target.checked)}/> Iniciar com modo 100% AFK de equipamentos</label>
 {autoGear&&<p>O AFK equipa melhorias, gasta ouro e essências em peças, distribui habilidades e pode apagar equipamentos inferiores.</p>}
 {!confirm?<button className="primary" disabled={busy||!supported} onClick={()=>existing?setConfirm(true):void start(false)}>{existing?'Nova jornada':'Iniciar jornada'}</button>:<div className="delete-confirm">
 <p>Esta ação apaga permanentemente o personagem atual. Digite APAGAR para confirmar.</p>
 <input aria-label="Confirmação da nova jornada" value={text} onChange={e=>setText(e.target.value)}/>
 <button className="danger" disabled={busy||text!=='APAGAR'} onClick={()=>void start(true)}>Confirmar nova jornada</button>
 <button disabled={busy} onClick={()=>{setConfirm(false);setText('');}}>Cancelar</button></div>}
 </section>;
 async function start(reset:boolean){
  setBusy(true);
  try{if(await onAction(reset?'NEW_CHARACTER':'CREATE_CHARACTER',{classId:choice,confirmation:text,autoGear})){setConfirm(false);setText('');}}
  finally{setBusy(false);}
 }
}
export function CompanionSelect({id,owned=0,found=0,levels=[],gear=[],missions=[],materials=0,accessories=[],equippedAccessories=[],onAction,supported=true}:{id:number,owned?:number,found?:number,levels?:number[],gear?:number[],missions?:number[],materials?:number,accessories?:number[],equippedAccessories?:number[],onAction:Action,supported?:boolean}){
 const [busy,setBusy]=useState(false);
 async function select(next:number){setBusy(true);try{await onAction('SET_COMPANION',{id:next});}finally{setBusy(false);}}
 return <section><div className="eyebrow">CRIATURAS</div><h2>Companheiros</h2>
 <p>Missões avançam enquanto o herói explora. Enviar um companheiro ativo o retira da equipe até retornar. Recolher antes do fim perde a recompensa da missão.</p>
 <p>Cada sala tem 0,1% de chance de esconder um companheiro. Derrote os monstros da sala para recrutá-lo automaticamente.</p>
 {!supported&&<p role="status">Atualize o firmware para 0.9.2 para descobrir companheiros.</p>}
 {!!found&&<p className="skill-notice" role="status">Companheiro encontrado nesta sala! Derrote os inimigos para recrutá-lo.</p>}
 <div className="skill-grid companion-grid">{companions.map((c,i)=>{
  const n=i+1,unlocked=!!(owned&(1<<i));
  return <article className={'skill-card companion-card '+(unlocked?'':'companion-locked')} key={n}>
   <CompanionPortrait id={n} stage={(levels[i]||1)>=15?3:(levels[i]||1)>=5?2:1}/><h3>{c.name}</h3><p>{c.desc}</p>
   {unlocked&&<small>Nível {levels[i]||1} · Evolução {(levels[i]||1)>=15?3:(levels[i]||1)>=5?2:1}/3</small>}
   <small>{unlocked?'Recrutado':'Não encontrado'}</small>
   {unlocked&&gear.length>0&&<div><small>Acessório · nível {gear[i]||0}/3 · materiais {materials}</small>
    {['Amuleto de cura','Broquel','Bolsa de coleta'].map((name,j)=><div className="row" key={name}><small>{name}</small>
     <button disabled={!supported||busy||(!(accessories[i]&(1<<j))&&materials<3)} onClick={async()=>{setBusy(true);try{
      if(accessories[i]&(1<<j))await onAction('EQUIP_COMPANION_ACCESSORY',{id:n,accessory:j+1});
      else await onAction('CRAFT_COMPANION_ACCESSORY',{id:n,accessory:j+1});
     }finally{setBusy(false);}}}>{equippedAccessories[i]===j+1?'Equipado':(accessories[i]&(1<<j))?'Equipar':'Criar · 3'}</button></div>)}
    <button disabled={!supported||busy||!equippedAccessories[i]||gear[i]>=3||materials<2*((gear[i]||0)+1)}
     onClick={async()=>{setBusy(true);try{await onAction('UPGRADE_COMPANION_GEAR',{id:n});}finally{setBusy(false);}}}>Melhorar acessório</button>
   </div>}
   <button disabled={!supported||!unlocked||busy||id===n||!!missions[i]} onClick={()=>void select(n)}>{id===n?'Equipado':missions[i]?'Em missão':unlocked?'Equipar':'Bloqueado'}</button>
   {unlocked&&missions.length>0&&<div><small>{missions[i]?'Missão · '+missions[i]+' salas restantes':'Missão de coleta · 5 salas'}</small>
    <button disabled={!supported||busy} onClick={async()=>{setBusy(true);try{await onAction('SET_COMPANION_MISSION',{id:n,start:!missions[i]});}finally{setBusy(false);}}}>
     {missions[i]?'Recolher companheiro':'Enviar para missão'}</button></div>}
  </article>;
 })}</div>
 <button disabled={!supported||!id||busy} onClick={()=>void select(0)}>Explorar sem companheiro</button>
 </section>;
}
export function Relics({relics=[],slots=[0,0,0],onAction,supported=true}:{relics?:Relic[],slots?:number[],onAction:Action,supported?:boolean}){
 return <section><div className="eyebrow">ARTEFATOS</div><h2>Relíquias</h2>
 <p>Chefes especiais têm 5% de chance de aparecer em salas de chefe. Cada vitória garante uma relíquia. Em cada família, a relíquia equipada mais rara define o bônus.</p>
 {!supported&&<p>Disponível com firmware 0.9 ou superior.</p>}
 <div className="skill-grid">{slots.map((index,slot)=><label key={slot}>Espaço {slot+1}
 <select disabled={!supported} value={index} onChange={e=>void onAction('EQUIP_RELIC',{slot,index:Number(e.target.value)})}>
 <option value={0}>Vazio</option>{relics.map(r=><option key={r.index} value={r.index}>{families[r.family]} · {rarity[r.rarity]} ({r.count})</option>)}
 </select></label>)}</div>
 <div className="skill-grid">{relics.map(r=><article className="skill-card" key={r.index}>
 <b>◆ {families[r.family]}</b><small>{rarity[r.rarity]} · {r.count} unidade(s)</small></article>)}</div>
 {!relics.length&&<p>Nenhuma relíquia encontrada. Derrote um chefe especial para obter a primeira.</p>}</section>;
}
