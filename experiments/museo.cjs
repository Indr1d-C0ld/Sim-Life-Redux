const {museumWorld,divergenceWorld,advance,pulse37}=require('../src/modello'),assert=require('node:assert/strict')
console.log('seme,ambiente,evento,specie,nome,primo,ultimo,picco,giorno_picco,scomparsa,fossili')
for(const [seed,kind] of [[6,'ridge'],[3,'coast'],[9,'isles']])for(const pulse of [0,100]){
 const m=museumWorld(seed,1,4,kind),w=divergenceWorld(seed,1,4,kind),first=JSON.stringify(m.museum.records[0].series[0])
 while(m.t<48){
  if(m.t===24&&pulse){pulse37(m,pulse);pulse37(w,pulse)}
  advance(m);advance(w)
  assert.deepEqual(m.animals,w.animals)
  for(const t of Object.values(m.museum.records)){
   const current=m.animals.filter(a=>a.sp===t.sp)
   if(current.length)assert.deepEqual(current.map(a=>a.i),t.last.cells)
   assert.equal(!current.length,t.absent!==null)
  }
 }
 assert.equal(JSON.stringify(m.museum.records[0].series[0]),first)
 for(const t of Object.values(m.museum.records)){
  assert.equal(t.peak,Math.max(...m.eco.samples.map(s=>s.stats[t.sp].n)))
  if(pulse){assert.equal(t.absent,25);assert.equal(t.last.day,24)}
  for(const shot of t.series){
   assert.equal(m.book[shot.id].sp,t.sp)
   assert.equal(shot.cells.length,m.eco.samples[shot.day].stats[t.sp].n)
  }
  console.log([seed,kind,pulse,t.sp,t.name,t.first,t.last.day,t.peak,t.peakDay,t.absent??'',m.strata.bones.filter(f=>f.sp===t.sp&&f.mature&&!f.lost).length].join(','))
 }
}
const {queueEvent}=require('../src/modello')
const m=museumWorld(9,1,4,'isles')
const p={type:'release',day:1,target:-1,k:0,name:'Silvano',value:36,x:0,y:0,area:'all',rx:0,ry:0,habitat:'all',low:0,high:6000,minAge:0,maxAge:300,seed:73,coverage:100,duration:1,repeat:1,interval:1,shape:46,diet:55,gene:58}
queueEvent(m,p)
advance(m)
const saved=structuredClone(m.museum.records[2].last)
assert.equal(saved.day,1)
for(const a of m.animals.filter(a=>a.sp===2&&a.gen===0)){
 const r=m.book[a.id]
 assert(m.divergence.pools['2/'+r.origin39].some(pair=>pair.join()===r.mark40.join()))
}
m.bio.bodies[2].mass=138
queueEvent(m,{...p,type:'remove',day:2,target:2,value:100})
advance(m)
assert.equal(m.museum.records[2].absent,2)
queueEvent(m,{...p,target:2,day:3})
advance(m)
assert.equal(m.museum.records[2].absent,null)
assert.deepEqual(m.museum.records[2].series[0],saved)
assert.deepEqual(m.museum.events.filter(e=>e.sp===2).map(e=>e.type),['comparsa','scomparsa','ritorno'])
