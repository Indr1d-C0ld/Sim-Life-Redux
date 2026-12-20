const {divergenceWorld,advance,tune22,gap40}=require('../src/modello'),assert=require('node:assert/strict')
console.log('seme,generazioni,barriera,ipofertilita,distanza_iniziale,tentativi_misti,respinti,infecondi,nati_misti,candidati,scissioni,vivi')
for(const seed of [9,3,6,11,15,20])for(const [epochs,barrier40,sterility40] of [[24,75,75],[24,0,0],[0,75,75],[64,150,100]]){
 const m=divergenceWorld(seed,1,4,'isles',0,epochs),d=m.divergence,g=m.morph
 tune22(m,g.rate,g.neutral,g.cross,{...g.rules,barrier40,sterility40})
 while(m.t<60)advance(m)
 const mixed=d.trials.filter(e=>e.u!==e.v&&e.u>=0&&e.v>=0),mean=d.history[0].pairs.map(p=>p.gap)
 for(const e of d.trials){
  assert.equal(e.d,gap40(m.book[e.mother],m.book[e.father]))
  if(e.born||!barrier40&&!sterility40)assert.equal(e.result,'compatibili')
 }
 for(const r of Object.values(m.book))assert(r.mark40.every(s=>/^[01]{15}$/.test(s)))
 assert.equal(mixed.reduce((a,e)=>a+e.born,0),m.range.mix.length)
 console.log([seed,epochs,barrier40,sterility40,(mean.reduce((a,b)=>a+b,0)/mean.length).toFixed(4),mixed.length,mixed.filter(e=>e.result==='barriera').length,mixed.filter(e=>e.result==='ipofertilità').length,m.range.mix.length,d.candidates.length,d.splits.length,m.animals.length].join(','))
}
