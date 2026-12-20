const {newWorld,advance,intervene}=require('../src/modello.js')
const {csvText}=require('../src/batch.js'),assert=require('node:assert/strict')
const rows=[]
function check(m,r){
 assert(Math.abs(r.balance)<1e-7,r.balance)
 assert(m.cells.every(c=>c.litter>=0&&c.humus>=0&&c.mineral>=0&&c.food>=0&&c.food<=1))
}
for(let map=0;map<3;map++)for(let seed=1;seed<=30;seed++){
 const base=newWorld(seed,map)
 intervene(base,'suolo')
 for(const rain of [100,55])for(const decay of [0,50,100]){
  const m=structuredClone(base)
  intervene(m,'rain',null,rain);intervene(m,'decay',null,decay)
  let sum=0
  for(let day=1;day<=240;day++){
   const r=advance(m)
   check(m,r);sum+=r.hares
   if(day%60===0)rows.push({map,seed,rain,decay,day,meanHares:sum/day,hares:r.hares,foxes:r.foxes,food:r.food,mineral:r.mineral,litter:r.litter,humus:r.humus,reserve:r.reserve,carcasses:r.carcasses,recycled:r.recycled,balance:r.balance})
  }
 }
}
const m=newWorld()
for(const action of ['suolo','fioritura','colonie','compost','fuoco','acqua','prato','escludi','imbuto','lepre','rimuovi']){
 intervene(m,action,201)
 for(let j=0;j<20;j++)check(m,advance(m))
}
require('fs').writeFileSync('suolo.csv',csvText(rows))
for(const rain of [100,55])for(const decay of [0,50,100]){
 const a=rows.filter(r=>r.day===240&&r.decay===decay&&r.rain===rain)
 const avg=k=>(a.reduce((s,r)=>s+r[k],0)/a.length).toFixed(2)
 console.log(rain,decay,a.filter(r=>r.hares).length,avg('meanHares'),avg('hares'),avg('food'),avg('mineral'),avg('humus'),avg('recycled'))
}
