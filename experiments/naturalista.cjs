const {guideWorld,report45,forecast45,advance,init45}=require('../src/modello')
const assert=require('node:assert/strict')
console.log('seme,ambiente,giorno,ramo,fattore,base,trattamento,durata,coppia,stato_casuale,controllo,prova,delta,previsto')
for(const [seed,kind] of [[6,'ridge'],[3,'coast'],[9,'isles']]){
 const world=guideWorld(seed,1,4,kind)
 for(let i=0;i<30;i++)advance(world)
 assert.equal(world.natural.papers.length,world.guide.frames.length)
 for(const [j,t] of world.natural.papers.entries())assert.equal(t.report.day,world.guide.frames[j].day)
 const notes=world.natural.notes
 init45(world)
 assert.deepEqual(notes,world.natural.notes)
 const before=JSON.stringify(world)
 for(const code of ['R1','R2','V1','V5']){
  const report=report45(world,code),plan=report.plans[0],days=6
  assert(!report.lines.join('').includes('undefined'))
  const result=forecast45({world,code,plan,days,reps:code==='R1'?3:1})
  result.runs.forEach((r,j)=>{
   assert.deepEqual(r.series[0],[report.initial,report.initial])
   console.log([seed,kind,30,code,plan.key,plan.base,plan.change,days,j+1,r.rng,...r.series.at(-1),r.delta,plan.sign].join(','))
  })
  if(code==='R1'){
   const sham=forecast45({world,plan:{...plan,change:plan.base},code,days,reps:1})
   assert(sham.runs[0].series.every(([a,b])=>a===b))
   assert.deepEqual(sham.runs[0].series.map(a=>a[0]),result.runs[0].series.map(a=>a[0]))
  }
 }
 assert.equal(JSON.stringify(world)===before,true)
}
