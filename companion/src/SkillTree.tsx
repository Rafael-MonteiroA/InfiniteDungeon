import React,{useState} from 'react';
import catalog from './skillCatalog.json';
export type Skill={id:number,name:string,description:string,level:number,prerequisite:number,unlocked:boolean,branch?:number};
export type Skills={points:number,skills:Skill[]};
const branches=['Combate','Defesa','Mobilidade','Saque'];
const seals=['✦','⬡','➶','◆'];
export function SkillTree({data,level,onUnlock}:{data:Skills,level:number,onUnlock:(id:number)=>void}){
 const [branch,setBranch]=useState(-1);
 const reported=new Map(data.skills.map(s=>[s.id,s]));
 const entries=catalog.map(s=>{
  const live=reported.get(s.id);
  return {...s,unlocked:live?.unlocked??false,supported:!!live,
   level:live?.level??s.level,prerequisite:live?.prerequisite??s.prerequisite};
 });
 const supported=entries.filter(s=>s.supported).length;
 const groups=branches.map((name,id)=>({name,id,skills:entries.filter(s=>s.branch===id)}))
  .filter(g=>branch===-1||g.id===branch);
 return <section className="skill-panel">
 <div className="section-heading"><div><div className="eyebrow">PROGRESSÃO</div><h2>Árvore de habilidades</h2></div>
 <div className="point-pill">{data.points} pontos disponíveis</div></div>
 <p>Explore os {catalog.length} talentos e seus pré-requisitos.</p>
 {supported<catalog.length&&<div className="skill-notice" role="status">
 <b>Firmware antigo detectado · {supported} de {catalog.length} habilidades disponíveis na placa.</b>
 <span>Todos os talentos estão visíveis. Atualize a LilyGO para a versão 0.9.16 para desbloquear os novos.</span>
 </div>}
 <div className="branch-tabs" role="tablist" aria-label="Caminhos de habilidades">
 <button role="tab" aria-selected={branch===-1} className={branch===-1?'selected':''} onClick={()=>setBranch(-1)}>Todos · {catalog.length}</button>
 {branches.map((b,i)=><button role="tab" aria-selected={branch===i} className={branch===i?'selected':''} key={b} onClick={()=>setBranch(i)}><span aria-hidden="true">{seals[i]}</span> {b} · {entries.filter(s=>s.branch===i).length}</button>)}
 </div>
 {groups.map(g=><div className="skill-group" key={g.id}>
 <div className="skill-group-heading"><span className="skill-seal" aria-hidden="true">{seals[g.id]}</span><h3>{g.name}</h3><small>{g.skills.filter(s=>s.unlocked).length} / {g.skills.length} desbloqueadas</small></div>
 <div className="skill-grid">{[...g.skills].sort((a,b)=>a.level-b.level||a.id-b.id).map(s=>{
  const parent=entries.find(p=>p.id===s.prerequisite);
  const ready=s.supported&&!s.unlocked&&data.points>0&&level>=s.level&&(!parent||parent.unlocked);
  const reason=!s.supported?'Requer firmware 0.6':s.unlocked?'Desbloqueada':level<s.level?'Requer nível '+s.level:parent&&!parent.unlocked?'Requer '+parent.name:!data.points?'Sem pontos':'Disponível';
  return <article className={'skill-card '+(s.unlocked?'unlocked':ready?'ready':!s.supported?'unsupported':'')} key={s.id}>
   <div className="skill-title"><span className="skill-seal" aria-hidden="true">{seals[g.id]}</span><b>{s.name}</b><small>NV {s.level}</small></div>
   <p>{s.description}</p>
   <small className="skill-prereq">{parent?'Requer · '+parent.name:'Talento inicial'}</small>
   {ready?<button className="primary" onClick={()=>onUnlock(s.id)}>Desbloquear</button>:<span className="skill-state">{reason}</span>}
  </article>;
 })}</div></div>)}
 </section>;
}
