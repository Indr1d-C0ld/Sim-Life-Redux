const {divergenceWorld,trial40,advance,rangeWorld}=require('../src/modello'),assert=require('node:assert/strict')
const m=divergenceWorld(9,1,4,'isles'),[a,b]=m.animals,g=m.morph.rules,x=m.book[a.id],y=m.book[b.id]
x.mark40=['0'.repeat(15),'0'.repeat(15)]
y.mark40=['1'.repeat(15),'1'.repeat(15)]
g.barrier40=100
assert.equal(trial40(m,a,b).result,'barriera')
g.barrier40=0
assert.equal(trial40(m,a,b).result,'compatibili')
x.load40=1;g.sterility40=100
assert.equal(trial40(m,a,b).result,'ipofertilità')
g.sterility40=0
assert.equal(trial40(m,a,b).result,'compatibili')
const w=divergenceWorld(9,1,4,'isles'),ref=rangeWorld(9,1,4,'isles')
Object.assign(w.morph.rules,{barrier40:0,sterility40:0})
for(let t=0;t<60;t++){
 advance(w);advance(ref)
 assert.deepEqual(w.animals,ref.animals)
}
assert.equal(w.range.mix.length,2)
assert.equal(w.divergence.splits.length,0)
console.log('OK · soglie e identità del ramo neutro con la v39')
