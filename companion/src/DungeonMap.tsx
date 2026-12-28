import React,{useEffect,useState} from 'react';
export type DungeonSnapshot={tiles:string,width:number,height:number,x:number,y:number,type:string,doors:number,routes?:number,biome?:string,event?:boolean,heroX:number,heroY:number,chest:boolean,chestX:number,chestY:number,enemies:{x:number,y:number}[]};
const dirs=[{bit:1,dx:-1,dy:0,name:'Oeste'},{bit:2,dx:1,dy:0,name:'Leste'},{bit:4,dx:0,dy:-1,name:'Norte'},{bit:8,dx:0,dy:1,name:'Sul'}];
const roomNames:Record<string,string>={Normal:'Combate',Treasure:'Tesouro',Elite:'Elite',Trap:'Armadilhas',Rest:'Descanso',Boss:'Chefe',Secret:'Sala secreta',Portal:'Portal dimensional','Portal boss':'Guardião dimensional',Shrine:'Santuário',Merchant:'Mercador',Challenge:'Desafio'};
export function DungeonMap({snapshot,requested,onRoute}:{snapshot:DungeonSnapshot,requested:number,onRoute:(door:number)=>void}){
 const [known,setKnown]=useState<DungeonSnapshot[]>([]);
 useEffect(()=>{setKnown(prev=>{
  const next=prev.filter(n=>n.x!==snapshot.x||n.y!==snapshot.y);
  return [...next,snapshot].slice(-80);
 });},[snapshot]);
 const nodes=known.filter(n=>Math.abs(n.x-snapshot.x)<=3&&Math.abs(n.y-snapshot.y)<=4);
 const px=(x:number)=>120+(x-snapshot.x)*30,py=(y:number)=>75+(y-snapshot.y)*16;
 return <section className="dungeon-map"><div className="eyebrow">CARTOGRAFIA</div><h2>Mapa da dungeon</h2>
 <p>{roomNames[snapshot.type]||snapshot.type} {snapshot.biome&&' · '+snapshot.biome} · Coordenadas {snapshot.x}, {snapshot.y}</p>
 <svg className="room-map" role="img" aria-label="Planta da sala atual" viewBox={'0 0 '+snapshot.width*16+' '+snapshot.height*16} shapeRendering="crispEdges">
 {Array.from(snapshot.tiles).map((tile,i)=><rect key={i} x={i%snapshot.width*16} y={Math.floor(i/snapshot.width)*16} width="16" height="16"
  fill={tile==='#'?'#51495c':tile==='P'?'#756680':tile==='!'?'#8f443f':'#302e40'} stroke="#242332" strokeWidth="1"/>)}
 {dirs.filter(d=>snapshot.doors&d.bit).map(d=><rect key={d.bit} x={(d.bit===1?0:d.bit===2?snapshot.width-1:10)*16+3} y={(d.bit===4?0:d.bit===8?snapshot.height-1:4)*16+3} width="10" height="10" fill="#c6a062"/>)}
 {snapshot.event&&<path d={'M '+(snapshot.chestX*16+8)+' '+(snapshot.chestY*16+2)+' l 6 6 -6 6 -6 -6 Z'} fill="#82d6db"/>}
 {snapshot.chest&&<rect x={snapshot.chestX*16+3} y={snapshot.chestY*16+3} width="10" height="10" fill="#e5b565"/>}
 {snapshot.enemies.map((e,i)=><circle key={i} cx={e.x*16+8} cy={e.y*16+8} r="4" fill="#e96d72"/>)}
 <circle cx={snapshot.heroX*16+8} cy={snapshot.heroY*16+8} r="5" fill="#82d6db" stroke="#efffff" strokeWidth="1"/>
 </svg>
 <div className="map-legend"><span>● Herói</span><span>● Inimigo</span><span>■ Baú / porta</span><span>◆ Evento</span></div>
 <h3>Salas visitadas nesta sessão</h3>
 <svg className="graph-map" role="img" aria-label="Conexões das salas visitadas" viewBox="0 0 240 150">
 {nodes.flatMap(n=>dirs.filter(d=>(n.doors&d.bit)&&nodes.some(m=>m.x===n.x+d.dx&&m.y===n.y+d.dy)).map(d=><line key={n.x+','+n.y+','+d.bit}
 x1={px(n.x)} y1={py(n.y)} x2={px(n.x+d.dx)} y2={py(n.y+d.dy)} stroke="#a18861" strokeWidth="2"/>))}
 {nodes.map(n=><rect key={n.x+','+n.y} x={px(n.x)-8} y={py(n.y)-8} width="16" height="16" rx="2" fill={n.x===snapshot.x&&n.y===snapshot.y?'#82d6db':n.type==='Boss'?'#a65965':'#665773'}/>)}
 </svg>
 <h3>Escolher próxima porta</h3><p>A rota será seguida após o combate e a coleta disponível.</p>
 <div className="row">{dirs.filter(d=>d.bit!==1&&((snapshot.routes??snapshot.doors)&d.bit)).map(d=><button key={d.bit} disabled={requested===d.bit} onClick={()=>onRoute(d.bit)}>{requested===d.bit?'Selecionada · ':''}{d.name}</button>)}</div>
 </section>;
}