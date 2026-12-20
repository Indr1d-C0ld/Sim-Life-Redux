const {splitWorld,advance,intervene}=require('../src/modello.js')
const {csvText}=require('../src/batch.js'),assert=require('node:assert/strict')
const rows=[]
function sample(w,arm){
 const r=w.history.at(-1)
 rows.push({seed:w.seed,map:w.map,west:w.split.west,arm,day:w.t,westPlants:r.westPlants,eastPlants:r.eastPlants,westT:r.westT,eastT:r.eastT,gap:r.gap,incompatible:r.incompatible,attempts:r.attempts,blocked:r.blocked,seeds:r.hybridSeeds,born:r.hybridBorn,mixed:r.mixed,crossed:r.crossed,moved:r.moved})
}
for(let map=0;map<3;map++)for(let seed=1;seed<=10;seed++)for(const west of [55,100]){
 const base=splitWorld(seed,map,west)
 for(let t=0;t<240;t++){
  const r=advance(base)
  assert.equal(r.mixed+r.crossed+r.moved,0)
 }
 sample(base,'separati')
 for(const arm of ['chiusa','libera','filtro']){
  const w=structuredClone(base)
  intervene(w,'closed',null,arm==='chiusa')
  intervene(w,'filter',null,arm==='filtro')
  for(let t=0;t<120;t++){
   const r=advance(w)
   assert(r.hybridBorn<=r.hybridSeeds)
   if(arm==='chiusa')assert.equal(r.mixed+r.crossed+r.moved,0)
   if(arm!=='filtro')assert.equal(r.blocked,0)
   if(w.t%30===0)sample(w,arm)
   if(w.t===360)for(const a of w.split.tree){
    if(a.mother===null)continue
    assert(a.mother<a.id&&a.father<a.id)
    assert.equal(a.ancestry,(w.split.tree[a.mother].ancestry+w.split.tree[a.father].ancestry)/2)
   }
  }
 }
}
require('fs').writeFileSync('contatto.csv',csvText(rows))
for(const west of [55,100])for(const arm of ['separati','chiusa','libera','filtro']){
 const rs=rows.filter(r=>r.west===west&&r.arm===arm&&r.day===(arm==='separati'?240:360))
 const avg=k=>(rs.reduce((s,r)=>s+r[k],0)/rs.length).toFixed(4)
 assert(rs.every(r=>r.gap!==null))
 console.log(west,arm,...['westT','eastT','gap','incompatible','blocked','seeds','born','mixed','crossed','moved'].map(avg),rs.filter(r=>r.born>0).length)
}
