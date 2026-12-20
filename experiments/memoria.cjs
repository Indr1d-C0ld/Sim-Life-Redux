const {archiveWorld,advance,shock35,tune22}=require('../src/modello')
const assert=require('node:assert/strict')
console.log('seme,scenario,giorno,vivi,sitiPerduti,rovine,recuperiCum,opereCum,colonie,melariLiberi,natiLiberiCum,docilitaOrigine,docilitaAttuale,chiazze,risemineCum')
for(let seed=1;seed<=6;seed++){
 const base=archiveWorld(seed,1,4,'ridge')
 for(let i=0;i<20;i++)advance(base)
 for(const mode of ['completo','no_crisi','reuse','feral','volunteer']){
  const m=structuredClone(base),g=m.morph,a=m.archive
  if(mode!=='completo'&&mode!=='no_crisi')tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[mode]:false})
  if(mode!=='no_crisi')shock35(m,3,12)
  for(let t=21;t<=90;t++){
   const start=a.events.length
   advance(m)
   const d=a.history.at(-1),herd=m.herd
   for(const e of a.events.slice(start)){
    assert(e.from!==e.to&&e.gain>0&&a.ruins[e.ruin-1].day<=t-3)
    assert.equal(m.collective.dens[e.to].restored,e.ruin)
   }
   assert.equal(new Set(a.events.map(e=>e.ruin)).size,a.events.length)
   assert.equal(d.wild+herd.history.at(-1).animals,herd.stock.filter(z=>z&&z.end==null).length)
   for(const p of a.wild)for(const id of p.ids){
    const z=herd.stock[id]
    assert(!z.end&&z.home===p.home)
    if(z.wild)assert(z.parents.every(i=>i<id&&herd.stock[i].home===z.home))
   }
   for(const p of a.seeds)if(p.to)assert(p.to!==p.home&&p.end>p.start)
   if(mode==='reuse')assert.equal(a.events.length,0)
   if(mode==='feral')assert.equal(a.wild.length,0)
   if(mode==='volunteer')assert.equal(a.seeds.length,0)
   if(t%30)continue
   console.log([seed,mode,t,m.animals.length,a.ruins.length,d.ruins,a.events.length,a.events.filter(e=>e.saved).length,d.colonies,d.wild,a.history.reduce((x,r)=>x+r.births,0),d.initial,d.calm,d.patches,a.seeds.filter(p=>p.to).length].join(','))
  }
 }
}
