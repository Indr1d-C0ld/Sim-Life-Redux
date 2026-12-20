const {treeWorld,museumWorld,rename42,common42,advance,newick42,branch42,pulse37,tune22}=require('../src/modello'),assert=require('node:assert/strict')
console.log('seme,barriera,giorno,id,genitore,nome,famiglia,divergenza,vivi,picco,fine,incroci')
for(const seed of [9,3,6])for(const strength of [0,250]){
 const m=treeWorld(seed,1,4,'isles',0,64),w=museumWorld(seed,1,4,'isles',0,64)
 for(const x of [m,w]){
  const g=x.morph;tune22(x,g.rate,g.neutral,g.cross,{...g.rules,barrier40:strength,sterility40:100})
 }
 while(m.t<60){
  advance(m);advance(w)
  assert.deepEqual(m.animals,w.animals)
  const {nodes}=m.tree
  assert.equal(nodes.reduce((n,x)=>n+x.n,0),m.animals.length)
  for(const a of m.animals)assert.equal(nodes[branch42(m,a.sp,m.book[a.id].origin39)].sp,a.sp)
  if(!strength)assert.equal(nodes.length,2)
  if(m.t===18&&strength&&seed===9){
   assert.equal(nodes[2].day,18)
   assert.throws(()=>rename42(m,2,'Lepre'))
   assert.throws(()=>rename42(m,2,'<bad>'))
   rename42(m,2,"Lepre d'Aurora")
   assert(newick42(m).includes("d''Aurora"))
   assert.equal(common42(nodes,0,2).id,0)
   assert.equal(common42(nodes,1,2),null)
  }
 }
 for(const n of m.tree.nodes){
  if(n.parent!==null)assert(n.parent<n.id&&n.day>=m.tree.nodes[n.parent].day+0)
  console.log([seed,strength,n.day,n.id,n.parent,n.binomial,n.family,n.gap.toFixed(4),n.n,n.peak,n.end,n.flow].join(','))
 }
 const archive=JSON.stringify(m.tree.names)
 pulse37(m,100);advance(m)
 assert(m.tree.nodes.every(n=>n.end&&n.n===0))
 assert.equal(JSON.stringify(m.tree.names),archive)
}
