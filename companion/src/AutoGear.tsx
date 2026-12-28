import React,{useState} from 'react';
export function AutoGear({enabled,onChange}:{enabled?:boolean,onChange:(enabled:boolean)=>Promise<boolean>}){
 const [confirm,setConfirm]=useState(false),[busy,setBusy]=useState(false);
 async function change(value:boolean){
  setBusy(true);try{if(await onChange(value))setConfirm(false);}finally{setBusy(false);}
 }
 return <section><div className="eyebrow">EXPLORAÇÃO AUTOMÁTICA</div><h2>Modo 100% AFK</h2>
 <p>Equipa melhorias, usa ouro para melhorar peças equipadas, funde três peças do mesmo tipo e raridade com essência e distribui pontos de habilidade automaticamente.</p>
 <p>O ateliê mantém uma reserva de 24 de ouro. Peças inferiores podem ser excluídas permanentemente. Pontos de habilidade gastos permanecem desbloqueados.</p>
 <p>Companheiros e relíquias permanecem intactos. O filtro de raridade é aplicado antes de equipar novos itens.</p>
 {enabled===undefined?<p>Atualize o firmware para 0.9.3.</p>:enabled?
 <button disabled={busy} onClick={()=>void change(false)}>Desativar modo AFK</button>:
 !confirm?<button className="primary" onClick={()=>setConfirm(true)}>Ativar modo AFK</button>:
 <div className="delete-confirm"><p>O AFK pode excluir equipamentos inferiores já guardados e gastar ouro, essências e pontos de habilidade. Confirmar?</p>
 <button className="danger" disabled={busy} onClick={()=>void change(true)}>Confirmar e ativar</button>
 <button disabled={busy} onClick={()=>setConfirm(false)}>Cancelar</button></div>}
 <small>Estado · {enabled?'Ativo':'Desativado'}</small></section>;
}
