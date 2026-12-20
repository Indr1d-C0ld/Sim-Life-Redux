const {planetWorld,advance,tune22}=require('../src/modello'),assert=require('node:assert/strict')
console.log('seme,mondo,scenario,giorno,terra,ghiaccio,bosco,vivi,fossili,emerse,sommerse,trasferiti,morti_dirette,coni')
for(const [seed,kind] of [[6,'ridge'],[3,'coast'],[9,'isles']]){
 const base=planetWorld(seed,1,4,kind)
 for(const [mode,opts] of Object.entries({ciclo:{},stabile:{climate38:0,volcano38:false,drift38:0},senza_deriva:{drift38:0},temperato:{climate38:0}})){
  const m=structuredClone(base),p=m.planet,g=m.morph
  tune22(m,g.rate,g.neutral,g.cross,{...g.rules,...opts})
  while(m.t<96){
   advance(m)
   assert(Math.abs(m.geo.balance)<1e-6)
   if(m.t%6)continue
   const f=p.frames.at(-1),seen=new Set()
   assert.equal(f.day,m.t);assert.equal(f.data.length,m.cells.length)
   for(const i of m.geo.order){
    const c=m.cells[i]
    if(!c.sea)assert(c.down>=0&&!seen.has(c.down))
    if(c.rim)assert.equal(c.z,base.cells[i].z)
    assert.equal((f.data.charCodeAt(i)&7)<2,c.water)
    seen.add(i)
   }
   assert.equal(seen.size,m.cells.length)
   assert(m.animals.every(a=>!m.cells[a.i].water))
   if(mode==='stabile')assert.equal(f.land,p.frames[0].land)
   if(m.t%24===0){
    const sum=k=>p.events.reduce((s,e)=>s+e[k],0)
    console.log([seed,kind,mode,m.t,f.land,f.ice,f.forest,f.alive,f.fossils,sum('emerged'),sum('flooded'),sum('moved'),sum('dead'),p.vents.length].join(','))
   }
  }
  assert.equal(p.vents.length,mode==='stabile'?0:3)
 }
}
