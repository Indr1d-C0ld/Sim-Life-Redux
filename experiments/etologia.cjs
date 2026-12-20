const {behaviorWorld,advance,tune22}=require('../src/modello')
const assert=require('node:assert/strict')
console.log('seme,escluso,vivi90,nati,parate,accettate,pasti,energia,quotaGruppi,parataMediaG0,parataMediaG90,maturiNatiEntro30,natiEntro30')
for(let seed=1;seed<=6;seed++){
 const base=behaviorWorld(seed,1,4,'ridge')
 for(const mode of ['nessuno','learn','care','court','group']){
  const m=structuredClone(base),g=m.morph
  if(mode!=='nessuno')tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[mode]:false})
  const mean=m.animals.reduce((s,a)=>s+m.book[a.id].mind.traits[3],0)/m.animals.length
  for(let t=0;t<90;t++)advance(m)
  const rows=m.beh.history,sum=k=>rows.reduce((s,d)=>s+d[k],0)
  const records=Object.values(m.book),kids=records.filter(a=>a.parent&&a.day<=30)
  const total=k=>records.reduce((s,a)=>s+a.mind[k],0)
  assert(Math.abs(total('given')-total('received'))<1e-6)
  assert(Math.abs(sum('energy')-total('received'))<1e-6)
  assert.equal(sum('pairs')*2,total('pairs'))
  assert(rows.every(d=>d.grouped<=d.n&&d.pairs<=d.offers))
  if(mode==='care')assert.equal(sum('gifts'),0)
  if(mode==='court')assert.equal(sum('offers'),0)
  if(mode==='learn')assert(records.every(a=>a.mind.quality.every(x=>x===0)))
  for(const r of records){
   const h=r.mind
   assert(h.path.length<=12&&h.visits[0]+h.visits[1]===h.days)
   assert(h.traits.every((v,i)=>v===(h.pair[0][i]+h.pair[1][i])/200))
   if(r.parent)for(const [k,id] of [r.parent,r.father].entries()){
    const p=m.book[id].mind
    assert(h.pair[k].every((v,i)=>p.pair.some(s=>Math.abs(s[i]-v)<=15)))
   }
  }
  console.log([seed,mode,m.animals.length,sum('births'),sum('offers'),sum('pairs'),sum('gifts'),sum('energy').toFixed(3),(sum('grouped')/sum('n')).toFixed(5),mean.toFixed(5),rows.at(-1).means[3].toFixed(5),kids.filter(a=>a.progress===10*a.mat).length,kids.length].join(','))
 }
}
