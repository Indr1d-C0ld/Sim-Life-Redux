const {guideWorld,herbWorld,advance,changes44,network44}=require('../src/modello'),assert=require('node:assert/strict')
console.log('seme,ambiente,giorno,fotogrammi,ramo,iniziali,persistenti,guadagnate,perse,finali,catture_lepri,visite_bombi')
for(const [seed,kind,end] of [[6,'ridge',150],[3,'coast',60],[9,'isles',60]]){
 const w=guideWorld(seed,1,4,kind),base=herbWorld(seed,1,4,kind),g=w.guide
 while(w.t<end){
  advance(w);advance(base)
  assert.deepEqual(w.history.at(-1),base.history.at(-1))
  assert.deepEqual(w.herb.history.at(-1),base.herb.history.at(-1))
  assert.equal(g.frames.length,w.planet.frames.length)
  assert.equal(g.links.length,w.t+1)
  const f=g.frames.at(-1)
  if(f.day===w.t){
   for(const [key,h] of [['R',w.tree],['V',w.herb]])for(const n of h.nodes){
    const code=key+(n.id+1),cells=f.cells[code]||[]
    assert.equal(cells.length,n.n)
    if(n.n)assert(f.samples[code])
    assert(cells.every(i=>i>=0&&i<w.cells.length))
   }
  }
  for(const key in g.links[w.t])assert(!/NaN|undefined/.test(key))
  if([30,60,150].includes(w.t)){
   const edges=network44(g,0,w.t)
   const sum=type=>edges.filter(e=>e[2]===type).reduce((a,e)=>a+e[3],0)
   assert.equal(sum('visita'),w.herb.visits)
   assert.equal(sum('dispersione'),w.herb.records.filter(r=>r?.via==='uccello').length)
   assert.equal(sum('impollinazione'),w.herb.records.filter(r=>r?.via==='bombo').length)
   assert.equal(sum('polline'),w.herb.records.filter(r=>r?.dad).length)
   const kills=edges.find(e=>e[0]==='R2'&&e[1]==='R1')?.[3]||0
   for(const code of ['R1','R2','V1']){
    const {past,now,gain,loss,kept}=changes44(g.frames[0],f,code)
    assert.equal(past.size+gain-loss,now.size)
    console.log([seed,kind,w.t,g.frames.length,code,past.size,kept,gain,loss,now.size,kills,w.herb.visits].join(','))
   }
  }
 }
}
