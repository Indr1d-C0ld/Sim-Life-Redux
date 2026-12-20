const {strataWorld,pulse37,advance,tune22}=require('../src/modello'),assert=require('node:assert/strict')
console.log('seme,scenario,vivi,vittime,specie_estinte,linee_perdute,fossili,fossili_evento,strati_erosi')
for(let seed=1;seed<=6;seed++){
 const base=strataWorld(seed,1,4)
 while(base.t<20)advance(base)
 for(const mode of ['controllo','80','senza_erosione','senza_deposito','100']){
  const m=structuredClone(base),g=m.morph,s=m.strata
  if(mode.startsWith('senza'))tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[mode==='senza_erosione'?'erosion37':'deposit37']:false})
  if(mode!=='controllo')pulse37(m,mode==='100'?100:80)
  while(m.t<60)advance(m)
  const e=s.events[0],visible=s.bones.filter(f=>f.mature&&!f.lost),victims=visible.filter(f=>f.cause==='catastrofe')
  assert.equal(visible.length,s.history.at(-1).visible)
  assert.equal(new Set(s.bones.map(f=>f.id)).size,s.bones.length)
  for(const f of s.bones){
   assert.equal(m.book[f.id].end,f.day)
   assert(f.buried>=f.day&&(!f.mature||f.mature>=f.buried+10))
   assert(s.layers[f.layer].items.includes(f.n))
   assert.equal(s.layers[f.layer].lost,f.lost)
  }
  if(e)assert.equal(e.dead,Object.values(m.book).filter(r=>r.cause==='catastrofe').length)
  if(mode==='100')assert(e.after.every(x=>!x))
  if(mode==='senza_deposito')assert.equal(victims.length,0)
  console.log([seed,mode,m.animals.length,e?.dead||0,e?.extinct.length||0,e?.lost||0,visible.length,victims.length,s.history.reduce((a,d)=>a+d.eroded,0)].join(','))
 }
}
