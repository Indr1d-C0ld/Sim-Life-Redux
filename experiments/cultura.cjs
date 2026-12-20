const {cultureWorld,advance,tune22,distance26}=require('../src/modello')
const assert=require('node:assert/strict')
assert.equal(distance26([{counts:[10,0,0]},{counts:[0,10,0]}]),1)
assert.equal(distance26([{counts:[10,0,0]},{counts:[10,0,0]}]),0)
assert.equal(distance26([{counts:[10,0,0]},{counts:[0,9,0]}]),null)
console.log('seme,scenario,giorno,zone,divergenza,imitazioni,scoperte,passaggiMax,confronti,vivi,daAltriTerritori')
for(let seed=1;seed<=6;seed++){
 const base=cultureWorld(seed,1,4,'isles')
 if(process.argv.includes('--ridotta'))base.config.attack=8
 for(const mode of ['completo','senzaRango','senzaImitazione','contatto']){
  const m=structuredClone(base),c=m.culture,g=m.morph
  tune22(m,g.rate,g.neutral,g.cross,{...g.rules,imitate:mode!=='senzaImitazione',hierarchy:mode!=='senzaRango',bridge:mode==='contatto'})
  for(let t=1;t<=90;t++){
   advance(m)
   if(t%30)continue
   const rows=Object.entries(c.history[t].rows).filter(([k,r])=>k.startsWith('0/')&&r.counts.slice(0,3).reduce((a,b)=>a+b)>=10).map(([k,r])=>r)
   const copies=c.nodes.filter(n=>n.source>=0).length
   const duels=c.history.reduce((s,d)=>s+d.duels,0)
   console.log([seed,mode,t,rows.length,distance26(rows)?.toFixed(6)??'',copies,c.nodes.length-copies,c.nodes.reduce((v,n)=>Math.max(v,n.depth),0),duels,m.animals.length,c.nodes.filter(n=>n.remote).length].join(','))
   assert.equal(copies,c.history.reduce((s,d)=>s+d.copies,0))
   if(mode==='senzaImitazione')assert.equal(copies,0)
   if(mode==='senzaRango')assert.equal(duels,0)
   assert.equal(Object.values(c.history[t].rows).reduce((n,r)=>n+r.counts.reduce((a,b)=>a+b),0),m.animals.length)
  }
  for(const [i,n] of c.nodes.entries()){
   assert(n.previous<i&&n.source<i)
   if(n.source<0)continue
   const p=c.nodes[n.source]
   assert(p.id!==n.id&&p.day<n.day&&p.depth+1===n.depth&&p.way===n.way)
   assert.equal(m.book[n.id].sp,m.book[p.id].sp)
   assert.equal(n.zone!==p.zone,n.remote)
   if(n.remote)assert.equal(mode,'contatto')
  }
  const minds=Object.values(m.book).map(r=>r.school)
  assert(Math.abs(minds.reduce((s,h)=>s+h.rank-1000,0))<1e-6)
  assert.equal(minds.reduce((s,h)=>s+h.taught,0),c.nodes.filter(n=>n.source>=0).length)
 }
}
