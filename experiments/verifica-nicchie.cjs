const {nicheWorld,guildWorld,advance,tune22}=require('../src/modello')
const assert=require('node:assert/strict')
for(const kind of ['ridge','coast','isles']){
 const m=nicheWorld(6,1,4,kind),base=guildWorld(6,1,4,kind),g=m.morph
 tune22(m,g.rate,g.neutral,g.cross,{...g.rules,farm:false,ditch:false,trail:false,depot:false,fence:false})
 for(let t=0;t<20;t++){advance(m);advance(base)}
 assert.deepEqual(m.animals,base.animals)
 assert.deepEqual(m.cells,base.cells)
 assert.deepEqual(m.guild.stores,base.guild.stores)
 console.log(kind,'v31 OK')
}
