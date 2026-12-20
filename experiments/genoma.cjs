const {morphWorld,advance,phenotype,tune22,dna22,keys22}=require('../src/modello')
const assert=require('node:assert/strict')
function run(m,rate,neutral){
 tune22(m,rate,neutral)
 for(let t=0;t<90;t++)advance(m)
 for(const a of m.animals)assert.equal(dna22(phenotype(m,a,true)),m.book[a.id].dna)
 const born=Object.values(m.book).filter(r=>r.parent)
 for(const r of born){
  const p=m.book[r.parent]
  assert.equal([...r.dna].filter((v,i)=>v!==p.dna[i]).length,+(r.locus!=null))
  if(r.locus!=null)assert.notEqual(r.dna[r.locus],p.dna[r.locus])
  if(!rate)assert.equal(r.dna,p.dna)
 }
 return born
}
console.log('seme,effetti,specie,nati,mutazioni,vivi,genomi,variantiVive,mutantiG1entro30,viviG90traMutanti,figliMutanti')
for(let seed=1;seed<=8;seed++){
 const base=morphWorld(seed,1,4,'ridge')
 for(const neutral of [true,false]){
  const m=structuredClone(base),born=run(m,36,neutral)
  if(seed===1&&neutral){
   const fixed=structuredClone(base)
   run(fixed,0,true)
   assert.deepEqual(m.animals,fixed.animals)
   assert.deepEqual(m.bio.history,fixed.bio.history)
  }
  for(const k of [0,1]){
   const live=m.animals.filter(a=>a.k===k).map(a=>m.book[a.id]),all=born.filter(a=>a.k===k),cohort=new Set(all.filter(r=>r.gen===1&&r.day<=30&&r.locus!=null).map(r=>r.id))
   console.log([seed,neutral?'neutri':'attivi',m.eco.catalog[k].name,all.length,all.filter(a=>a.locus!=null).length,live.length,new Set(live.map(a=>a.dna)).size,live.filter(a=>a.dna!==m.book[a.root].dna).length,cohort.size,live.filter(r=>cohort.has(r.id)).length,all.filter(r=>cohort.has(r.parent)).length].join(','))
  }
 }
}
