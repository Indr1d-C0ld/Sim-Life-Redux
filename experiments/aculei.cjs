// Introduzione sperimentale al giorno 10. Gli stessi ID ricevono il tratto nei due rami.
const {morphWorld,advance,tune22}=require('../src/modello')
const assert=require('node:assert/strict')
console.log('seme,effetti,dorso,iniziali,predati,fame,vivi,figli,figliVivi')
for(let seed=1;seed<=8;seed++){
 const base=morphWorld(seed,1,4,'ridge')
 tune22(base,0,false)
 for(let t=0;t<10;t++)advance(base)
 const ids=base.animals.filter(a=>a.k===0&&a.gen===1).map(a=>a.id)
 let state=seed+173
 for(let i=ids.length-1;i>0;i--){
  state=(Math.imul(state,1664525)+1013904223)>>>0
  const j=Math.floor((i+1)*state/4294967296)
  ;[ids[i],ids[j]]=[ids[j],ids[i]]
 }
 const n=Math.floor(ids.length/2),groups=[new Set(ids.slice(0,n)),new Set(ids.slice(n,n*2))]
 for(const id of groups[1]){
  const r=base.book[id]
  assert.equal(r.dna[5],'0')
  r.dna=r.dna.slice(0,5)+'2'+r.dna.slice(6);r.locus=5
 }
 for(const neutral of [true,false]){
  const m=structuredClone(base)
  tune22(m,0,neutral)
  for(let t=10;t<90;t++)advance(m)
  for(const [j,g] of groups.entries()){
   const cohort=[...g].map(id=>m.book[id]),kids=Object.values(m.book).filter(a=>g.has(a.parent)&&a.day>10)
   const count=c=>cohort.filter(a=>a.cause===c).length
   assert.equal(count(null)+count('predazione')+count('fame'),n)
   assert(kids.every(a=>a.dna===m.book[a.parent].dna))
   console.log([seed,neutral?'neutri':'attivi',j?'aculei':'liscio',n,count('predazione'),count('fame'),count(null),kids.length,kids.filter(a=>a.end==null).length].join(','))
  }
 }
}
