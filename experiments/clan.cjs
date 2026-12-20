const {clanWorld,advance,tune22}=require('../src/modello')
const assert=require('node:assert/strict')
console.log('seme,scenario,giorno,vivi,clan,clanMassimo,insediamenti,inViaggio,scissioniCum,fondazioniCum,fallimentiCum,dinastieCum')
for(let seed=1;seed<=6;seed++){
 const base=clanWorld(seed,1,4,'ridge')
 for(const mode of ['completo','kin','dynasty','split','village']){
  const m=structuredClone(base),g=m.morph,c=m.clans
  if(mode!=='completo')tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[mode]:false})
  for(let t=1;t<=60;t++){
   const n=c.events.length
   advance(m)
   const d=c.history.at(-1)
   for(const e of c.events.slice(n)){
    if(e.type==='Dinastia'){
     const [a,b]=e.ids
     assert([m.book[b].parent,m.book[b].father].includes(a))
    }
    if(e.type==='Fondazione'){
     const v=c.trips[e.trip-1],h=m.collective.dens[e.target]
     assert.equal(h.source,e.home);assert.equal(v.goal,h.i)
     assert.equal(e.ids.length,2)
     for(const [id,i] of v.tracks.at(-1)){
      assert(e.ids.includes(id)&&h.builders[id])
      assert(Math.abs(i%160-h.i%160)<=1&&Math.abs(Math.floor(i/160)-Math.floor(h.i/160))<=1)
     }
    }
   }
   assert.equal(Object.keys(c.routes).length,2*c.trips.filter(v=>!v.end).length)
   if(mode==='split')assert.equal(c.trips.length,0)
   if(mode==='village')assert.equal(d.villages,0)
   if(t%30)continue
   const sum=k=>c.history.reduce((n,r)=>n+r[k],0)
   assert.equal(sum('departures'),sum('settled')+sum('lost')+d.travel/2)
   console.log([seed,mode,t,m.animals.length,d.families,d.largest,d.villages,d.travel,...['departures','settled','lost','heirs'].map(sum)].join(','))
  }
 }
}
