const {guildWorld,advance,tune22}=require('../src/modello')
const assert=require('node:assert/strict')
console.log('seme,scenario,giorno,vivi,siti,semi,fibre,specialisti,dispense,scoperteCum,lezioniCum,barattiCum,lezioniEsterneCum,lezioniIntergenerazionaliCum')
for(let seed=1;seed<=6;seed++){
 const base=guildWorld(seed,1,4,'ridge')
 for(const mode of ['completo','invent','teach','skill','trade']){
  const m=structuredClone(base),g=m.morph,c=m.guild
  if(mode!=='completo')tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[mode]:false})
  for(let t=1;t<=60;t++){
   const n=c.events.length,prev=c.history.at(-1)
   advance(m)
   const d=c.history.at(-1)
   assert.equal((prev?.food||0)+d.harvest-d.eaten-d.rot,d.food)
   assert.equal((prev?.fiber||0)+d.weave-d.used-d.lost,d.fiber)
   assert(Object.values(c.stores).every(s=>s.food>=0&&s.fiber>=0))
   const used=new Set()
   for(let j=n;j<c.events.length;j++){
    const e=c.events[j]
    assert(e.parents.every(i=>i>0&&i<=j))
    if(e.type==='invent')assert.deepEqual(e.parents.map(i=>c.events[i-1].tech),[[],[],[0],[1],[2,3]][e.tech])
    if(e.type==='teach')assert.equal(c.events[e.parents[0]-1].tech,e.tech)
    if(e.type==='trade')for(const id of [e.home,e.target]){
     assert(!used.has(id));used.add(id)
    }
   }
   if(mode!=='completo'&&mode!=='skill')assert.equal(d[mode],0)
   if(t%30)continue
   const sum=k=>c.history.reduce((n,r)=>n+r[k],0)
   const lessons=c.events.filter(e=>e.type==='teach')
   console.log([seed,mode,t,m.animals.length,d.sites,d.food,d.fiber,d.specialists,d.advanced,...['invent','teach','trade'].map(sum),lessons.filter(e=>e.home!==e.target).length,lessons.filter(e=>m.book[e.a].gen<m.book[e.b].gen).length].join(','))
  }
 }
}
