const {archipelagoWorld,islandGeneration,advance}=require('../src/modello')
const assert=require('node:assert/strict')
console.log('seme,selezione,incrociDopo20,generazione,Fst,H,Brina,Selce,Ambra,Mirto')
for(let seed=1;seed<=36;seed++){
 const m=archipelagoWorld(seed,1,4,true),init=m.arch
 assert.equal(init.log[0].fst,0)
 for(const [j,p] of init.pops.entries()){
  assert.deepEqual(p.genes,init.pops[0].genes)
  assert.equal(new Set(p.sites).size,64)
  for(const i of p.sites)assert.equal(+(i%160>=80)+2*(i>=8000),j)
 }
 if(seed===3){
  for(let i=0;i<30;i++)advance(m)
  const ref=archipelagoWorld(seed,1,4,true).arch
  islandGeneration(ref,seed,30,0)
  assert.deepEqual(init,ref)
  init.pops=archipelagoWorld(seed,1,4,true).arch.pops
  init.log.length=1
 }
 for(const selection of [0,65]){
  const a=structuredClone(init);a.selection=selection
  for(let t=1;t<=20;t++)islandGeneration(a,seed,t*30,0)
  for(const flow of [0,25]){
   const b=structuredClone(a);b.flow=flow
   for(let t=20;t<=40;t++){
    if(t>20)islandGeneration(b,seed,t*30,0)
    const r=b.log.at(-1)
    if(!flow)assert.equal(r.crosses,0)
    assert(r.fst>=0&&r.fst<=1)
    if(t%10===0)console.log([seed,selection,flow,t,r.fst,r.rows.reduce((s,v)=>s+v.het/4,0),...r.rows.map(v=>v.freq[0])].join(','))
   }
  }
 }
}
