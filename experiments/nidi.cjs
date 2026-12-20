const assert=require('node:assert/strict')
const {nestWorld,advance,intervene}=require('../src/modello.js')
console.log('mappa,seme,raggio,esclusivo,inverno,anno,nidi,bombi,piante,distanzaVisite,consegnato,riserva,semiBombi,nidoA,nidoB,nidoC')
for(let seed=1;seed<=6;seed++)for(let map=0;map<3;map++)for(const [radius,exclusive,winter] of [[4,false,1],[9,false,1],[9,true,1],[9,false,4]]){
 const m=nestWorld(seed,map,radius)
 intervene(m,'exclusive',null,exclusive);intervene(m,'winter',null,winter)
 for(let t=1;t<=359;t++){
  const r=advance(m),sites=m.hives.sites
  assert.equal(r.production,r.harvest+r.spoiled+r.nectar)
  assert.equal(r.nestReserve,sites.reduce((v,s)=>v+180+s.income-s.spent,0))
  assert(m.flight.bees.every(b=>b.cargo>=0&&b.cargo<=18))
  if(t%120>=65)assert(m.flight.bees.every(b=>b.cargo===0&&b.i===sites[b.home].i))
  if(t%120===119)console.log([map,seed,radius,+exclusive,winter,(t+1)/120,r.activeNests,r.bees,r.plants,r.meanTrip,sites.reduce((v,s)=>v+s.income,0),r.nestReserve,r.beeSeeds,r.workers0,r.workers1,r.workers2].join(','))
 }
}
