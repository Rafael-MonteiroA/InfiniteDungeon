import React,{useState} from 'react';
export type Skill={id:number,name:string,description:string,level:number,prerequisite:number,unlocked:boolean,branch?:number};
export type Skills={points:number,skills:Skill[]};
const branches=['Combate','Defesa','Mobilidade','Saque'];
const seals=['✦','⬡','➶','◆'];
const legacyBranch=[0,0,1,1,2,2,3,3];
export function SkillTree({data,level,onUnlock}:{data:Skills,level:number,onUnlock:(id:number)=>void}){
 const [branch,setBranch]=useState(0);
 const branchOf=(s:Skill)=>s.branch??legacyBranch[s.id]??0;
 const nodes=data.skills.filter(s=>branchOf(s)===branch);
 const positions=new Map<number,{x:number,y:number,depth:number}>();
 const rows:Skill[][]=[];
 function depth(s:Skill,seen=new Set<number>()):number{
  if(s.prerequisite<0||seen.has(s.id))return 0;
  const parent=nodes.find(n=>n.id===s.prerequisite);
  if(!parent)return 0;
  seen.add(s.id);return 1+depth(parent,seen);
 }
 nodes.forEach(s=>{const d=depth(s);(rows[d]??=[]).push(s);});
 rows.forEach((row,d)=>row.forEach((s,i)=>positions.set(s.id,{x:100*(i+0.5)/row.length,y:d*158+76,depth:d})));
 const height=Math.max(1,rows.length)*158;
 return <section className="skill-panel"><div className="section-heading"><div><div className="eyebrow">PROGRESSÃO</div><h2>Árvore de habilidades</h2></div><div className="point-pill">{data.points} pontos disponíveis</div></div>
 <p>Ganhe um ponto por nível e escolha melhorias em cada caminho.</p>
 <div className="branch-tabs" role="tablist" aria-label="Caminhos de habilidades">{branches.map((b,i)=><button role="tab" aria-selected={branch===i} className={branch===i?'selected':''} key={b} onClick={()=>setBranch(i)}><span aria-hidden="true">{seals[i]}</span> {b}</button>)}</div>
 <div className="tree-canvas" style={{height}}>
 <svg className="tree-lines" viewBox={'0 0 100 '+height} preserveAspectRatio="none" aria-hidden="true">
 {nodes.map(s=>{const a=positions.get(s.prerequisite),b=positions.get(s.id);return a&&b?<path key={s.id} d={`M ${a.x} ${a.y+63} V ${(a.y+b.y)/2} H ${b.x} V ${b.y-63}`} className={s.unlocked?'lit':''} vectorEffect="non-scaling-stroke"/>:null;})}
 </svg>
 {nodes.map(s=>{const pos=positions.get(s.id)!;const prereq=data.skills.find(n=>n.id===s.prerequisite);
 const ready=!s.unlocked&&data.points>0&&level>=s.level&&(!prereq||prereq.unlocked);
 const reason=s.unlocked?'Desbloqueada':level<s.level?'Nível '+s.level:prereq&&!prereq.unlocked?'Requer '+prereq.name:!data.points?'Sem pontos':'Disponível';
 return <article key={s.id} className={'skill-node '+(s.unlocked?'unlocked':ready?'ready':'')} style={{left:pos.x+'%',top:pos.y,width:rows[pos.depth].length>1?'calc('+100/rows[pos.depth].length+'% - 12px)':'min(340px, 90%)'}}>
 <div className="skill-title"><span className="skill-seal" aria-hidden="true">{seals[branch]}</span><b>{s.name}</b><small>NV {s.level}</small></div><p>{s.description}</p>
 <button disabled={!ready} onClick={()=>onUnlock(s.id)}>{ready?'Desbloquear':reason}</button></article>;})}
 </div></section>;
}
