const assert=require('node:assert/strict')
const {observatoryWorld,advance}=require('../src/modello.js')
console.log('scala,geografia,celle,terra,alberi0,alberi120,famiglie0,famiglie120,lepri120,volpi120,msGenerazione,msGiorno,msSerializzazione,byteJSON,msLettura')
for(const scale of [4,6,8])for(const inland of [true,false]){
 const t=performance.now(),m=observatoryWorld(3,1,scale,inland),s=performance.now()
 const w=40*scale,h=25*scale
 assert.equal(m.cells.length,w*h)
 assert(m.geo.order.every(i=>m.cells[i].sea||m.cells[m.cells[i].down].spill<m.cells[i].spill))
 for(let i=0;i<120;i++){
  const r=advance(m)
  assert(Math.abs(r.waterError)<1e-6)
  assert(m.animals.every(a=>Math.abs(a.prev%w-a.i%w)<=1&&Math.abs(Math.floor(a.prev/w)-Math.floor(a.i/w))<=1))
  assert.equal(44*scale**2+r.haresBorn-r.haresLost,r.hares)
  assert.equal(6*scale**2+r.foxesBorn-r.foxesLost,r.foxes)
 }
 const end=performance.now(),json=JSON.stringify(m),save=performance.now(),r=JSON.parse(json),read=performance.now()
 const a=m.survey.snapshots[0],b=m.survey.snapshots.at(-1),v=m.history.at(-1)
 assert.equal(m.survey.snapshots.length,5)
 assert.equal(b.data.length,w*h)
 assert.deepEqual(advance(m),advance(r))
 console.log([scale,inland?'interno':'isola',w*h,a.land,a.trees,b.trees,a.families,b.families,v.hares,v.foxes,Math.round(s-t),((end-s)/120).toFixed(2),Math.round(save-end),json.length,Math.round(read-save)].join(','))
}
