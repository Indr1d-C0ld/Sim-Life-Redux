const {prepare,csvText}=require('../src/batch.js')
const {advance,intervene}=require('../src/modello.js')
const fs=require('node:fs'),assert=require('node:assert/strict')
const rows=[]
for(let map=0;map<3;map++)for(let seed=1;seed<=30;seed++){
 const c=prepare(seed,map),b=structuredClone(c)
 intervene(b,'imbuto')
 for(let d=30;d<=630;d++){
  if(d>30){advance(c);advance(b)}
  for(const w of [c,b]){
   const r=w.history.at(-1)
   if(d>30)assert(r.families<=w.history.at(-2).families)
   rows.push({map,seed,trial:w===c?'controllo':'imbuto',day:d,hares:r.hares,families:r.families,effective:r.effective,foxes:r.foxes})
  }
 }
}
const summary=[]
for(let [from,to] of [[30,30],[60,60],[90,90],[150,150],[31,150],[151,270],[271,390],[391,510],[511,630],[630,630]]){
 for(let trial of ['controllo','imbuto']){
  const rs=rows.filter(a=>a.trial===trial&&a.day>=from&&a.day<=to)
  const out={from,to,trial}
  for(let k of ['hares','families','effective','foxes'])out[k]=+(rs.reduce((s,a)=>s+a[k],0)/rs.length).toFixed(3)
  summary.push(out)
 }
}
console.table(summary)
fs.writeFileSync('durata.csv',csvText(summary))
fs.writeFileSync('campioni.csv',csvText(rows.filter(r=>r.day%30===0)))
