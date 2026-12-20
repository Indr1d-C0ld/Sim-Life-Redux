const {campaign46,guideWorld,advance,measures46}=require('../src/modello'),assert=require('node:assert/strict')
console.log('seme,ambiente,inizio,durata,fattore,base,prova,coppia,delta_animali,delta_piante,delta_genotipi,delta_aree,delta_fossili,verdetto')
for(const [seed,kind] of [[6,'ridge'],[3,'coast'],[9,'isles']]){
 const world=guideWorld(seed,1,4,kind)
 for(let j=0;j<18;j++)advance(world)
 const before=JSON.stringify(world),plant='V'+(1+world.herb.nodes.find(n=>n.k===1).id)
 assert.equal(world.natural.academy.issues.length,world.guide.frames.length)
 const params={world,animal:'R1',plant,team:[0,1,2,3,4],reps:1,days:6,title:'Censimento'}
 if(seed===6)params.days=18
 const t=campaign46(params)
 assert.equal(JSON.stringify(world)===before,true)
 const controls=t.studies[0].runs[0].series.map(a=>a[0])
 for(const s of t.studies){
  const p=t.brief.plans[s.lead]
  for(const [i,r] of s.runs.entries()){
   assert.deepEqual(r.series.map(a=>a[0]),controls)
   assert.deepEqual(r.series[0],[t.brief.stats,t.brief.stats])
   console.log([seed,kind,18,t.days,p.key,p.base,p.change,i+1,...s.delta,s.verdict].join(','))
  }
 }
 for(let d=0;d<=params.days;d++){
  assert.deepEqual(controls[d],measures46(world,'R1',plant))
  if(d<params.days)advance(world)
 }
}
