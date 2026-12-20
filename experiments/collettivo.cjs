const {collectiveWorld,advance,tune22}=require('../src/modello')
const assert=require('node:assert/strict')
console.log('seme,scenario,giorno,vivi,catture,piani,attacchiCoordinati,riusciti,bonusDecisivo,conRichiamo,energiaRipartita,ripari,multiCostruttore,interventi,attacchiProtetti,marcatureAttive,contese')
for(let seed=1;seed<=6;seed++){
 const base=collectiveWorld(seed,1,4,'ridge')
 for(const mode of ['completo','pack','build','border']){
  const m=structuredClone(base),g=m.morph,c=m.collective
  if(mode!=='completo')tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[mode]:false})
  for(let t=1;t<=60;t++){
   advance(m)
   const d=c.history.at(-1)
   assert(d.attempts<=d.plans&&d.caught<=d.attempts)
   if(mode==='pack')assert.equal(c.hunts.length,0)
   if(mode==='build')assert.equal(c.dens.length,1)
   if(mode==='border')assert.equal(d.tiles,0)
   if(t%30)continue
   const sum=k=>c.history.reduce((s,v)=>s+v[k],0)
   const ready=c.dens.filter(h=>h?.hp>=3)
   assert.equal(d.complete,ready.length)
   assert.equal(sum('attempts'),c.hunts.length)
   assert.equal(sum('work'),c.dens.slice(1).reduce((s,h)=>s+Object.values(h.builders).reduce((a,b)=>a+b,0),0))
   assert(Math.abs(sum('shared')-Object.values(m.book).reduce((s,r)=>s+r.team.shared,0))<1e-6)
   for(const h of c.hunts){
    assert.equal(h.success,h.roll<h.boosted)
    assert.equal(m.book[h.leader].sp,m.book[h.helper].sp)
    assert(h.helper!==h.leader&&h.share>=0&&(!h.share||h.success))
    const w=40*m.scale,x=i=>i%w-h.p%w,y=i=>Math.floor(i/w)-Math.floor(h.p/w)
    for(const i of [h.block,h.from])assert.equal(Math.max(Math.abs(x(i)),Math.abs(y(i))),1)
    assert(x(h.block)*x(h.from)+y(h.block)*y(h.from)<=0)
    if(h.success)assert.equal(m.book[h.prey].end,h.day)
   }
   for(const i in c.claims)assert(!m.cells[i].water&&!m.cells[i].rim&&c.dens[c.claims[i].home].hp>0)
   console.log([seed,mode,t,m.animals.length,m.kills,sum('plans'),sum('attempts'),sum('caught'),c.hunts.filter(h=>h.success&&h.roll>=h.chance).length,sum('guided'),sum('shared').toFixed(4),d.complete,ready.filter(h=>Object.keys(h.builders).length>1).length,sum('work'),sum('protected'),d.tiles,sum('disputes')].join(','))
  }
 }
}
