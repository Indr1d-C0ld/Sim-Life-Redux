const {radiationWorld,radStep,advance,intervene}=require('../src/modello')
const assert=require('node:assert/strict')
function check(m){
 const w=40*m.scale,h=25*m.scale
 const r=m.rad
 assert(r.patches.every(p=>p.sites.length&&p.adults.length<=p.sites.length&&p.adults.every(id=>r.nodes[id])))
 if(r.kind==='isles')return
 for(let i=0;i<w*h;i++){
  const c=m.cells[i]
  if(!i||i%w===0||i%w===w-1||i<w||i>=w*(h-1)){
   assert(c.rim)
   assert(r.kind==='ridge'?c.z>=2600:c.sea)
  }
  if(c.rim)assert(!m.voles[i]&&!m.flora.plants[i]&&!m.forest.wood[i])
 }
 for(const a of [...m.animals,...m.forest.birds,...m.flight.bees])assert(!m.cells[a.i].rim)
}
console.log('seme,ambiente,scala,celle,protocollo,generazioni,occupate,arrivi,estinzioniLocali,mutazioni,lineeVive,adulti')
function summary(m,protocol){
 const r=m.rad,h=r.history.at(-1),p=h.patches
 const alive=new Set(r.patches.flatMap(p=>p.adults))
 assert(r.nodes.every((a,j)=>alive.has(j)?a.end==null:a.end>a.gen&&a.end<=r.g))
 assert(r.nodes.every((a,j)=>!j||a.parent<j&&r.nodes[a.parent].gen<a.gen))
 assert.equal(p.filter(x=>x.n).length,1+r.events.reduce((s,e)=>s+(e.type==='arrivo'?1:-1),0))
 console.log([m.seed,r.kind,m.scale,m.cells.length,protocol,r.g,p.filter(x=>x.n).length,r.events.filter(x=>x.type==='arrivo').length,r.events.filter(x=>x.type==='estinzione').length,h.mutations,h.types,p.reduce((s,x)=>s+x.n,0)].join(','))
}
for(const kind of ['ridge','coast','isles']){
 for(let seed=1;seed<=20;seed++){
  const m=radiationWorld(seed,1,4,kind)
  check(m)
  const base=structuredClone(m.rad)
  for(const protocol of ['base','senzaDispersione','senzaMutazioni']){
   m.rad=structuredClone(base)
   if(protocol==='senzaDispersione')m.rad.dispersal=0
   if(protocol==='senzaMutazioni')m.rad.mutation=0
   for(let g=1;g<=60;g++){m.t=5*g;radStep(m)}
   if(!m.rad.dispersal)assert(!m.rad.events.some(e=>e.type==='arrivo'))
   if(!m.rad.mutation)assert.equal(m.rad.nodes.length,1)
   summary(m,protocol)
  }
 }
 for(const scale of [10,12]){
  const m=radiationWorld(6,1,scale,kind)
  check(m)
  if(kind!=='isles'){
   assert.equal(intervene(m,'lepre',0),false)
   assert.equal(intervene(m,'oro',0),false)
  }
  for(let i=0;i<(scale===10?60:5);i++){
   const h=advance(m)
   assert(Math.abs(h.waterError)<1e-6)
   if(i%5===4)check(m)
  }
  summary(m,'completo')
  const clone=JSON.parse(JSON.stringify(m))
  assert.deepEqual(advance(clone),advance(m))
  assert.deepEqual(clone.rad,m.rad)
 }
}
