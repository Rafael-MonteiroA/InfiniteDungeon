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
export function HeroArt({classId=1}:{equippedKinds?:number[],appearance?:number,classId?:number}){
 const portraits=[
  {src:'/characters/warrior.png',name:'Cavaleiro'},
  {src:'/characters/assassin.png',name:'Assassino'},
  {src:'/characters/mage.png',name:'Mago'}
 ];
 const portrait=portraits[Math.min(2,Math.max(0,classId-1))];
 return <img className="hero-art class-portrait" src={portrait.src} alt={'Retrato de '+portrait.name}/>;
}
