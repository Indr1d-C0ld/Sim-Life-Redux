const {prepare,csvText}=require('../src/batch.js')
const {advance,intervene}=require('../src/modello.js')
const fs=require('node:fs'),assert=require('node:assert/strict')
const rows=[]
for(let map=0;map<3;map++)for(let seed=1;seed<=30;seed++){
 const base=prepare(seed,map)
 for(const berries of [0,50,100]){
  const m=structuredClone(base)
  intervene(m,'berries',null,berries)
  for(let i=31;i<=630;i++){
   advance(m)
   assert(m.cells.every(c=>c.food>=0&&c.food<=1))
  }
  const r=m.history.at(-1)
  rows.push({map,seed,berries,hares:r.hares,foxes:r.foxes,families:r.families,firstZero:m.history.find(r=>!r.foxes)?.day??''})
 }
}
fs.writeFileSync('frutti.csv',csvText(rows))
for(const b of [0,50,100]){
 const a=rows.filter(r=>r.berries===b)
 console.log(b,a.filter(r=>r.foxes).length,a.filter(r=>r.hares).length,a.filter(r=>r.hares&&r.foxes).length)
}
