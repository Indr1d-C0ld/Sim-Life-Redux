const {sites47,scene47,guideWorld,advance}=require('../src/modello'),assert=require('node:assert/strict')
console.log('seme,ambiente,giorno,settori,perdite_locali,settori_mutati,fossili,rami_animali,rami_vegetali')
for(const [seed,kind] of [[6,'ridge'],[3,'coast'],[9,'isles']]){
 const w=guideWorld(seed,1,4,kind)
 for(let t=0;t<=60;t++){
  if(t)advance(w)
  if(t%6)continue
  const to=w.guide.frames.length-1,sites=sites47(w,0,to),counts={}
  assert.equal(sites.length,160)
  for(const a of sites){
   assert.equal(a.before.reduce((x,y)=>x+y),100)
   assert.equal(a.after.reduce((x,y)=>x+y),100)
   if(a.loss)assert(a.loss>=8&&!a.after[a.type]&&a.loss===a.before[a.type])
   const now=scene47(w,a,to)
   assert.deepEqual(now.counts,a.late)
   assert.deepEqual(scene47(w,a,0).counts,a.early)
   for(const [k,n] of Object.entries(now.counts))counts[k]=(counts[k]||0)+n
  }
  assert.deepEqual(counts,Object.fromEntries(Object.entries(w.guide.frames[to].cells).map(([k,c])=>[k,c.length])))
  const fossils=w.strata.bones.filter(f=>f.mature&&!f.lost)
  assert.equal(fossils.length,w.strata.history.at(-1)?.visible||0)
  console.log([seed,kind,t,sites.length,sites.filter(a=>a.loss).length,sites.filter(a=>a.changed).length,fossils.length,w.tree.nodes.length,w.herb.nodes.length].join(','))
 }
}
