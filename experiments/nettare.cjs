const assert=require('node:assert/strict')
const {nectarWorld,advance,intervene}=require('../src/modello.js')
console.log('mappa,seme,produzione,trasporto,vuoti,anno,piante,bombi,germinati,semiBombi,prodotto,raccolto,perso,scorta,morti,nati,visiteVuote,offertaMedia')
for(let seed=1;seed<=6;seed++)for(let map=0;map<3;map++){
 const base=nectarWorld(seed,map)
 for(const [supply,empty] of [[100,false],[25,false],[25,true]])for(const carry of [1,0]){
  const m=structuredClone(base)
  for(const [k,v] of Object.entries({supply,empty,carry}))intervene(m,k,null,v)
  for(let t=1;t<=360;t++){
   const r=advance(m)
   assert.equal(r.production,r.harvest+r.spoiled+r.nectar)
   assert(m.flight.bees.every(b=>b.energy>0&&b.energy<=168)&&r.bees<=24)
   if(!carry)assert.equal(r.beeSeeds+r.deliveries,0)
   if(!empty)assert.equal(r.emptyVisits,0)
   if(t%120===119){
    assert(m.flora.plants.every(a=>!a||a.reward>=1&&a.reward<=4&&a.stock===0))
    console.log([map,seed,supply,carry,+empty,(t+1)/120,r.plants,r.bees,r.germinated,r.beeSeeds,r.production,r.harvest,r.spoiled,r.nectar,r.beeDeaths,r.beeBirths,r.emptyVisits,r.meanReward].join(','))
   }
  }
 }
}
