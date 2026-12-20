const fs=require('fs'),assert=require('assert/strict')
const {trials,trial,prepare,summarize,csvText}=require('../src/batch.js')
function verify(w,r,name){
 assert.equal(w.animals.length,Object.values(w.book).filter(a=>a.end===null).length)
 assert(w.animals.every(a=>w.book[a.id].end===null && w.book[a.root].parent===null && (!a.gen || w.book[w.book[a.id].parent].root===a.root)))
 assert(r.effective<=r.families && r.families<=r.hares)
 assert.equal(new Set(w.animals.map(a=>a.i)).size,w.animals.length)
 assert(w.animals.every(a=>!w.cells[a.i].water&&a.en>0&&a.gene>=0&&a.gene<=1))
 assert.equal(r.hares,44+r.haresBorn-r.haresLost-Object.values(w.book).filter(a=>a.cause==="collo di bottiglia").length)
 if(name!='senza_volpi')assert.equal(r.foxes,6+r.foxesBorn-r.foxesLost)
}
let all=[],full=[]
for(let map=0;map<3;map++){
let results=[]
for(let s=1;s<=30;s++){
 const m=prepare(s,map)
 for(const name in trials)results.push(trial(m,name,verify))
}
let effects=Object.keys(trials).map(name=>summarize(results,name))
all.push(...results);full.push(...effects.map(r=>({map,...r})))
}
fs.writeFileSync('repliche.csv',csvText(all))
fs.writeFileSync('sintesi.csv',csvText(full));console.table(full)
