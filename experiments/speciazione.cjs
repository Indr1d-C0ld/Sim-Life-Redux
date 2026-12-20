const {archipelagoWorld,islandGeneration,advance,lineages}=require('../src/modello')
const assert=require('node:assert/strict')
function checkMap(m){
 const w=40*m.scale,groups=new Set(),land=new Set(m.cells.flatMap((c,i)=>c.sea?[]:[i]))
 assert(m.arch.pops.length>=3&&m.arch.pops.length<=8)
 for(const p of m.arch.pops){
  assert.equal(p.sites.length,64)
  const q=[p.sites[0]],seen=new Set(q)
  assert(land.delete(q[0]))
  for(const i of q)for(let y=-1;y<2;y++)for(let x=-1;x<2;x++){
   const j=i+y*w+x
   if(land.delete(j)){seen.add(j);q.push(j)}
  }
  assert(p.sites.every(i=>seen.has(i)&&!m.cells[i].water))
  assert.equal(q.filter(i=>!m.cells[i].water).length,p.area)
  groups.add(p.area)
 }
 assert.equal(land.size,0)
 assert(groups.size>=2)
}
console.log('seme,isole,areaMin,areaMax,scenario,primaSeparazione,gruppi40,gruppi60,barriere60,incontri41_60,accettati41_60')
for(let seed=1;seed<=36;seed++){
 const m=archipelagoWorld(seed),init=m.arch
 checkMap(m)
 if(seed===6){
  const copy=archipelagoWorld(seed)
  assert.deepEqual(copy.arch,init)
  const a=structuredClone(init)
  for(let t=1;t<=30;t++)advance(copy)
  islandGeneration(a,seed,30,0)
  assert.deepEqual(a,copy.arch)
  for(const scale of [6,8])checkMap(archipelagoWorld(seed,1,scale))
 }
 const sizes=init.pops.map(p=>p.area)
 for(const scenario of ['isolamento','contatto','senzaMutazioni','senzaPreferenze']){
  const a=structuredClone(init)
  if(scenario==='senzaMutazioni')a.spec.mutation=0
  if(scenario==='senzaPreferenze')a.spec.choice=0
  let accepted=0,trials=0
  for(let g=1;g<=60;g++){
   if(g===41&&scenario==='contatto')a.flow=25
   islandGeneration(a,seed,g*30,0)
   const r=a.log.at(-1)
   assert(r.crosses<=r.attempts&&r.attempts<=64*a.pops.length)
   assert(r.pairs.every(p=>p.value>=0&&p.value<=1))
   if(scenario.startsWith('senza'))assert.equal(lineages(r).length,1)
   if(g>40){accepted+=r.crosses;trials+=r.attempts}
  }
  const first=a.log.findIndex(r=>lineages(r).length>1)
  console.log([seed,a.pops.length,Math.min(...sizes),Math.max(...sizes),scenario,first<0?'':first,lineages(a.log[40]).length,lineages(a.log[60]).length,a.log[60].pairs.filter(p=>p.streak>=5).length,trials,accepted].join(','))
 }
}
