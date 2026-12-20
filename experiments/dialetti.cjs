const {voicesWorld,advance,tune22,dialect27}=require('../src/modello')
const assert=require('node:assert/strict')
console.log('seme,apprendimento,campione,previsioni,locali,esterne')
for(let seed=1;seed<=6;seed++)for(const learn of [true,false]){
 const m=voicesWorld(seed,1,4,'isles'),g=m.morph
 tune22(m,g.rate,g.neutral,g.cross,{...g.rules,associate:learn,conform:!process.argv.includes('--base')})
 for(let t=0;t<30;t++)advance(m)
 const calls=m.radio.events.filter(e=>e.context===e.intent&&e.sp===0)
 const train=calls.filter(e=>e.day<=15),test=calls.filter(e=>e.day>15)
 const local=m.culture.lands.map((_,z)=>dialect27(train,0,z)),all=Array(9).fill(0)
 for(const row of local)row.forEach((v,i)=>all[i]+=v)
 assert.equal(all.reduce((a,b)=>a+b),train.length)
 for(const fresh of [false,true]){
  const old=new Set(train.map(e=>e.id))
  let n=0,right=0,other=0
  for(const e of test){
   if(fresh&&old.has(e.id))continue
   const j=3*e.context,a=local[e.z].slice(j,j+3),b=a.map((v,i)=>all[j+i]-v)
   if([a,b].some(xs=>xs.reduce((s,v)=>s+v)<10||xs.filter(v=>v===Math.max(...xs)).length!==1))continue
   n++;right+=+(a[e.tone]===Math.max(...a));other+=+(b[e.tone]===Math.max(...b))
  }
  console.log([seed,+learn,fresh?'nuovi':'tutti',n,right,other].join(','))
 }
}
