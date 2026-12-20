const {ontoWorld,advance,phenotype,age24,growth24}=require('../src/modello')
const assert=require('node:assert/strict')
const m=ontoWorld(6,1,4,'ridge')
const a=m.animals[0],r=m.book[a.id]
Object.assign(r,{entry:0,age:0,steps:'',progress:0})
a.age=0
for(const en of [7,1]){
 const w=structuredClone(m),animal=w.animals[0],z=w.book[a.id]
 animal.en=en
 for(let t=0;t<r.mat;t++)age24(w,animal)
 const v=phenotype(w,z,true)
 console.error('Riserva',en,'sviluppo',v.onto.g,'massa',v.mass)
 assert.equal(v.onto.g===1,en===7)
 assert.equal(growth24(z,0),0)
}
console.log('seme,specie,natiG1a30,maturiG90,femmineMature,maschiMaturi,maturiInRitardo,etaMediaMaturita,mortiImmaturi')
for(let seed=1;seed<=8;seed++){
 const w=ontoWorld(seed,1,4,'ridge')
 for(let t=0;t<90;t++)advance(w)
 for(const a of w.animals)assert.equal(a.age,w.book[a.id].age)
 for(const k of [0,1]){
  const cohort=Object.values(w.book).filter(a=>a.k===k&&a.parent&&a.day<=30)
  const grown=cohort.filter(a=>a.progress===a.mat*10)
  for(const z of cohort){
   const f=(t,s)=>phenotype(w,z,true,z.dna,t,s)
   assert.equal(f(0,'F').mass,f(0,'M').mass)
   assert(f(z.life,'F').mass<f(z.life,'M').mass)
   assert(f(z.life,'F').pace<f(Math.min(z.mat*2,z.life*.7),'F').pace)
   assert(z.steps.length<=z.age)
   if(z.progress===10*z.mat)assert.equal(growth24(z,z.steps.length),1)
  }
  const n=grown.filter(z=>z.sex==='F').length
  console.log([seed,w.eco.catalog[k].name,cohort.length,grown.length,n,grown.length-n,grown.filter(z=>z.steps.length>z.mat).length,grown.length?(grown.reduce((s,z)=>s+z.steps.length,0)/grown.length).toFixed(3):'',cohort.filter(z=>z.end!=null&&z.progress<10*z.mat).length].join(','))
 }
}
