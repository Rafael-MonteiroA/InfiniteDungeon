import React from 'react';

// Original pixel portraits for the three dungeon companions.
export function CompanionPortrait({id,stage=1}:{id:number,stage?:number}){
 const colors=[['#163b3a','#4b9e80','#89e0ae','#d0ffca'],['#512a22','#c55732','#ff9540','#ffe09a'],['#47351c','#ad7b28','#efc454','#fff1ac']][id-1]||['#333','#555','#777','#999'];
 const [dark,mid,light,shine]=colors;
 return <svg className="companion-portrait" viewBox="0 0 40 40" role="img" aria-label={['','Retrato do Guardião','Retrato da Fagulha','Retrato do Batedor'][id]} shapeRendering="crispEdges">
  <path fill="#241a12" d="M0 0h40v40H0z"/>
  <path fill={dark} d="M3 3h34v34H3z"/>
  <path fill={mid} opacity=".35" d="M5 8h2v2H5z M31 6h2v2h-2z M7 28h2v2H7z M30 24h3v2h-3z M10 5h2v1h-2z"/>
  <path fill="#211a16" d="M10 32h22v3H10z"/>
  {id===1&&<>
   <path fill={dark} d="M10 15h3V9h3v4h9V9h3v6h3v4h2v9h-3v4H12v-3H9v-9h1z"/>
   <path fill={mid} d="M12 16h3v-4h1v4h10v-4h1v5h3v4h2v6h-3v3H13v-3h-3v-6h2z"/>
   <path fill={light} d="M15 17h11v3h3v6h-3v3H15v-3h-3v-5h3z"/>
   <path fill={shine} d="M16 18h7v2h-7z M13 23h3v2h-3z"/>
   <path fill="#e8e8a3" d="M18 26h5v2h-5z"/>
  </>}
  {id===2&&<>
   <path fill={mid} d="M12 19H8v-6h3v3h3v-5h3v5h10v-4h3v6h3v-3h2v7h-4v8h-4v3H14v-3h-3z"/>
   <path fill={light} d="M15 15h3v-5h3v4h4v3h4v4h2v5h-3v4H15v-3h-3v-7h3z"/>
   <path fill={shine} d="M18 17h6v2h3v3H15v-3h3z M19 27h4v2h-4z"/>
   <path fill={mid} d="M10 24h3v3h-3z M29 24h3v3h-3z"/>
  </>}
  {id===3&&<>
   <path fill={mid} d="M12 17H8v-7h3v3h4v4h11v-4h4v-3h3v7h-4v4h3v7h-4v3H14v-3h-4v-7h2z"/>
   <path fill={light} d="M14 17h12v3h3v7h-4v3H15v-3h-3v-6h2z"/>
   <path fill={shine} d="M15 18h9v2h-9z M13 23h3v2h-3z M25 23h3v2h-3z"/>
   <path fill={mid} d="M18 27h5v2h-5z"/>
  </>}
  <path fill="#30221a" d="M16 21h3v4h-3z M23 21h3v4h-3z"/>
  <path fill="#fff5cb" d="M16 21h1v2h-1z M23 21h1v2h-1z"/>
  {stage>=2&&<path fill={shine} d="M12 10h3v3h-3z M25 10h3v3h-3z M16 8h8v2h-8z"/>}
  {stage>=3&&<path fill="#ffe07c" d="M17 5h2v3h-2z M22 5h2v3h-2z M19 3h3v5h-3z"/>}
  <path fill={shine} d="M5 12h1v3H5z M4 13h3v1H4z M33 10h1v3h-1z M32 11h3v1h-3z"/>
 </svg>;
}
