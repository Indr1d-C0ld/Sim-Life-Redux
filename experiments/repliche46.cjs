const {campaign46,guideWorld,advance}=require('../src/modello'),assert=require('node:assert/strict')
const world=guideWorld(6,1,4,'ridge')
while(world.t<18)advance(world)
const t=campaign46({world,animal:'R1',plant:'V2',team:[1,2],reps:3,days:12,title:'Impollinazione e diversità'})
console.log('fattore,coppia,stato_casuale,piante_controllo,piante_prova,genotipi_controllo,genotipi_prova')
for(const a of t.studies){
 assert.equal(new Set(a.runs.map(r=>r.rng)).size,3)
 for(const [j,run] of a.runs.entries()){
  const [c,p]=run.series.at(-1)
  assert.deepEqual(run.series.map(r=>r[0]),t.studies[0].runs[j].series.map(r=>r[0]))
  console.log([t.brief.plans[a.lead].key,j+1,run.rng,c[1],p[1],c[2],p[2]].join(','))
 }
}
