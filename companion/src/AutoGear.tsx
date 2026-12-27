import React,{useState} from 'react';
export function AutoGear({enabled,onChange}:{enabled?:boolean,onChange:(enabled:boolean)=>Promise<boolean>}){
 const [confirm,setConfirm]=useState(false),[busy,setBusy]=useState(false);
 async function change(value:boolean){
  setBusy(true);try{if(await onChange(value))setConfirm(false);}finally{setBusy(false);}
 }
 return <section><div className="eyebrow">EXPLORAÇÃO AUTOMÁTICA</div><h2>Modo 100% AFK</h2>
 <p>Equipa automaticamente o melhor item de cada espaço. Compara poder e, em caso de empate, raridade. Os itens inferiores são excluídos permanentemente.</p>
 <p>Companheiros e relíquias permanecem intactos. O modo AFK tem prioridade sobre o filtro de raridade.</p>
 {enabled===undefined?<p>Atualize o firmware para 0.9.3.</p>:enabled?
 <button disabled={busy} onClick={()=>void change(false)}>Desativar modo AFK</button>:
 !confirm?<button className="primary" onClick={()=>setConfirm(true)}>Ativar modo AFK</button>:
 <div className="delete-confirm"><p>Isso também exclui equipamentos inferiores já guardados. Confirmar?</p>
 <button className="danger" disabled={busy} onClick={()=>void change(true)}>Confirmar e ativar</button>
 <button disabled={busy} onClick={()=>setConfirm(false)}>Cancelar</button></div>}
 <small>Estado · {enabled?'Ativo':'Desativado'}</small></section>;
}
