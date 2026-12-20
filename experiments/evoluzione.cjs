const {evolvingWorld,openValleys,advance,intervene}=require('../src/modello.js')
const assert=require('node:assert/strict')
console.log('mappa,seme,contrasto,inizioOvest,inizioEst,durata,ramo,anno,semiDiretti,germinatiDiretti,misteVive,coppieGiorno,bias,totaleVive,divario')
for(let seed=1;seed<=6;seed++)for(let map=0;map<3;map++)for(const contrast of [true,false]){
 const m=evolvingWorld(seed,map,contrast)
 while(m.t<359)advance(m)
 const r=m.history.at(-1)
 assert.equal(m.split.crossed+m.split.moved+m.split.hybridSeeds,0)
 const c=openValleys(m),neutral=structuredClone(m)
 intervene(neutral,'preference',null,false)
 for(const [name,w] of [['ereditato',m],['sincrono',c],['neutro',neutral]]){
  for(let year=1;year<=3;year++){
   let local=0
   const before=w.split.hybridSeeds,born=w.split.hybridBorn
   for(let i=0;i<120;i++)local+=advance(w).localPairs
   const h=w.history.at(-1)
   assert(w.flight.bees.every(b=>Number.isInteger(b.bias)&&Math.abs(b.bias)<=2))
   assert(h.westPlants&&h.eastPlants)
   console.log([map,seed,+contrast,r.startW,r.startE,r.meanDuration,name,year,h.hybridSeeds-before,h.hybridBorn-born,h.mixed,local,h.beeBias,h.plants,Math.abs(h.startE-h.startW)].join(','))
  }
  for(const a of w.split.tree){
   assert(a.onset>=0&&a.onset<=36&&a.duration>=14&&a.duration<=28)
   if(a.mother!==null)for(const k of ['onset','duration'])assert([a.mother,a.father].some(i=>Math.abs(a[k]-w.split.tree[i][k])<=4))
  }
 }
}
