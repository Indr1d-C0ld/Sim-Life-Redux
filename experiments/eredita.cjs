const {geneticWorld,advance,intervene,gamete,express}=require('../src/modello.js')
const {csvText}=require('../src/batch.js'),assert=require('node:assert/strict')
const rows=[],draws=[]
for(const pair of [[3,0],[2,1]])for(const cross of [0,10,25,50]){
 const n=[0,0,0,0]
 for(let h=0;h<100000;h++)n[gamete(pair,cross,0,h)]++
 for(let j=0;j<4;j++)assert(Math.abs(n[j]/100000-(pair.includes(j)?1-cross/100:cross/100)/2)<.005)
 draws.push({phase:pair[0]===3?'TC/tc':'Tc/tC',cross,tc:n[0],tC:n[1],Tc:n[2],TC:n[3]})
}
for(let map=0;map<3;map++)for(let seed=1;seed<=30;seed++){
 const base=geneticWorld(seed,map)
 for(const rain of [100,55]){
  let reference
  for(const cross of [0,10,50]){
   const m=structuredClone(base)
   intervene(m,'rain',null,rain);intervene(m,'cross',null,cross)
   for(let day=1;day<=240;day++){
    const r=advance(m)
    const {plainSensitive,markedSensitive,plainTolerant,markedTolerant,heterozygotes,alleleT,mismatch}=r
    assert.equal(r.plants,plainSensitive+markedSensitive+plainTolerant+markedTolerant)
    if(!cross)assert.equal(markedSensitive+plainTolerant,0)
    if(cross)for(const k of ['plants','alleleT','heterozygotes','hares','seeds'])assert.equal(r[k],reference[day][k])
    if(day%60===0){
     for(const a of m.flora.plants)if(a)assert.equal(a.gene,express(a.pair))
     rows.push({map,seed,rain,cross,day,plants:r.plants,plainSensitive,markedSensitive,plainTolerant,markedTolerant,heterozygotes,alleleT,mismatch})
    }
   }
   if(!cross)reference=m.history
  }
 }
}
const fs=require('fs')
fs.writeFileSync('eredita.csv',csvText(rows));fs.writeFileSync('gameti.csv',csvText(draws))
for(const rain of [100,55])for(const cross of [0,10,50]){
 const a=rows.filter(r=>r.day===240&&r.cross===cross&&r.rain===rain)
 const avg=k=>(a.reduce((s,r)=>s+r[k],0)/a.length).toFixed(4)
 console.log(rain,cross,a.length,avg('plants'),avg('alleleT'),avg('mismatch'),avg('heterozygotes'))
}
