const {voicesWorld,advance,tune22,interpret27}=require('../src/modello')
const assert=require('node:assert/strict')
assert.equal(interpret27([1,1,0],0),-1)
assert.equal(interpret27([0,2,1],0),1)
console.log('seme,scenario,giorno,vivi,richiami,ascolti,interpretati,corretti,bugie,depistaggi,cambiDirezione,aiuti,energia,allarmi,cibo,soccorso')
for(let seed=1;seed<=6;seed++){
 const base=voicesWorld(seed,1,4,'isles')
 for(const mode of ['completo','deceit','aid','associate','sound']){
  const m=structuredClone(base),g=m.morph
  if(process.argv.includes('--base'))g.rules.conform=false
  if(mode!=='completo')tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[mode]:false})
  for(let t=1;t<=60;t++){
   advance(m)
   if(t%30)continue
   const {history,events}=m.radio,sum=k=>history.reduce((s,d)=>s+d[k],0)
   assert.equal(events.length,sum('calls'))
   assert.equal(sum('heard'),events.reduce((s,d)=>s+d.listeners.length,0))
   assert.equal(sum('correct'),events.reduce((s,e)=>s+e.listeners.filter(l=>l[1]===e.context).length,0))
   assert.equal(sum('turned'),events.reduce((s,e)=>s+e.listeners.filter(l=>l[3]===2).length,0))
   assert.equal(sum('fooled'),events.reduce((s,e)=>s+e.fooled,0))
   if(mode==='sound')assert.equal(events.length,0)
   if(mode==='deceit')assert.equal(sum('lies'),0)
   if(mode==='aid')assert.equal(sum('donations'),0)
   if(mode==='associate')assert.equal(sum('decoded'),0)
   for(const e of events)for(const [id] of e.listeners){
    assert.notEqual(id,e.id);assert.equal(m.book[id].sp,e.sp)
    assert.equal(m.culture.zone[m.book[id].mind.path.at(-1)],e.z)
   }
   for(const k of ['aid','received'])assert(Math.abs(Object.values(m.book).reduce((s,r)=>s+r.voice[k],0)-sum('energy'))<1e-6)
   console.log([seed,mode,t,m.animals.length,...['calls','heard','decoded','correct','lies','fooled','turned','donations'].map(sum),sum('energy').toFixed(4),...[0,1,2].map(n=>events.filter(e=>e.intent===n).length)].join(','))
  }
 }
}
