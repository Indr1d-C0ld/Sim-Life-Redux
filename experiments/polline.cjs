const {newWorld,advance,intervene}=require('../src/modello.js')
const {csvText}=require('../src/batch.js'),assert=require('node:assert/strict')
const rows=[]
const groups=[[0,1,0],[24,0,0],[6,1,0],[24,1,0],[6,1,10],[6,1,30]]
for(let map=0;map<3;map++)for(let seed=1;seed<=30;seed++){
 const base=newWorld(seed,map)
 intervene(base,'isole')
 let baseline
 for(const [bees,carry,stop] of groups){
  const m=structuredClone(base)
  intervene(m,'bombi',null,bees);intervene(m,'carry',null,carry)
  for(let day=1;day<=240;day++){
   if(stop&&day===stop+1)intervene(m,'bombi',null,0)
   const r=advance(m),f=m.flora
   assert.equal(r.plants,f.planted+f.born-f.lost)
   assert.equal(r.seeds,f.deposited-f.born-f.failed)
   assert(r.farSeeds<=r.beeSeeds&&r.beeSeeds<=r.deliveries&&r.deliveries<=r.visits)
   if(!carry||!bees)assert(!r.germinated&&!r.seeds)
   if(!carry)assert.equal(r.hares,baseline[day].hares)
   if(day%60===0)rows.push({map,seed,bees,carry,stop,day,initial:f.planted,plants:r.plants,seeds:r.seeds,germinated:r.germinated,visits:r.visits,deliveries:r.deliveries,beeSeeds:r.beeSeeds,farSeeds:r.farSeeds,hares:r.hares})
  }
  if(!bees)baseline=m.history
 }
}
require('fs').writeFileSync('polline.csv',csvText(rows))
for(const day of [60,120,240])for(const [bees,carry,stop] of groups){
 const rs=rows.filter(r=>r.day===day&&r.bees===bees&&r.carry===carry&&r.stop===stop)
 const avg=k=>(rs.reduce((s,r)=>s+r[k],0)/rs.length).toFixed(2)
 console.log(day,bees,carry,stop,rs.filter(r=>r.plants).length,avg('plants'),avg('visits'),avg('farSeeds'),avg('hares'))
}
