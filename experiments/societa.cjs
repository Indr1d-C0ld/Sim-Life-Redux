const {societyWorld,advance,tune22}=require('../src/modello')
const assert=require('node:assert/strict')
console.log('seme,scenario,giorno,vivi,gruppi,guide,alleanzeAttive,successioniCum,trasferimentiCum,restituzioniCum,conflittiCum')
for(let seed=1;seed<=6;seed++){
 const base=societyWorld(seed,1,4,'ridge')
 for(const mode of ['completo','leaders','esteem','returns','pacts','strife']){
  const m=structuredClone(base),g=m.morph,s=m.society
  if(mode!=='completo')tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[mode]:false})
  const credits=new Map()
  for(let t=1;t<=60;t++){
   const start=s.events.length
   advance(m)
   const d=s.history.at(-1)
   for(const h of Object.values(s.groups))if(h.leader){
    const r=m.book[h.leader]
    assert(h.members.includes(h.leader)&&r.progress>=10*r.mat&&r.end==null)
   }
   for(const e of s.events.slice(start)){
    if(e.type==='Dono'){
     const key=e.a+'-'+e.b
     if(!credits.has(key))credits.set(key,[])
     credits.get(key).push(t)
    }
    if(e.type==='Restituzione')assert(credits.get(e.b+'-'+e.a).shift()<t)
    if(e.type==='Alleanza')assert(s.edges[e.x+'-'+e.y].contacts>=2)
   }
   for(const [key,field] of Object.entries({returns:'returns',leaders:'leaders',strife:'fights',pacts:'pacts'}))if(mode===key)assert.equal(d[field],0)
   if(t%30)continue
   const sum=k=>s.history.reduce((n,r)=>n+r[k],0)
   console.log([seed,mode,t,m.animals.length,d.groups,d.leaders,d.pacts,...['changes','gifts','returns','fights'].map(sum)].join(','))
  }
 }
}
