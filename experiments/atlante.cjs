const assert=require('node:assert/strict')
const {forestWorld,advance,intervene}=require('../src/modello.js')
console.log('mappa,scala,celle,lepriIniziali,volpiIniziali,alberiIniziali,lepri120,volpi120,alberi120,uccelli')
for(const map of [1,0,2])for(const scale of [4,2,1]){
 const m=forestWorld(3,map,scale)
 for(const a of ['colonie','fioritura','bombi'])intervene(m,a,null,24)
 const n=1000*scale*scale
 assert.equal(m.cells.length,n)
 const r=m.history.at(-1)
 const clone=structuredClone(m)
 for(let t=0;t<120;t++){
  const h=advance(m)
  assert.deepEqual(h,advance(clone))
  assert(m.animals.every(a=>a.i>=0&&a.i<n&&!m.cells[a.i].water))
  assert(m.forest.birds.every(a=>a.i>=0&&a.i<n))
 }
 const last=m.history.at(-1)
 console.log([map,scale,n,r.hares,r.foxes,r.canopy,last.hares,last.foxes,last.canopy,m.forest.birds.length].join(','))
}
