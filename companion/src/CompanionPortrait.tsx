import React from 'react';

const portraits=[
 '',
 '/companions/guardian.png',
 '/companions/spark.png',
 '/companions/scout.png'
];
const names=['','Guardião','Fagulha','Batedor'];
export function CompanionPortrait({id,stage=1}:{id:number,stage?:number}){
 const safeId=Math.min(3,Math.max(1,id));
 return <img
  className={'companion-portrait companion-stage-'+Math.min(3,Math.max(1,stage))}
  src={portraits[safeId]}
  alt={'Retrato do companheiro '+names[safeId]}
 />;
}
