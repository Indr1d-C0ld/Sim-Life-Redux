const {developmentWorld,meiosis23,develop23,mate23,tune22,advance,dna22,phenotype}=require('../src/modello')
const assert=require('node:assert/strict')
const base='001100075111111',alt='201100075111111'
assert.equal(develop23([base,alt])[0],'0')
assert.equal(develop23([alt,alt])[0],'2')
for(const [i,out] of [[12,'001100075222'],[13,'001102075111'],[14,'001100295111']]){
 const s=base.slice(0,i)+'2'+base.slice(i+1)
 assert.equal(develop23([base,s]),base.slice(0,12))
 assert.equal(develop23([s,s]),out)
}
const rng={s:37},freq=[0,0,0]
for(let j=0;j<20000;j++){
 const sample=()=>+meiosis23([base,alt],50,rng).strand[0]/2
 freq[sample()+sample()]++
}
console.error('Incrocio eterozigoti',freq)
assert(freq.every((n,i)=>Math.abs(n-[5000,10000,5000][i])<300))
console.log('seme,crossingPercento,nati,scambi,mutazioni,nascoste,regolatoriMutati,regolatoriEspressi,vivi,formeVive,generazioneMax')
for(let seed=1;seed<=6;seed++){
 const source=developmentWorld(seed,1,4,'ridge')
 for(const cross of [0,50,100]){
  const m=structuredClone(source)
  tune22(m,36,false,cross)
  for(let t=0;t<90;t++)advance(m)
  const born=Object.values(m.book).filter(a=>a.parent)
  let cuts=0
  for(const a of born){
   const parents=[m.book[a.parent],m.book[a.father]]
   assert.equal(parents[0].sex,'F');assert.equal(parents[1].sex,'M')
   const original=parents.map((p,j)=>{
    assert.equal(a.sp,p.sp)
    return [...a.origin[j]].map((v,i)=>{
     if(i%5&&a.origin[j][i-1]!==v)cuts++
     const x=p.pair[+v][i]
     assert.equal(a.pair[j][i]!==x,a.side===j&&a.locus===i)
     return x
    }).join('')
   })
   assert.equal(develop23(original),a.before??a.dna)
   assert.equal(develop23(a.pair),a.dna)
  }
  if(cross!==50)assert.equal(cuts,cross===0?0:6*born.length)
  for(const a of m.animals)assert.equal(dna22(phenotype(m,a,true)),m.book[a.id].dna)
  const mut=born.filter(a=>a.locus!=null),reg=mut.filter(a=>a.locus>=12)
  console.log([seed,cross,born.length,cuts,mut.length,mut.filter(a=>a.dna===a.before).length,reg.length,reg.filter(a=>a.dna!==a.before).length,m.animals.length,new Set(m.animals.map(a=>m.book[a.id].dna)).size,Math.max(...born.map(a=>a.gen))].join(','))
 }
}
// Corridoio largo una cella. Nessuna ricerca attraverso acqua, cenere o bordo.
const w=developmentWorld(9,1,4,'ridge'),occ=[]
for(const c of w.cells)c.water=true
const a={id:1,i:322,sp:0,age:40},b={id:2,i:330,sp:0,age:40}
w.book[1].sex='F';w.book[2].sex='M'
for(let j=322;j<=331;j++)w.cells[j]={water:false,rim:false,ash:false}
occ[330]=b
assert.equal(mate23(w,a,occ),b)
for(const field of ['water','ash','rim']){
 w.cells[326][field]=true;assert.equal(mate23(w,a,occ),undefined);w.cells[326][field]=false
}
for(const patch of [{age:1},{sp:1},{dead:true}]){
 occ[330]={...b,...patch};assert.equal(mate23(w,a,occ),undefined)
}
occ[330]=b;w.book[2].sex='F';assert.equal(mate23(w,a,occ),undefined)
w.book[2].sex='M';occ[330]=null;occ[331]={...b,i:331}
assert.equal(mate23(w,a,occ),undefined)
console.error('OK trasmissioni, barriere, sesso, maturità, distanza e specie')
