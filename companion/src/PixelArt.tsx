import React from 'react';
import {ItemSprite} from './ItemSprite';
type Pattern=readonly string[];
const patterns:Record<string,Pattern>={
 staff:[
 '......gggg......','....ggwwwwgg....','...ghhwwwwhhg...','...ghwwggwwhg...',
 '....ggwwwwgg....','......gggg......','......shhs......','......shhs......',
 '......shhs......','......sggs......','......shhs......','......shhs......',
 '......shhs......','......shhs......','......gggg......','................'],
 daggers:[
 '...hh......hh...','...hsh....hsh...','...hssh..hssh...','....hsshhssh....',
 '....hssssssh....','.....hssssh.....','.....gssgsg.....','....gggggggg....',
 '.....gssgsg.....','.....gssgsg.....','......gg.gg.....','................',
 '................','................','................','................'],
 weapon:[
 '............hh..','...........hsh..','..........hssh..','.........hsssh..',
 '........hsssh...','.......hsssh....','......hsssh.....','.....hsssh......',
 '....gggsh.......','...gwwgg........','..gwwgg.........','.gwwg...........',
 '.ggg............','..g.............','................','................'],
 helmet:[
 '................','.....ssssss.....','....shhhhsss....','...shhhhhsssss..',
 '..shhhsssssssss.','..shhssssssssss.','..ssssggggsssss.','..sssggggggssss.',
 '..sssgwwggggsss.','..sssgwgggggsss.','..sss..gg..ssss.','..sss..gg..sss..',
 '...ss..gg..ss...','....s..gg.......','................','................'],
 armor:[
 '................','.....ss..ss.....','....shs..shs....','..ssshssssshss..',
 '.shhhssssssshhs.','shhhssggggssshhs','shhsssggggssshhs','sssss sggggsssss.'.replace(' ','s'),
 '..ssshggggssss..','..ssshhsssss s..'.replace(' ',''),'...sshhhhssss...','...ssshhhsss....',
 '...ssssggsss....','...ssggggsss....','....sssssss.....','................'],
 boots:[
 '................','...ssss.........','..shhhhs........','..ssssss........',
 '..shhsss..ssss..','..shhss..shhhs..','..shhss..sssss..','..shhss..shhss..',
 '..shhss..shhss..','..shsss..shhss..','..ssss...shhss..','..sssss..sssss..',
 '..shhhss..ssss..','..sssssss.sss...','...gggggg..gggg.','................'],
 accessory:[
 '................','...gg......gg...','..gwwg....gwwg..','..gwwg....gwwg..',
 '...ggg....ggg...','...g........g...','....g......g....','.....g....g.....',
 '......gggg......','.....gghhgg.....','....gghrrhgg....','....ggrrrrgg....',
 '.....ggrrgg.....','......gggg......','................','................'],
 skull:[
 '.....ssssss.....','...sshhhhhhss...','..shhhhhhhhhhs..','..shhhhhhhsshs..',
 '.shhsssssssshhs.','.shss..ss..sshs.','.shss..ss..sshs.','.shsss.ssss.shs.',
 '..shss.sss.sss..','..sss..ss..sss..','...ssssssssss...','....shshshss....',
 '....ssssssss....','.....s.s.s.s....','................','................'],
 bat:[
 '................','..h..........h..','.shs........shs.','shhss..ss..ss hss'.replace(' ',''),
 'shhhssshhssshhhs','shhhhssrrsshhhhs','.shhhsggggshhhs.','..shhsgwwgshhs..',
 '...shsggggshs...','....ssgssgss....','.....sggggs.....','......ssss......','................','................','................','................'],
 slime:[
 '................','................','................','......ssss......','....sshhhsss....',
 '...shhhhhhhss...','..shhhgggghhss..','.shhhgggggghhss.','.shhgggggggggss.',
 '.shggwwggwwggss.','.sgggssggssggss.','.sgggggggggggss.','..ssgggggggsss..',
 '...sssssssss....','................','................']
};
const colors:Record<string,string>={s:'#242737',h:'#a9c3d4',g:'#d19b49',w:'#f4e2ac',r:'#bc485e'};
const rarityColors:Record<string,string>={Common:'#78a4bb',Uncommon:'#65b990',Rare:'#8e8cf0',Epic:'#c96edc',Legendary:'#f2b74e',Mythic:'#f06c69',Secret:'#69dfc4',Cosmic:'#b7a5ff'};
export const rarityColor=(rarity:string)=>rarityColors[rarity]||colors.h;
export function PixelArt({kind,rarity='Common',size=64}:{kind:string,rarity?:string,size?:number}){
 if(['weapon','staff','daggers','helmet','armor','boots','accessory'].includes(kind))
  return <ItemSprite kind={kind} rarity={rarity} size={size}/>;
 const rows=patterns[kind]||patterns.accessory;
 return <svg role="img" aria-label={kind} width={size} height={size} viewBox="0 0 16 16" shapeRendering="crispEdges">
 {rows.flatMap((row,y)=>Array.from(row).map((c,x)=>c!=='.'&&colors[c]?<rect key={y+','+x} x={x} y={y} width="1" height="1" fill={c==='h'&&rarity!=='Common'?rarityColor(rarity):colors[c]}/>:null))}
 </svg>;
}
const hero:Pattern=[
 '......ssss......','.....shhhhs.....','....shhhhhhs....','....shhwwhhs....',
 '....shhssshs....','....sggggggs....','....swwwwsss....','.....swwss......',
 '...sssggsss.....','..srrshhhhs.....','.srrrshhhhhs....','.srrrshhghhs....',
 '.srrrshhhhs.....','..srrsshhss.....','..srrsshss......','...sss.hhss.....',
 '....ss.ssss.....','....shhs.shs....','....shhs.shs....','....shhs.shs....',
 '....sggs.sggs...','....ssss.ssss...'];
