const {herbWorld,advance,tune22}=require('../src/modello'),assert=require('node:assert/strict')
console.log('seme,ambiente,scenario,giorno,erbacee,legnose,rami,visite,semi_da_bombi,germogli,incroci,mutanti,alberi_da_uccelli')
for(const [seed,kind] of [[6,'ridge'],[3,'coast'],[9,'isles']]){
 for(const [mode,opts] of Object.entries({base:{},senza_bombi:{bees43:0},senza_preferenza:{match43:false},senza_mutazione:{mutation43:0}})){
  const w=herbWorld(seed,1,4,kind),h=w.herb,g=w.morph
  tune22(w,g.rate,g.neutral,g.cross,{...g.rules,...opts})
  while(w.t<(seed===6&&mode==='base'?150:60)){
   advance(w)
   const d=h.history.at(-1)
   assert.equal(d.alive,h.nodes.reduce((a,n)=>a+n.n,0))
   assert.equal(d.alive,w.flora.plants.filter(Boolean).length+w.forest.wood.filter(Boolean).length)
   if(w.t===60||w.t===150){
    for(const n of h.nodes)assert(n.parent===null||n.parent<n.id)
    const born=h.records.filter(r=>r?.mom)
    for(const r of born){
     assert(r.mom<r.id&&r.dad<r.id)
     for(let k=0;k<6;k++)if(r.mut!==k)assert(r.dna[k]===h.records[r.mom].dna[k]||r.dad&&r.dna[k]===h.records[r.dad].dna[k])
    }
    const mutants=born.filter(r=>r.mut>=0).length,birds=born.filter(r=>r.via==='uccello').length
    if(mode==='senza_mutazione')assert.equal(mutants,0)
    if(mode==='senza_bombi')assert.equal(h.visits+h.carried,0)
    if(w.t===150)assert(birds>0)
    console.log([seed,kind,mode,w.t,d.alive-d.trees,d.trees,h.nodes.length,h.visits,h.carried,born.length,h.history.reduce((a,d)=>a+d.hybrids,0),mutants,birds].join(','))
   }
  }
 }
}
