const {crisisWorld,advance,shock35,tune22}=require('../src/modello')
const assert=require('node:assert/strict')
console.log('seme,scenario,giorno,vivi,scarsita,carestia,collasso,importazioniCum,viaggiPersiCum,collassiNuoviCum,ripreseCum')
for(let seed=1;seed<=6;seed++){
 const base=crisisWorld(seed,1,4,'ridge')
 for(let t=0;t<20;t++)advance(base)
 for(const [kind,name] of ['controllo','raccolti','blocco','combinato','riserva'].entries()){
  const m=structuredClone(base),g=m.morph,c=m.crisis,q=m.mosaic
  if(kind===4)tune22(m,g.rate,g.neutral,g.cross,{...g.rules,buffer35:true})
  if(kind)shock35(m,Math.min(kind,3),20)
  for(let t=21;t<=60;t++){
   const prev=m.guild.history.at(-1),last=q.history.at(-1),start=c.events.length
   advance(m)
   const d=c.history.at(-1),e=q.history.at(-1),s=m.guild.history.at(-1)
   assert.equal(prev.food+last.transitFood+s.harvest-s.eaten-s.rot-s.seeds-s.feed-e.feed-e.lossFood,s.food+e.transitFood)
   assert.equal(prev.fiber+last.transitFiber+s.weave-s.used-s.lost-s.bundles-e.wood-e.lossFiber,s.fiber+e.transitFiber)
   assert.equal(d.shock,t<=40?Math.min(kind,3):0)
   if(d.shock&2)assert.equal(d.imports+e.depart+e.arrive,0)
   for(const v of c.events.slice(start)){
    if(v.stage===2)assert(v.streak>=3)
    if(v.stage===3)assert(v.idle>=3&&(v.streak>=6||(!v.people&&v.before===2)))
   }
   if(t%20)continue
   const sum=k=>c.history.slice(20).reduce((x,r)=>x+r[k],0)
   console.log([seed,name,t,m.animals.length,d.short,d.famine,d.collapsed,...['imports','failed','newCollapse','recovered'].map(sum)].join(','))
  }
 }
}
