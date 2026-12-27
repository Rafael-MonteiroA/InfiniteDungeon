import assert from 'node:assert/strict';
import {createServer} from 'vite';
import React from 'react';
import {renderToStaticMarkup} from 'react-dom/server';
import {readFile} from 'node:fs/promises';

const catalog=JSON.parse(await readFile(new URL('../src/skillCatalog.json',import.meta.url),'utf8'));
assert.equal(catalog.length,32);
for(let branch=0;branch<4;branch++) assert.equal(catalog.filter(s=>s.branch===branch).length,8);
const vite=await createServer({server:{middlewareMode:true},appType:'custom'});
try {
 const {SkillTree}=await vite.ssrLoadModule('/src/SkillTree.tsx');
 for(const count of [8,24,32]){
  const skills=catalog.slice(0,count).map(s=>({...s,unlocked:false}));
  const html=renderToStaticMarkup(React.createElement(SkillTree,{data:{points:16,skills},level:20,onUnlock:()=>{}}));
  assert.equal((html.match(/class="skill-card /g)||[]).length,32);
  assert.equal((html.match(/class="skill-card unsupported"/g)||[]).length,32-count);
  assert.equal(html.includes('Firmware antigo detectado'),count<32);
 }
 console.log('32 talents visible with 8, 24 and 32 reported skills.');
} finally {await vite.close();}
