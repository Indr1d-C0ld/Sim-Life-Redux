const {newWorld,advance,intervene}=require('../src/modello.js')
const {csvText}=require('../src/batch.js'),assert=require('node:assert/strict')
const rows=[]
for(let map=0;map<3;map++)for(let seed=1;seed<=30;seed++){
 const base=newWorld(seed,map)
 intervene(base,'fioritura')
 for(const rain of [100,55])for(const [pollen,mutation] of [[100,12],[0,12],[100,0]]){
  const m=structuredClone(base)
  intervene(m,'rain',null,rain);intervene(m,'pollen',null,pollen)
  intervene(m,'mutation',null,mutation)
  let sum=0
  for(let day=1;day<=240;day++){
   const r=advance(m),f=m.flora
   sum+=r.plants
   assert.equal(r.plants,f.planted+f.born-f.lost)
   assert.equal(r.seeds,f.deposited-f.born-f.failed)
   if(!pollen)assert(!r.seeds&&!r.germinated)
   if(day%30===0){
    assert(f.plants.every((a,i)=>!a||(!m.cells[i].water&&!m.cells[i].ash&&a.gene>=0&&a.gene<=1)))
    rows.push({map,seed,rain,pollen,mutation,day,meanPlants:sum/day,initial:f.planted,plants:r.plants,seeds:r.seeds,blooms:r.blooms,tolerance:r.tolerance,germinated:r.germinated,hares:r.hares})
   }
  }
 }
}
require('fs').writeFileSync('botanica.csv',csvText(rows))
for(const day of [60,120,240])for(const rain of [100,55])for(const [pollen,mutation] of [[100,12],[0,12],[100,0]]){
 const rs=rows.filter(r=>r.day===day&&r.rain===rain&&r.pollen===pollen&&r.mutation===mutation)
 const avg=k=>{const a=rs.filter(r=>r[k]!=null);return a.length?(a.reduce((s,r)=>s+r[k],0)/a.length).toFixed(3):null}
 console.log(day,rain,pollen,mutation,rs.filter(r=>r.plants).length,avg('plants'),avg('meanPlants'),avg('seeds'),avg('tolerance'),avg('hares'))
}