export function HeroArt({equippedKinds=[],appearance=0,classId=1}:{equippedKinds?:number[],appearance?:number,classId?:number}){
 const tint:Record<string,string>={...colors,r:['#873a59','#b88639','#4299bd','#935ac3'][appearance]||'#873a59'};
 return <svg className="hero-art" role="img" aria-label="Herói equipado" viewBox="0 0 24 24" shapeRendering="crispEdges">
 {hero.flatMap((row,y)=>Array.from(row).map((c,x)=>c!=='.'&&tint[c]?<rect key={y+','+x} x={x+2} y={y} width="1" height="1" fill={tint[c]}/>:null))}
 {classId===3?<g><path fill="#473164" d="M5 5h3V3h3V1h4v2h-2v2h4v2H5z"/><path fill="#b28bea" d="M7 5h8v1H7z M11 3h2v2h-2z"/>
 <path fill="#98652d" d="M19 7h2v14h-2z"/><path fill="#67d9ff" d="M18 4h4v4h-4z"/><path fill="#e6faff" d="M19 4h2v2h-2z"/></g>:
 classId===2?<g><path fill="#34314d" d="M6 4h2V2h6v2h2v5h-2V5H8v4H6z"/><path fill="#8c78b5" d="M8 3h5v1H8z M6 6h2v3H6z"/>
 <path fill="#bfd9ed" d="M3 10h2v6H3z M18 9h2v7h-2z"/><path fill="#d19b49" d="M2 16h4v2H2z M17 16h4v2h-4z"/></g>:<>
 {equippedKinds.includes(0)&&<g fill="#c3deef"><rect x="18" y="4" width="2" height="10"/><rect x="19" y="3" width="1" height="2"/><rect x="16" y="13" width="5" height="1" fill="#d19b49"/><rect x="18" y="14" width="2" height="3" fill="#866039"/></g>}
 <g fill="#889ecb"><rect x="7" y="2" width="8" height="3"/><rect x="6" y="4" width="10" height="2"/><rect x="8" y="2" width="3" height="1" fill="#d4e2ff"/></g></>}
 {equippedKinds.includes(2)&&<g fill="#607eb2"><rect x="7" y="10" width="8" height="5"/><rect x="9" y="11" width="4" height="2" fill="#d19b49"/></g>}
 {equippedKinds.includes(3)&&<g fill="#b98b4b"><rect x="6" y="19" width="4" height="3"/><rect x="12" y="19" width="4" height="3"/></g>}
 {equippedKinds.includes(4)&&<rect x="10" y="14" width="2" height="2" fill="#ae72eb"/>}
 </svg>;
}
