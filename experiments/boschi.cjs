const assert=require('node:assert/strict')
const {forestWorld,advance,intervene}=require('../src/modello.js')
console.log('mappa,seme,trasporto,ritardo,anno,adulti,nuoviAdulti,lontani,nuoviBoschi,giovani,fruttiMangiati,semi')
for(let seed=1;seed<=6;seed++)for(let map=0;map<3;map++)for(const [carry,delay] of [[false,7],[true,7],[true,3],[true,12]]){
 const m=forestWorld(seed,map),f=m.forest
 intervene(m,'disperse',null,carry);intervene(m,'delay',null,delay)
 for(let t=1;t<=600;t++){
  const r=advance(m)
  assert.equal(f.produced,f.log.length+f.removed+f.birds.filter(b=>b.load).length+f.wood.reduce((n,a)=>n+(a?.fruit??0),0))
  if(t%120===0){
   assert(f.wood.every((a,i)=>(a?.age>=90)===m.cells[i].tree&&(!a||f.bank[i]==null)))
   assert.equal(f.eaten,f.log.filter(e=>e.bird!=null).length+f.birds.filter(b=>b.load).length)
   for(const e of f.log){
    assert(e.parent==null||e.parent<e.node)
    if(!e.carried)assert.equal(e.distance,1)
    else assert(e.distance<=delay&&e.day-e.picked===delay)
    if(e.mature)assert(e.mature>=e.sprout+90)
   }
   console.log([map,seed,+carry,delay,t/120,r.canopy,r.colonists,r.remoteTrees,r.groves,r.youngTrees,r.fruitEaten,r.treeSeeds].join(','))
  }
 }
}
