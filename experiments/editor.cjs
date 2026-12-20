const {bioWorld,webSnapshot,commitWeb,checkWeb,queueEvent,advance}=require('../src/modello')
const assert=require('node:assert/strict'),fs=require('fs')
function design(m){
 const d=webSnapshot(m)
 const recipes=[
  ['Silvano',0,{body:1,head:2,feet:2,ears:3,tail:3,back:1,coat:1,pigment:14,accent:12,mass:116,burn:86,woods:68,pace:84,sight:70,social:28,shape:46,diet:55},[45,85,100,35,0,0,0,0]],
  ['Vespera',1,{body:0,head:3,feet:2,ears:2,tail:2,back:3,coat:2,pigment:9,accent:5,mass:128,burn:85,woods:72,pace:95,sight:95,social:-20,shape:62,diet:88},[0,0,0,35,80,40,100,0]]]
 for(const [name,k,mods,links] of recipes){
  d.catalog.push({name,k});d.bodies.push({...d.bodies[k],...mods});d.links.push(links)
 }
 d.links[0].push(0,0);d.links[1].push(60,0)
 return d
}
function release(m,j,n){
 const s=m.eco.catalog[j],b=m.bio.bodies[j],w=m.scale*40,i=m.rad.patches[0].sites[0]
 queueEvent(m,{type:'release',name:s.name,target:j,k:s.k,shape:b.shape,diet:b.diet,gene:b.gene,area:'disk',x:i%w,y:i/w|0,rx:14,ry:8,low:0,high:6000,coverage:100,habitat:'all',minAge:0,maxAge:300,seed:73,day:1,duration:1,repeat:1,interval:1,value:n})
}
const example=bioWorld(6,1,4)
const sheet=design(example)
checkWeb(example,sheet)
fs.writeFileSync('Silvano-Vespera.json',JSON.stringify({format:'ecotono21',...sheet},null,2))
for(const x of [-1,101,NaN]){
 const bad=structuredClone(sheet);bad.links[2][4]=x;assert.throws(()=>commitWeb(example,bad))
}
const starving=structuredClone(example)
commitWeb(starving,{...sheet,links:sheet.links.map(row=>row.map(()=>0))})
for(let t=0;t<10;t++){advance(starving);assert.deepEqual(starving.bio.history[t],{})}
const reverse=structuredClone(example),d=structuredClone(sheet)
d.links=d.links.map(row=>row.map(()=>0));d.links[0][5]=100
commitWeb(reverse,d);reverse.config.attack=100
for(let t=0;t<5;t++)advance(reverse)
assert(reverse.bio.history.some(h=>h['0/5']))
assert(reverse.bio.history.every(h=>Object.keys(h).every(k=>k==='0/5')))
console.log('seme,rete,giorno,lepri,volpi,silvani,vespere,silvaniMangiatiDaVespera,volpiMangiateDaVespera,fruttiSilvano')
for(let seed=1;seed<=8;seed++){
 const base=bioWorld(seed,1,4)
 let fullWorld
 for(const full of [true,false]){
  const m=structuredClone(base),d=design(m)
  if(!full)d.links[3][6]=0
  commitWeb(m,d)
  release(m,2,70);release(m,3,14)
  for(let i=1;i<=90;i++){
   const h=advance(m)
   assert(Math.abs(h.waterError)<1e-6)
   assert.equal(new Set(m.animals.map(a=>a.i)).size,m.animals.length)
   for(const [key,f] of Object.entries(m.bio.history.at(-1))){
    const [j,k]=key.split('/').map(Number)
    assert(d.links[j][k]>0&&f.energy>0)
   }
   if(i%30===0){
    const hits=k=>m.bio.history.reduce((s,h)=>s+(h[k]?.amount||0),0)
    console.log([seed,full?'completa':'senzaSilvanoPerVespera',i,...m.eco.samples.at(-1).stats.map(x=>x.n),hits('3/6'),hits('3/5'),hits('2/2')].join(','))
   }
  }
  if(seed===6&&!full){
   const start=structuredClone(base)
   commitWeb(start,d);release(start,2,70);release(start,3,14)
   fullWorld.bio.changes.unshift(start.bio.changes[0])
   const i=start.rad.patches[0].sites[0],view={x:(i%160)*16-320,y:(i/160|0)*16-200,zoom:1,marks:[]}
   fs.writeFileSync('Rete-appaiata-G90.json',JSON.stringify({version:21,m:fullWorld,control:m,start,tracked:null,view}))
  }
  if(seed===6&&full){
   fullWorld=structuredClone(m)
   fs.writeFileSync('Rete-G90.json',JSON.stringify({version:21,m,control:null,start:null,tracked:null}))
   const c=JSON.parse(JSON.stringify(m))
   assert.deepEqual(advance(m),advance(c))
   assert.deepEqual(m.bio,c.bio)
  }
 }
}
