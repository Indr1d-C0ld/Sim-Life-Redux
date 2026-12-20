const {herdWorld,advance,tune22}=require('../src/modello')
const assert=require('node:assert/strict')
console.log('seme,giorno,obiettivo,melata,docilita,cura')
for(let seed=1;seed<=6;seed++){
 const base=herdWorld(seed,1,4,'ridge')
 for(let i=0;i<10;i++)advance(base)
 for(const goal33 of [0,1]){
  const m=structuredClone(base),g=m.morph,start=m.herd.events.length
  tune22(m,g.rate,g.neutral,g.cross,{...g.rules,goal33})
  while(m.t<60)advance(m)
  const choices=m.herd.events.slice(start).filter(e=>e.type==='Selezione')
  assert(choices.length&&choices.every(e=>e.line===goal33))
  const d=m.herd.history.at(-1)
  console.log([seed,m.t,['melata','docilita'][goal33],d.yield,d.docile,d.care].join(','))
 }
}
