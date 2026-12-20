const {ecoWorld,advance,eventArea,validEvent,queueEvent,ecoHit}=require('../src/modello')
const assert=require('node:assert/strict')
const fs=require('fs')
function event(m,type,value,extra={}){
 const i=m.rad.patches[0].sites[0],w=40*m.scale
 return {type,value,x:i%w,y:i/w|0,area:'all',rx:12,ry:8,low:0,high:6000,habitat:'all',coverage:100,seed:73,day:1,duration:1,repeat:1,interval:120,minAge:0,maxAge:300,target:-1,name:'Lince',k:1,shape:28,diet:78,gene:70,...extra}
}
const test=ecoWorld(6,1,4)
const local=event(test,'heat',7,{area:'disk',rx:0})
assert.equal(eventArea(test,local),1)
assert.equal(eventArea(test,{...local,x:0,y:0}),0)
assert(!validEvent(test,{...local,value:9999}))
const individual=()=>{const v=test.animals[0];return {x:v.i%160,y:v.i/160|0,area:'disk',rx:0,target:v.sp}}
for(const [type,val] of Object.entries({heat:7,rain:0,growth:0,hunt:0,coupling:0,food:30,voles:0,energy:5,diet:75,shape:45,gene:60,remove:100,release:1})){
 const m=structuredClone(test)
 queueEvent(m,event(m,type,val,type==='release'?{area:'disk',rx:2}:individual()))
 const first=m.animals[0],c=m.cells[first.i]
 advance(m)
 assert.equal(m.eco.journal[0].affected,1,type)
 if(type==='remove')assert(!m.animals.includes(first))
 if(['shape','diet','gene'].includes(type))assert.equal(first[type],val/100)
 if(type==='rain')assert.equal(c.precip,0)
 if(type==='heat')assert.equal(c.heatDelta,7)
 advance(m)
 assert(c.heatDelta==null&&c.rainFactor==null&&c.pressure==null&&c.regrowth==null&&c.coupling==null)
}
assert(ecoHit({shape:1,diet:.5},{shape:1},{})>ecoHit({shape:0,diet:.5},{shape:1},{}))
assert.equal(ecoHit({shape:1,diet:.5},{shape:1},{coupling:0}),ecoHit({shape:0,diet:.5},{shape:1},{coupling:0}))
const demo=ecoWorld(6,1,10)
const plan=[event(demo,'release',32,{area:'disk',rx:15}),event(demo,'rain',5,{area:'rect',rx:36,ry:24,day:5,duration:14,interval:30,repeat:2}),event(demo,'hunt',0,{day:20,duration:8,habitat:'wood'})]
fs.writeFileSync('Lince-e-siccita.json',JSON.stringify({format:'ecotono20',scale:10,kind:'ridge',map:1,seed:6,plan},null,2))
console.log('seme,scenario,giorno,lepri,volpi,linci,cattureGrandi,cattureArvicole,formaLepri,formaVolpi,dietaLepri,dietaVolpi')
for(let seed=1;seed<=12;seed++){
 const base=ecoWorld(seed,1,4)
 for(const trial of ['controllo','senzaCorrispondenza','lince','siccita']){
  const m=structuredClone(base)
  if(trial==='senzaCorrispondenza')queueEvent(m,event(m,'coupling',0,{duration:120}))
  if(trial==='lince')queueEvent(m,event(m,'release',20))
  if(trial==='siccita')queueEvent(m,event(m,'rain',5,{day:5,duration:14,interval:30,repeat:2}))
  for(let t=1;t<=120;t++){
   const h=advance(m),stats=m.eco.samples.at(-1).stats
   assert(Math.abs(h.waterError)<1e-6)
   assert.equal(h.hares+h.foxes,stats.reduce((v,s)=>v+s.n,0))
   assert(m.animals.every(a=>a.shape>=0&&a.shape<=1&&a.diet>=0&&a.diet<=1&&!m.cells[a.i].rim))
   if(t%30===0)console.log([seed,trial,t,stats[0].n,stats[1].n,stats[2]?.n||0,m.kills,m.caught,h.hareShape,h.foxShape,h.hareDiet,h.foxDiet].join(','))
  }
 }
}
