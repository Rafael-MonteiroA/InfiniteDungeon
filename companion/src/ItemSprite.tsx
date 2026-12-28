import React from 'react';
import sprites from './itemSprites.json';
import palettes from './itemPalettes.json';
import common from './itemMaterials.json';

// Material colors for the hand-drawn 32 × 32 sprites.
const materials:Record<string,string[]>=palettes;
const kinds=sprites as Record<string,string[]>;
export function ItemSprite({kind,rarity,size}:{kind:string,rarity:string,size:number}){
 const rows=kinds[kind]||kinds.accessory;
 const [dark,mid,light,gem,gemDark,gemLight]=materials[rarity]||materials.Common;
 const colors:Record<string,string>={...common,d:dark,m:mid,h:light,q:gem,r:gemDark,t:gemLight};
 // Combine adjacent pixels of the same color into horizontal runs.
 const paths:Record<string,string>={};
 rows.forEach((row,y)=>{
  for(let x=0;x<row.length;){
   const c=row[x];let end=x+1;
   while(end<row.length&&row[end]===c)end++;
   if(colors[c])paths[c]=(paths[c]||'')+`M${x} ${y}h${end-x}v1h-${end-x}z`;
   x=end;
  }
 });
 return <svg role="img" aria-label={kind+' · '+rarity} width={size} height={size}
  viewBox="0 0 32 32" shapeRendering="crispEdges">
  {Object.entries(paths).map(([c,d])=><path key={c} d={d} fill={colors[c]} opacity={c==='z' ? 0.55 : 1}/>)}
 </svg>;
}
