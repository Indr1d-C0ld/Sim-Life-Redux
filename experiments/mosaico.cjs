const {mosaicWorld,advance,tune22}=require('../src/modello')
const assert=require('node:assert/strict')
console.log('seme,scenario,giorno,vivi,campi,arnie,bombi,dorselli,resa,siccita,nettare,visiteCum,incrociCum,partenzeCum,rientriCum,semiConsegnatiCum,fibreConsegnateCum,crescitaCum')
for(let seed=1;seed<=6;seed++){
 const base=mosaicWorld(seed,1,4,'ridge')
 for(const mode of ['completo','apiary','pack34','seed34','resa','siccita','nettare']){
  const m=structuredClone(base),g=m.morph,q=m.mosaic
  const goal34=['resa','siccita','nettare'].indexOf(mode)
  if(mode!=='completo')tune22(m,g.rate,g.neutral,g.cross,{...g.rules,...(goal34>=0?{goal34}:{[mode]:false})})
  for(let t=1;t<=60;t++){
   const prev=m.guild.history.at(-1),last=q.history.at(-1),start=q.crops.length
   advance(m)
   const d=q.history.at(-1),s=m.guild.history.at(-1)
   assert.equal((prev?.food||0)+(last?.transitFood||0)+s.harvest-s.eaten-s.rot-s.seeds-s.feed-d.feed-d.lossFood,s.food+d.transitFood)
   assert.equal((prev?.fiber||0)+(last?.transitFiber||0)+s.weave-s.used-s.lost-s.bundles-d.wood-d.lossFiber,s.fiber+d.transitFiber)
   assert(Object.values(m.guild.stores).every(s=>s.food>=0&&s.fiber>=0))
   for(const v of q.crops.slice(start)){
    assert(v.parents.every(i=>i>0&&i<v.id))
    assert(v.traits.every(x=>x>=0&&x<=1))
    if(goal34>=0&&v.goal>=0)assert.equal(v.goal,goal34)
   }
   for(const r of q.routes){
    if(r.delivered)assert.equal(r.delivered,r.start+r.leg)
    if(r.end&&!r.failed)assert.equal(r.end,r.start+2*r.leg)
   }
   if(mode==='apiary')assert.equal(d.visits+d.cross,0)
   if(mode==='pack34')assert.equal(q.routes.length,0)
   if(mode==='seed34')assert.equal(d.breeds,0)
   if(t%30)continue
   const sum=k=>q.history.reduce((x,r)=>x+r[k],0)
   console.log([seed,mode,t,m.animals.length,d.fields,d.hives,d.bees,d.carriers,d.yield,d.dry,d.nectar,...['visits','cross','depart','arrive','grain','fibers'].map(sum),m.niche.history.reduce((n,r)=>n+r.gain,0)].map(x=>typeof x==='number'?+x.toFixed(5):x).join(','))
  }
 }
}
