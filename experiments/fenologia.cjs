const {phenologyWorld,openValleys,advance}=require('../src/modello.js')
const assert=require('node:assert/strict')
console.log('mappa,seme,contrasto,precociOvest,precociEst,calendario,giorniComuniOriginiPure,semiIbridi,germinatiIbridi,piante,semiTotali,coppieVicineGiorno')
for(let seed=1;seed<=10;seed++)for(let map=0;map<3;map++)for(const contrast of [true,false]){
 const m=phenologyWorld(seed,map,contrast)
 while(m.t<359)advance(m)
 const r=m.history.at(-1),s=m.split
 assert.equal(s.crossed+s.moved+s.hybridSeeds,0)
 const c=openValleys(m)
 for(const w of [m,c]){
  let common=0,local=0,initial=w.flora.deposited
  for(let i=0;i<120;i++){
   const h=advance(w)
   local+=h.localPairs
   if(h.bloomW&&h.bloomE)common++
   for(const a of w.flora.plants)if(a?.bloom){
    const t=w.pheno.sync?16:a.onset
    assert(w.t%120>=t&&w.t%120<t+32)
   }
  }
  for(const a of w.split.tree)if(a.mother!==null){
   const parents=[a.mother,a.father].map(i=>w.split.tree[i].onset)
   assert(parents.includes(a.onset))
   if(!w.pheno.sync||a.day<360)assert.equal(...parents)
  }
  console.log([map,seed,+contrast,r.earlyW,r.earlyE,w.pheno.sync?'comune':'ereditato',common,w.split.hybridSeeds,w.split.hybridBorn,w.history.at(-1).plants,w.flora.deposited-initial,local].join(','))
 }
}
