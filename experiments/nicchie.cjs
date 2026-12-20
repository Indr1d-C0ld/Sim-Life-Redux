const {nicheWorld,advance,tune22}=require('../src/modello')
const assert=require('node:assert/strict')
console.log('seme,scenario,giorno,vivi,campi,canali,depositi,palizzate,sentieri,acquaCum,crescitaExtraCum,attacchiDifesiCum,passaggiCum,semiSalvatiCum,semiSpesiCum,fibreSpeseCum')
for(let seed=1;seed<=6;seed++){
 const base=nicheWorld(seed,1,4,'ridge')
 for(const mode of ['completo','farm','ditch','depot','fence','trail']){
  const m=structuredClone(base),g=m.morph,n=m.niche
  if(mode!=='completo')tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[mode]:false})
  for(let t=1;t<=60;t++){
   const prev=m.guild.history.at(-1),start=n.events.length
   advance(m)
   const d=n.history.at(-1),s=m.guild.history.at(-1)
   assert.equal((prev?.food||0)+s.harvest-s.eaten-s.rot-d.seeds,s.food)
   assert.equal((prev?.fiber||0)+s.weave-s.used-s.lost-d.bundles,s.fiber)
   assert.equal(n.events.slice(start).reduce((a,e)=>a+e.fiber,0),d.bundles)
   assert.equal(d.farm,Object.keys(n.plots).length)
   for(const site of Object.values(n.sites))if(site.ditch){
    assert(site.farm)
    const v=m.cells[site.ditch.i],f=m.cells[site.farm.i]
    assert(v.z>=f.z&&v.moist>=0&&f.moist<=1&&site.ditch.total>=0)
   }
   if(mode!=='completo'){
    assert.equal(d[mode],0)
    assert.equal(d[{farm:'gain',ditch:'water',depot:'saved',fence:'guard',trail:'steps'}[mode]],0)
   }
   if(t%30)continue
   const sum=k=>+n.history.reduce((x,r)=>x+r[k],0).toFixed(4)
   console.log([seed,mode,t,m.animals.length,d.farm,d.ditch,d.depot,d.fence,d.trail,...['water','gain','guard','steps','saved','seeds','bundles'].map(sum)].join(','))
  }
 }
}
