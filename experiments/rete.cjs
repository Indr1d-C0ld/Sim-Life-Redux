const {prepare,csvText}=require('../src/batch.js')
const {advance,intervene}=require('../src/modello.js')
const fs=require('node:fs'),assert=require('node:assert/strict')
const rows=[],validation=process.argv[2]==='verifica'
const isolation=process.argv[2]==='isolamento'
const trials=isolation?['200']:validation?['base','140','180','200']:['base','100','120','140']
const offset=validation||isolation?30:0
for(let map=0;map<3;map++)for(let seed=offset+1;seed<=offset+30;seed++){
 const base=prepare(seed,map)
 for(const trial of trials){
  const m=structuredClone(base)
  if(trial!=='base'){intervene(m,'colonie');intervene(m,'fecundity',null,+trial)}
  if(isolation)intervene(m,'huntVoles',null,0)
  for(let i=31;i<=630;i++){
   const r=advance(m)
   assert.equal(r.voles,r.introduced+r.recruits-r.starved-r.caught-r.removed)
   assert(m.voles.every((n,i)=>n>=0&&n<=8&&(!n||!m.cells[i].water&&!m.cells[i].ash)))
  }
  const r=m.history.at(-1),fox=Object.values(m.book).filter(a=>a.k)
  rows.push({map,seed,trial,hares:r.hares,foxes:r.foxes,voles:r.voles,caught:r.caught,born:r.foxesBorn,hunger:fox.filter(a=>a.cause==='fame').length,age:fox.filter(a=>a.cause==='età').length,firstZero:m.history.find(r=>!r.foxes)?.day??''})
 }
}
fs.writeFileSync(isolation?'isolamento.csv':validation?'verifica-rete.csv':'rete.csv',csvText(rows))
for(const t of trials){
 const a=rows.filter(r=>r.trial===t)
 console.log(t,a.length,a.filter(r=>r.foxes).length,a.filter(r=>r.hares).length,a.filter(r=>r.hares&&r.foxes&&r.voles).length)
 console.log(Object.fromEntries(['hares','foxes','voles','caught','born','hunger','age'].map(k=>[k,a.reduce((s,r)=>s+r[k],0)])))
}
