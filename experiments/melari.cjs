const {herdWorld,advance,tune22}=require('../src/modello')
const assert=require('node:assert/strict')
console.log('seme,scenario,giorno,vivi,colonie,gestite,melari,generazioneMax,melata,docilita,curaVivi,curaCustodi,curaNatiCum,natiColtivatoriCum,selezioniCum,lezioniCum,razioniCum,energiaCum')
for(let seed=1;seed<=6;seed++){
 const base=herdWorld(seed,1,4,'ridge')
 for(const mode of ['completo','husbandry','breed','tutor','reward']){
  const m=structuredClone(base),g=m.morph,h=m.herd
  if(mode!=='completo')tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[mode]:false})
  for(let t=1;t<=60;t++){
   const prev=m.guild.history.at(-1),start=h.stock.length
   advance(m)
   const d=h.history.at(-1),s=m.guild.history.at(-1)
   assert.equal((prev?.food||0)+s.harvest-s.eaten-s.rot-s.seeds-d.feed,s.food)
   assert.equal(d.animals,h.stock.filter(z=>z&&z.end==null).length)
   for(const z of h.stock.slice(start)){
    assert(z.traits.every(x=>x>=0&&x<=1))
    if(z.gen){
     assert.notEqual(...z.parents)
     assert.equal(z.gen,1+Math.max(...z.parents.map(i=>h.stock[i].gen)))
     assert(z.parents.every(i=>i<z.id&&h.stock[i].home===z.home))
    }
   }
   if(mode!=='completo')assert.equal(d[{husbandry:'managed',breed:'selected',tutor:'lessons',reward:'energy'}[mode]],0)
   if(t%30)continue
   const sum=k=>h.history.reduce((x,r)=>x+r[k],0)
   const newborn=h.history.reduce((x,r)=>x+r.offspring*r.offspringCare,0)/sum('offspring')
   console.log([seed,mode,t,m.animals.length,d.pens,d.managed,d.animals,d.gen,d.yield,d.docile,d.care,d.keeperCare,newborn,...['offspring','selected','lessons','feed','energy'].map(sum)].map(x=>typeof x==='number'?+x.toFixed(5):x).join(','))
  }
 }
}
