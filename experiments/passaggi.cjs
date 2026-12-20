const {rangeWorld,advance,tune22}=require('../src/modello'),assert=require('node:assert/strict')
console.log('seme,scenario,placche,percorsi,chiusi,transiti,forzati,contatti,nati_misti,migranti,rifugi_max,presenze_max,vivi')
for(const seed of [6,9,3,11,15,20]){
 for(const mode of ['ciclo','senza_guida','temperato','sei_placche']){
  const m=rangeWorld(seed,1,4,'isles',mode==='sei_placche'?6:0),g=m.morph,h=m.range
  assert.equal(m.planet.plates.length,mode==='sei_placche'?6:1)
  if(mode==='senza_guida')tune22(m,g.rate,g.neutral,g.cross,{...g.rules,seek39:false,travel39:false})
  if(mode==='temperato')tune22(m,g.rate,g.neutral,g.cross,{...g.rules,climate38:0})
  while(m.t<60){
   advance(m)
   for(const e of h.links)if(!e.end)assert(e.path.every(i=>!m.cells[i].water&&!m.cells[i].rim&&!m.cells[i].ash))
   assert(m.animals.every(a=>a.track39&&!m.cells[a.i].water))
   assert.equal(h.history.length,m.t)
   if(mode==='temperato')assert(!h.history.at(-1).refuges)
  }
  for(const e of h.mix){
   const b=m.book[e.id];assert.notEqual(m.book[b.parent].origin39,m.book[b.father].origin39)
  }
  const crossings=h.journeys.filter(e=>e.path)
  for(const e of crossings){
   assert.equal(m.culture.zone[e.path[0]],e.u);assert.equal(m.culture.zone[e.i],e.v);assert.notEqual(e.u,e.v)
  }
  const max=k=>Math.max(...h.history.map(d=>d[k]))
  console.log([seed,mode,m.planet.plates.length,h.links.length,h.links.filter(l=>l.end).length,crossings.length,crossings.filter(e=>e.forced).length,h.contacts.length,h.mix.length,h.journeys.length-crossings.length,max('refuges'),max('sheltered'),m.animals.length].join(','))
 }
}
