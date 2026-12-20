const assert=require('node:assert/strict')
const {continentWorld,advance,intervene}=require('../src/modello.js')
console.log('seme,mappa,vento,giorno,umiditaOvest,umiditaEst,neve,fusione,deflusso,aride,pascolo,erroreMassimo')
for(const seed of [3,11])for(const map of [1,0,2]){
 const base=continentWorld(seed,map)
 const seen=new Set()
 for(const i of base.geo.order){
  const c=base.cells[i]
  assert(!seen.has(i)&&!seen.has(c.down))
  assert(c.sea?c.down===-1:c.spill>base.cells[c.down].spill)
  seen.add(i)
 }
 assert.equal(seen.size,16000)
 assert.equal(base.cells.reduce((s,c)=>s+(c.sea?c.area:0),0),16000)
 for(const wind of [1,-1]){
  const m=structuredClone(base)
  intervene(m,'wind',null,wind)
  let err=0
  for(let t=1;t<=120;t++){
   const r=advance(m)
   err=Math.max(err,Math.abs(r.waterError))
   assert(err<1e-7&&m.cells.every(c=>c.moist>=0&&c.moist<=1&&c.snow>=0&&c.flow>=0))
   if(t%30===0)console.log([seed,map,wind,t,r.westMoist,r.eastMoist,r.snowPack,r.melt,r.seaOut,r.dryCells,r.food,err].join(','))
  }
 }
}
