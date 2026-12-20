'use strict';
let W,H,N,vicini
const clip=(x,a=0,b=1)=>Math.min(b,Math.max(a,x));
function hash(x){x=Math.imul(x^(x>>>16),0x7feb352d);x=Math.imul(x^(x>>>15),0x846ca68b);return (x^(x>>>16))>>>0}
function rnd(m){m.s=(m.s+0x9e3779b9)>>>0;return hash(m.s)/4294967296}
const grids=new Map()
function setGrid(scale=1){
 if(![1,2,4,6,8,10,12].includes(scale))throw Error('Dimensione non valida')
 W=40*scale;H=25*scale;N=W*H
 if(!grids.has(scale)){
  const steps=[-W-1,-W,1-W,-1,1,W-1,W,W+1]
  grids.set(scale,Array.from({length:N},(_,i)=>steps.map(v=>i+v).filter(j=>j>=0&&j<N&&Math.abs(i%W-j%W)<=1)))
 }
 vicini=grids.get(scale)
}
setGrid()
function initSoil(m){
 m.config.decay=100
 m.soil={active:false,initial:0,added:0,exported:0,recycled:0,carcasses:0}
}
function startSoil(m){
 if(m.soil.active)return
 m.soil.active=true
 for(const c of m.cells){
  c.mineral=c.water?0:.32
  c.litter=c.water?0:c.tree?.85:.22
  c.humus=c.water?0:.58
  m.soil.initial+=c.food+c.mineral+c.litter+c.humus
 }
}
function cycle(m,c,warmth){
 const rate=m.config.decay*.01*warmth*(.15+.85*c.moist)
 const rot=c.litter*.16*rate,release=c.humus*.034*rate
 c.litter-=rot;c.humus+=rot*.48-release
 c.mineral+=release+rot*.52;m.soil.recycled+=release+rot*.52
}
function pasture(m,c,desired){
 if(!m.soil.active){c.food=desired;return}
 const change=Math.min(c.mineral,desired-c.food)
 if(change>0)c.mineral-=change
 else c.litter-=change
 c.food+=change
}
function digest(m,c,a,amount){
 if(!m.soil.active)return
 const stored=amount*.16
 a.reserve=(a.reserve||0)+stored
 c.litter+=amount-stored
}
function soilStats(m){
 const s=m.soil
 if(!s.active)return {mineral:null,litter:null,humus:null,reserve:null,recycled:null,carcasses:null,balance:null}
 let mineral=0,litter=0,humus=0,food=0,reserve=0
 for(const c of m.cells){mineral+=c.mineral;litter+=c.litter;humus+=c.humus;food+=c.food}
 for(const a of m.animals)reserve+=a.reserve||0
 const balance=mineral+litter+humus+food+reserve-s.initial-s.added+s.exported
 return {mineral,litter,humus,reserve,recycled:s.recycled,carcasses:s.carcasses,balance}
}
// Un aplotipo è un intero 0..3. Bit alto T (tolleranza), bit basso C (macchie).
const hapNames=['tc','tC','Tc','TC']
function initMendel(m){
 m.config.cross=50
 m.diploid=false
}
function express(pair){return ((pair[0]|pair[1])&2)?.8:.2}
function gamete(pair,cross,mutation,h){
 const index=hash(h^0x2ad12)&1
 const other=index^Number(hash(h^0x6f311)/4294967296<cross/100)
 let g=(pair[index]&2)|(pair[other]&1)
 if(mutation){
  if(hash(h^0x75314)/4294967296<mutation/100)g^=2
  if(hash(h^0xbb731)/4294967296<mutation/100)g^=1
 }
 return g
}
function genetics(m){
 const counts=[0,0,0,0]
 let n=0,hidden=0,alleles=0
 if(m.diploid)for(const a of m.flora.plants){
  if(!a)continue
  const [x,y]=a.pair
  counts[x|y]++;n++
  if((x^y)&2)hidden++
  alleles+=(x>>1)+(y>>1)
 }
 return {plainSensitive:counts[0],markedSensitive:counts[1],plainTolerant:counts[2],markedTolerant:counts[3],heterozygotes:hidden,alleleT:n?alleles/(2*n):null,mismatch:n?(counts[1]+counts[2])/n:null}
}
function sowGenotype(m,i,pair){
 if(!m.diploid)return false
 if(!sow(m,i,express(pair)))return false
 m.flora.plants[i].pair=pair.slice()
 if(m.split)m.split.tree[m.flora.plants[i].node].pair=pair.slice()
 return true
}
function geneticWorld(seed=1789,map=0,phase=0){
 const m=newWorld(seed,map)
 m.diploid=true;m.config.mutation=0
 for(let i=0;i<N;i++)if(hash(seed^Math.imul(i+1,0x7613af93))%5===0)sowGenotype(m,i,phase?[2,1]:[3,0])
 record(m)
 return m
}
const east=i=>Number(i%W>=20)
const dosage=a=>(a.pair[0]>>1)+(a.pair[1]>>1)
function linkPlant(m,a,i,mother=null,father=null){
 const tree=m.split.tree
 a.node=tree.length
 tree.push({reward:a.reward,duration:a.duration,onset:a.onset,id:a.node,mother,father,cell:i,day:m.t,ancestry:a.ancestry,gen:a.gen,pair:a.pair})
}
function splitWorld(seed=1789,map=1,west=55){
 const m=geneticWorld(seed,map)
 m.split={tree:[],closed:true,filter:false,west,attempts:0,blocked:0,hybridSeeds:0,hybridBorn:0,crossed:0,moved:0}
 for(let i=0;i<N;i++)if(m.flora.plants[i]){m.flora.plants[i].ancestry=east(i);linkPlant(m,m.flora.plants[i],i)}
 record(m)
 return m
}
function nestWorld(seed=3,map=1,radius=9){
 const m=nectarWorld(seed,map)
 const sites=[]
 for(const anchor of [409,539,430]){
  const i=m.cells.map((c,i)=>i).filter(i=>!m.cells[i].water&&!sites.some(s=>distance(i,s.i)<7))
   .sort((a,b)=>distance(a,anchor)-distance(b,anchor)||a-b)[0]
  sites.push({i,store:180,income:0,spent:0,trips:0,rangeSum:0,visits:0,ruined:false})
 }
 m.hives={sites,radius,winter:1,exclusive:false}
 m.flight.bees=[];m.nectar.next=0
 setBees(m,18)
 record(m)
 return m
}
function nestWorker(m,b,home){
 b.home=home;b.i=b.prev=m.hives.sites[home].i;b.trail=[b.i];b.cargo=0;b.returning=false
 delete b.energy
 return b
}
function nestingStats(m){
 const stats={activeNests:null,nestReserve:null,freight:null,meanTrip:null}
 if(!m.hives)return stats
 const sites=m.hives.sites,bees=m.flight.bees
 stats.activeNests=new Set(bees.map(b=>b.home)).size
 stats.nestReserve=sites.reduce((s,n)=>s+n.store,0)
 stats.freight=bees.reduce((s,b)=>s+b.cargo,0)
 const visits=sites.reduce((s,n)=>s+n.visits,0)
 stats.meanTrip=visits?sites.reduce((s,n)=>s+n.rangeSum,0)/visits:null
 sites.forEach((s,j)=>{
  stats['reserve'+j]=s.store
  stats['workers'+j]=bees.filter(b=>b.home===j).length
 })
 return stats
}
function withinTerritory(m,home,j){
 const {sites,radius,exclusive}=m.hives,d=distance(sites[home].i,j)
 return d<=radius&&(!exclusive||!sites.some((s,k)=>!s.ruined&&k!==home&&(distance(s.i,j)<d||distance(s.i,j)===d&&k<home)))
}
function dock(m,b){
 const s=m.hives.sites[b.home]
 if(b.i!==s.i)return
 if(b.cargo){s.income+=b.cargo;s.store+=b.cargo;s.trips++}
 b.cargo=0;b.returning=false;b.load=null
}
function settleNests(m,key){
 const day=m.t%120,flight=m.flight,young=[]
 m.hives.sites.forEach((s,j)=>{
  const team=flight.bees.filter(b=>b.home===j)
  if(!team.length)return
  if(day<65)for(const b of team)dock(m,b)
  const due=day>=65?m.hives.winter:day%3===0?team.length:0
  const cost=Math.min(s.store,due)
  s.store-=cost;s.spent+=cost
  if(cost<due){
   flight.bees=flight.bees.filter(b=>b.home!==j);m.nectar.dead+=team.length
   return
  }
  if(day!==119)return
  const count=Math.min(8,Math.floor(s.store/24))
  s.spent+=count*24;s.store-=count*24
  for(let k=0;k<count;k++){
   const h=hash(key^Math.imul(j*8+k+1,99321))
   const parent=team[h%team.length]
   const bias=clip(parent.bias+(hash(h^331)%10===0?(hash(h^775)&1?1:-1):0),-2,2)
   young.push(nestWorker(m,{id:++m.nectar.next,bias,load:null,visits:0},j))
  }
 })
 if(day===119){flight.bees=young;m.nectar.born+=young.length}
}
function nectarWorld(seed=3,map=1){
 const m=evolvingWorld(seed,map)
 m.split.closed=false;m.pheno.selection=false
 m.nectar={supply:100,local:35,empty:false,produced:0,taken:0,lost:0,emptyVisits:0,dead:0,born:0,next:16}
 for(const a of m.flora.plants)if(a){
  const node=m.split.tree[a.node]
  node.reward=a.reward=rewardAt(m,node.cell)
  a.stock=0
 }
 for(const b of m.flight.bees)b.energy=42
 record(m)
 return m
}
function rewardAt(m,i){return 1+hash(m.seed^Math.imul(i+1,0x325193))%4}
function inheritReward(m,a,b,h){
 if(!m.nectar)return {}
 const k=hash(h^12771),base=(k&1)?a.reward:b.reward
 return {reward:clip(base+(hash(k^844)%10===0?(hash(k^33)&1?1:-1):0),1,4)}
}
function nectarStats(m){
 const z=m.nectar,bees=m.flight.bees
 let stock=0,total=0,n=0
 if(z)for(const a of m.flora.plants)if(a){stock+=a.stock;total+=a.reward;n++}
 return {nectar:z?stock:null,production:z?.produced??null,harvest:z?.taken??null,
  spoiled:z?.lost??null,meanReward:n?total/n:null,emptyVisits:z?.emptyVisits??null,
  beeEnergy:z&&!m.hives&&bees.length?bees.reduce((s,b)=>s+b.energy,0)/bees.length:null,
  beeDeaths:z?.dead??null,beeBirths:z?.born??null}
}
function secrete(m,a){
 const z=m.nectar
 if(!a.bloom){z.lost+=a.stock;a.stock=0;return}
 const amount=Math.min(12-a.stock,Math.floor((a.reward*z.supply+hash(m.seed^Math.imul(a.node+1,78343)^Math.imul(m.t,31391))%100)/100))
 a.stock+=amount;z.produced+=amount
 a.health=clip(a.health-.002*amount)
}
function settleBees(m,key){
 const z=m.nectar,day=m.t%120,bees=m.flight.bees
 if(day<65){
  m.flight.bees=bees.filter(b=>{
   b.energy-=b.prev===b.i?1:2
   if(b.energy>0)return true
   z.dead++;return false
  })
 }else if(day===65){
  const young=[]
  for(const b of bees){
   const count=Math.floor(b.energy/42)
   for(let j=0;j<count;j++){
    const k=hash(key^Math.imul(b.id,0x479f11)^j)
    const bias=clip(b.bias+(k%10===0?(hash(k)&1?1:-1):0),-2,2)
    young.push({k,bias,i:b.i})
   }
  }
  young.sort((a,b)=>a.k-b.k)
  m.flight.bees=young.slice(0,24).map(({i,bias})=>({id:++z.next,i,prev:i,trail:[i],load:null,bias,energy:42,visits:0}))
  z.born+=m.flight.bees.length
 }
}
function founderTime(m,i){
 const h=hash(m.seed^Math.imul(i+1,0x281bd453))
 return {onset:h%37,duration:14+hash(h^721)%15}
}
function startDay(m,a){
 return m.pheno.sync?32-Math.floor((a.duration??32)/2):a.onset
}
function inheritTime(m,a,b,h){
 if(!m.pheno)return {}
 if(!m.pheno.variable)return {onset:((hash(h^0x525331)&1)?a:b).onset}
 function draw(key,lo,hi,salt){
  const k=hash(h^salt),parent=(k&1)?a:b
  const delta=hash(k^823)%100<m.pheno.drift?(hash(k^119)%4+1)*(hash(k^453)&1?1:-1):0
  return clip(parent[key]+delta,lo,hi)
 }
 return {onset:draw('onset',0,36,931),duration:draw('duration',14,28,1931)}
}
function evolvingWorld(seed=3,map=1,contrast=true,drift=12){
 const m=phenologyWorld(seed,map,contrast)
 Object.assign(m.pheno,{variable:true,drift,preference:true})
 m.flora.plants.forEach((a,i)=>{
  if(!a)return
  const traits=founderTime(m,i)
  Object.assign(a,traits);Object.assign(m.split.tree[a.node],traits)
  a.bloom=inBloom(m,a)
 })
 setBees(m,16)
 record(m)
 return m
}
function beeGeneration(m,key){
 const bees=m.flight.bees
 const weights=bees.map(b=>1+b.visits),total=weights.reduce((a,b)=>a+b,0)
 const parents=bees.map(b=>b.bias)
 for(const b of bees){
  const h=hash(key^Math.imul(b.id,0x239327)),k=hash(h^15)
  let pick=h%total,j=0
  while(pick>=weights[j])pick-=weights[j++]
  b.bias=clip(parents[j]+(k%10===0?(hash(k)&1?1:-1):0),-2,2)
  b.visits=0;b.load=null
 }
}
function calendar(m,i){return hash(m.seed^Math.imul(i+1,0x281bd453))&1?32:0}
function inBloom(m,a){
 const day=m.t%120,start=startDay(m,a)
 return day>=start&&day<start+(a.duration??32)
}
function phenologyWorld(seed=3,map=1,contrast=true){
 const m=splitWorld(seed,map,100)
 m.pheno={sync:false,selection:true,contrast}
 for(const a of m.flora.plants)if(a){
  const node=m.split.tree[a.node]
  node.onset=a.onset=calendar(m,node.cell)
  a.bloom=inBloom(m,a)
 }
 record(m)
 return m
}
function phenologyStats(m){
 let localPairs=0,days=0
 const sums=[0,0]
 const n=[0,0],early=[0,0],open=[0,0]
 if(m.pheno)m.flora.plants.forEach((a,i)=>{
  if(!a)return
  const side=east(i)
  n[side]++;sums[side]+=a.onset;days+=a.duration??32;if(a.onset<16)early[side]++
  if(a.bloom&&Number.isInteger(a.ancestry))open[a.ancestry]++
  if(a.bloom&&a.ancestry===0)for(const j of vicini[i]){
   const b=m.flora.plants[j]
   if(b?.bloom&&b.ancestry===1)localPairs++
  }
 })
 const bees=m.flight.bees
 return {startW:n[0]?sums[0]/n[0]:null,startE:n[1]?sums[1]/n[1]:null,
  meanDuration:n[0]+n[1]?days/(n[0]+n[1]):null,
  beeBias:m.pheno?.variable&&bees.length?bees.reduce((s,b)=>s+b.bias,0)/bees.length:null,
  localPairs:m.pheno?localPairs:null,earlyW:n[0]?early[0]/n[0]:null,earlyE:n[1]?early[1]/n[1]:null,
  bloomW:m.pheno?open[0]:null,bloomE:m.pheno?open[1]:null}
}
function openValleys(m){
 intervene(m,'closed',null,false)
 intervene(m,'selection',null,false)
 const control=structuredClone(m)
 intervene(control,'sync',null,true)
 return control
}
function splitStats(m){
 const s=m.split
 const out={westPlants:null,eastPlants:null,westT:null,eastT:null,gap:null,incompatible:null,mixed:null,attempts:null,blocked:null,hybridSeeds:null,hybridBorn:null,crossed:null,moved:null,closed:null,filter:null}
 if(!s)return out
 const bins=[[0,0,0],[0,0,0]]
 let mixed=0
 m.flora.plants.forEach((a,i)=>{
  if(!a)return
  bins[east(i)][dosage(a)]++
  if(a.ancestry>0&&a.ancestry<1)mixed++
 })
 const [w,e]=bins.map(b=>b[0]+b[1]+b[2])
 const [westT,eastT]=bins.map((b,k)=>[w,e][k]?(b[1]+2*b[2])/(2*[w,e][k]):null)
 const {attempts,blocked,hybridSeeds,hybridBorn,crossed,moved,closed,filter}=s
 return {westPlants:w,eastPlants:e,westT,eastT,gap:w&&e?Math.abs(westT-eastT):null,
 incompatible:w&&e?(bins[0][0]*bins[1][2]+bins[0][2]*bins[1][0])/(w*e):null,
 mixed,attempts,blocked,hybridSeeds,hybridBorn,crossed,moved,closed:+closed,filter:+filter}
}
const regions=['Mare','Fiume','Nevaio','Roccia','Palude','Deserto','Foresta','Prateria']
const islands=['Brina','Selce','Ambra','Mirto','Corallo','Ossidiana','Luna','Zefiro']
// Unità spaziali riferite alla carta 160 × 100. Le coste si campionano alla risoluzione scelta.
function archTerrain(seed,map){
 const random={s:hash(seed^Math.imul(map+1,0x9fe154d3))},rand=()=>rnd(random)
 const count=3+Math.floor(rand()*6),factor=W/160
 const heights=new Uint16Array(N),blocked=new Uint8Array(N)
 const groups=[]
 for(let j=0;j<count;j++){
  for(let trial=0;trial<1000;trial++){
   const radius=(j===0?19+rand()*10:8+rand()**1.5*14)*Math.max(.58,1-trial/300)
   const rx=Math.max(9,radius*(1+rand()*.45)),ry=Math.max(6,radius*(.5+rand()*.5))
   const cx=8+144*rand(),cy=7+86*rand(),theta=rand()*Math.PI,cos=Math.cos(theta),sin=Math.sin(theta)
   const phase=rand()*6.28,twist=rand()*.65-.325,peak=350+rand()*3100
   const extent=rx*1.6*factor,cells=[],alt=[]
   let bad=false
   outer:for(let y=Math.max(0,Math.floor(cy*factor-extent));y<Math.min(H,cy*factor+extent);y++)
    for(let x=Math.max(0,Math.floor(cx*factor-extent));x<Math.min(W,cx*factor+extent);x++){
     const dx=x/factor-cx,dy=y/factor-cy,u=(dx*cos+dy*sin)/rx
     const v=(dy*cos-dx*sin)/ry+twist*Math.sin(3*u)
     const r=Math.hypot(u,v)
     if(r>1.5)continue
     const t=Math.atan2(v,u),i=y*W+x
     const coast=1+.22*Math.sin(3*t+phase)+.12*Math.sin(5*t-phase)+.08*Math.sin(9*t+2*phase)+.05*Math.cos(17*t+phase)
     if(r>=coast)continue
     if(blocked[i]||x<2||y<2||x>=W-2||y>=H-2){bad=true;break outer}
     cells.push(i)
     alt.push(Math.max(1,Math.round((1-r/coast)**.78*peak*(.91+.22*Math.cos(6*u+phase)+.18*Math.sin(v*9)))))
    }
   if(bad||cells.length<110*factor*factor)continue
   const center=Math.round(cx*factor)+W*Math.round(cy*factor)
   const remaining=new Set(cells),group=[center]
   remaining.delete(center)
   for(const i of group)for(const k of vicini[i])if(remaining.delete(k))group.push(k)
   if(group.length<110*factor*factor)continue
   cells.forEach((i,k)=>{if(!remaining.has(i))heights[i]=alt[k]})
   for(const i of group)for(const k of vicini[i])for(const h of vicini[k])blocked[h]=1
   groups.push(group)
   break
  }
 }
 if(groups.length<3)return archTerrain(hash(seed+1),map)
 return {groups,heights}
}
function archipelagoWorld(seed=3,map=1,scale=4,classic=false){
 const m=observatoryWorld(seed,map,scale,classic?'arch':'wild')
 const a=m.arch={flow:0,selection:65,log:[],pops:[]}
 const founder=Array.from({length:32},(_,i)=>hash(seed+i)&65535)
 founder.push(...founder.map(g=>g^65535))
 let groups=m.geo.groups
 if(classic){
  groups=[[],[],[],[]]
  m.cells.forEach((c,i)=>{if(!c.water)groups[+(i%W/W>=.5)+2*((i/W|0)/H>=.5)].push(i)})
 }else{
  delete m.geo.groups
  a.spec={mutation:12,choice:85}
 }
 for(let group of groups){
  group=group.filter(i=>!m.cells[i].water)
  const temp=group.reduce((v,i)=>v+m.cells[i].baseTemp,0)/group.length
  group.sort((i,j)=>hash(i^seed)-hash(j^seed))
  const pop={temp,sites:group.slice(0,64),genes:founder.slice()}
  if(!classic){
   pop.area=group.length
   pop.calls=Array(64).fill(12*32+12)
  }
  a.pops.push(pop)
 }
 archiveGenes(a,0,0)
 return m
}
// Due alleli quantitativi, ognuno tra 0 e 24. Segnale espresso dalla loro media.
function callValue(g){return ((g&31)+(g>>5))/2}
function matchSignals(x,y,choice){return Math.exp(-.5*((x-y)*choice/135)**2)}
// Collega le popolazioni che possono ancora scambiarsi geni anche attraverso un ponte.
function lineages(r){
 const labels=r.rows.map((v,j)=>j)
 for(const p of r.pairs)if(p.streak<5){
  const from=labels[p.k],to=labels[p.j]
  if(from!==to)labels.forEach((v,j)=>{if(v===from)labels[j]=to})
 }
 return [...new Set(labels)].map(v=>labels.flatMap((x,j)=>v===x?[j]:[]))
}
function barriers(a,rows){
 const bins=a.pops.map((p,j)=>{
  const counts=new Map()
  for(const g of p.calls){const x=callValue(g);counts.set(x,(counts.get(x)||0)+1)}
  rows[j].signal=p.calls.reduce((s,g)=>s+callValue(g)/64,0)
  return counts
 })
 const compat=(j,k)=>{
  let sum=0
  for(const [x,n] of bins[j])for(const [y,m] of bins[k])sum+=n*m*matchSignals(x,y,a.spec.choice)
  return j===k?(sum-64)/(64*63):sum/4096
 }
 rows.forEach((v,j)=>v.within=compat(j,j))
 const pairs=[]
 for(let j=0;j<rows.length;j++)for(let k=j+1;k<rows.length;k++){
  const value=compat(j,k),previous=a.log.at(-1)?.pairs[pairs.length]
  const streak=value<.05&&Math.min(rows[j].within,rows[k].within)>.65?(previous?.streak||0)+1:0
  pairs.push({j,k,value,streak})
 }
 return pairs
}
function breedSignals(a,seed,day,heat){
 const random={s:hash(seed^Math.imul(day,0x732fcd))},rand=()=>rnd(random)
 const pools=a.pops.map(p=>{
  const bias=clip((11-p.temp-heat)/5,-1,1)*a.selection/100
  const optimum=clip(12+1.6*(p.temp+heat-10),0,24)
  let sum=0
  const weights=p.genes.map((g,i)=>sum+=(1+bias*(wingCopies(g)-1))*Math.exp(-a.selection/100*((callValue(p.calls[i])-optimum)/4)**2))
  return {sum,weights}
 })
 function pick(j,exclude=-1){
  const {sum,weights}=pools[j],before=weights[exclude-1]||0
  let t=rand()*(sum-(exclude<0?0:weights[exclude]-before))
  if(t>=before&&exclude>=0)t+=weights[exclude]-before
  let l=0,h=63
  while(l<h){const mid=(l+h)>>1;if(weights[mid]<=t)l=mid+1;else h=mid}
  return l
 }
 let attempts=0,crosses=0,mutations=0,retries=0
 function allele(p,i){
  const g=p.calls[i],v=rand()<.5?g&31:g>>5
  const next=clip(v+(rand()<a.spec.mutation/100?(rand()<.5?-1:1):0),0,24)
  if(next!==v)mutations++
  return next
 }
 function hap(p,i){
  const g=p.genes[i],mask=Math.floor(rand()*256)
  return (g&mask)|((g>>8)&~mask)
 }
 const next=a.pops.map((p,j)=>{
  const genes=[],calls=[]
  for(let b=0;b<64;b++){
   const x=pick(j),other=rand()<a.flow/100
   let k=other?(j+1+Math.floor(rand()*(a.pops.length-1)))%a.pops.length:j
   if(other)attempts++
   let y=pick(k,k===j?x:-1)
   const weight=()=>matchSignals(callValue(p.calls[x]),callValue(a.pops[k].calls[y]),a.spec.choice)
   if(rand()>=weight()){
    // Un incontro respinto è seguito da una scelta locale condizionata alla compatibilità.
    k=j;retries++
    const {weights}=pools[j]
    let total=0
    const sums=[]
    for(y=0;y<64;y++)sums.push(total+=y===x?0:weight()*(weights[y]-(weights[y-1]||0)))
    const target=rand()*total
    y=sums.findIndex(v=>v>target)
   }
   if(k!==j)crosses++
   genes.push(hap(p,x)|(hap(a.pops[k],y)<<8))
   calls.push(allele(p,x)|(allele(a.pops[k],y)<<5))
  }
  return {genes,calls}
 })
 next.forEach((v,j)=>Object.assign(a.pops[j],v))
 archiveGenes(a,day,crosses,heat,{attempts,mutations,retries})
}
function wingCopies(g){return (g&1)+((g>>8)&1)}
function archiveGenes(a,day,crosses,heat=0,stats={attempts:0,mutations:0,retries:0}){
 const rows=a.pops.map(p=>{
  const freq=Array(8).fill(0)
  let het=0
  for(const g of p.genes)for(let k=0;k<8;k++){
   const n=wingCopies(g>>k)
   freq[k]+=n/128
   if(k&&n===1)het++
  }
  return {freq,het:het/448,temp:p.temp+heat}
 })
 // Rapporto delle somme sui sette marcatori neutri con isole di uguale numerosità.
 let total=0,within=0
 for(let k=1;k<8;k++){
  const mean=rows.reduce((s,r)=>s+r.freq[k]/rows.length,0)
  total+=mean*(1-mean)
  for(const r of rows)within+=r.freq[k]*(1-r.freq[k])/rows.length
 }
 const extra=a.spec?{...a.spec,...stats,pairs:barriers(a,rows)}:{}
 a.log.push({...extra,day,rows,fst:total?1-within/total:null,crosses,flow:a.flow,selection:a.selection})
}
function islandGeneration(a,seed,day,heat){
 if(a.spec)return breedSignals(a,seed,day,heat)
 const random={s:hash(seed^Math.imul(day,0x732fcd))}
 const pools=a.pops.map(p=>{
  let sum=0
  const bias=clip((11-p.temp-heat)/5,-1,1)*a.selection/100
  const weights=p.genes.map(g=>sum+=1+bias*(wingCopies(g)-1))
  return {sum,weights}
 })
 function pick(j,u,exclude=-1){
  const {sum,weights}=pools[j],before=weights[exclude-1]||0
  const skip=exclude<0?0:weights[exclude]-before
  let target=u*(sum-skip)
  if(target>=before)target+=skip
  let l=0,h=63
  while(l<h){const mid=(l+h)>>1;if(weights[mid]<=target)l=mid+1;else h=mid}
  return l
 }
 function hap(j,i){
  const g=a.pops[j].genes[i],mask=Math.floor(rnd(random)*256)
  return (g&mask)|((g>>8)&~mask)
 }
 let crosses=0
 const next=a.pops.map((p,j)=>p.genes.map(()=>{
  const other=rnd(random)<a.flow/100,offset=1+Math.floor(3*rnd(random))
  const k=other?(j+offset)%4:j
  if(other)crosses++
  const x=pick(j,rnd(random)),y=pick(k,rnd(random),other?-1:x)
  return hap(j,x)|(hap(k,y)<<8)
 }))
 next.forEach((genes,j)=>a.pops[j].genes=genes)
 archiveGenes(a,day,crosses,heat)
}
// Auree: linee clonali. Ogni nodo rappresenta una mutazione trasmessa alla prole.
const radNames=['Sorgente','Falesia','Cedri','Diaspro','Aurora','Cenere','Duna','Fronda','Ginepro','Tundra','Laguna','Quarzo']
function rimHeight(c,x,y,phase,kind){
 const X=2*x-1,Y=2*y-1,t=Math.atan2(Y,X)
 const noise=.042*Math.sin(5*t+phase)+.029*Math.sin(11*t-phase)+.018*Math.cos(23*t+phase)+.011*Math.sin(43*t)
 const d=1-(X**6+Y**6)**(1/6)+noise
 if(kind==='coast'){
  const depth=d-.139
  if(depth<=0){c.z=0;c.rim=true}
  else c.z=Math.round(c.z*clip(depth*10))
 }else{
  const h=clip((.24-d)/.115),mass=h*h*(3-2*h)
  const crest=3450+320*Math.sin(18*t+phase)+280*Math.cos(61*t-8*d)+210*Math.sin(75*d+7*t)
  c.z=Math.round(c.z*(1-mass)+crest*mass)
  c.rim=d<=.122
 }
}
function radiationWorld(seed=6,map=1,scale=10,kind='ridge'){
 const ocean=kind==='isles'
 const m=observatoryWorld(seed,map,scale,ocean?'wild':kind)
 const r=m.rad={kind,s:hash(seed^0x128933),dispersal:38,mutation:9,stress:4,selection:80,period:5,g:0,patches:[],nodes:[{parent:-1,day:0,gen:0,site:0,tone:3,wing:1,pattern:0}],events:[],history:[]}
 const good=i=>!m.cells[i].water&&!m.cells[i].rim&&m.cells[i].z<2450
 let groups=m.geo.groups
 if(!ocean){
  const pool=m.cells.flatMap((c,i)=>good(i)?[i]:[])
  const centers=[pool[hash(seed)%pool.length]]
  while(centers.length<12){
   let best=-1,choice
   for(let k=0;k<200;k++){
    const i=pool[Math.floor(rnd(r)*pool.length)]
    const score=Math.min(...centers.map(j=>distance(i,j)))
    if(score>best){best=score;choice=i}
   }
   centers.push(choice)
  }
  groups=centers.map(i=>pool.filter(j=>distance(i,j)<H*.102))
 }
 delete m.geo.groups
 for(const group of groups){
  let cells=group.filter(good)
  if(cells.length<32)cells=group.filter(i=>!m.cells[i].water&&!m.cells[i].rim)
  cells.sort((i,j)=>hash(i^seed)-hash(j^seed))
  const sites=cells.slice(0,72)
  const temp=sites.reduce((v,i)=>v+m.cells[i].baseTemp,0)/sites.length
  const p={sites,temp,adults:[],cap:Math.min(sites.length,Math.floor(20+Math.sqrt(cells.length)*.8))}
  r.patches.push(p)
 }
 r.patches[0].adults=Array(Math.min(32,r.patches[0].cap)).fill(0)
 radCensus(r,0)
 return m
}
function radCensus(r,day){
 const patches=r.patches.map(p=>{
  const counts=new Map()
  for(const id of p.adults)counts.set(id,(counts.get(id)||0)+1)
  const top=[...counts].sort((a,b)=>b[1]-a[1])[0]
  return {n:p.adults.length,dominant:top?.[0]??null}
 })
 r.history.push({day,gen:r.g,patches,types:new Set(r.patches.flatMap(p=>p.adults)).size,mutations:r.nodes.length-1})
}
function radStep(m){
 const r=m.rad,rand=()=>rnd(r),P=r.patches
 r.g++
 const previous=new Set(P.flatMap(p=>p.adults))
 const next=P.map(()=>[]),events=[]
 for(const [j,p] of P.entries()){
  const n=p.adults.length
  if(!n)continue
  let quality=0,available=0
  for(const i of p.sites){
   const c=m.cells[i]
   if(!c.water&&!c.ash){quality+=.42+.4*c.moist+.18*c.food;available++}
  }
  const cap=Math.min(available,Math.round(p.cap*quality/p.sites.length))
  const shock=rand()<r.stress/100
  const optimum=clip((19-p.temp-m.geo.heat)/2.8,0,6)
  const shape=clip((p.temp+m.geo.heat-4)/6,0,2)
  const output=2.65/(1+1.4*n/Math.max(1,cap))
  const offspring=[]
  for(const id of p.adults){
   const a=r.nodes[id]
   const fit=Math.exp(-r.selection/100*(.095*(a.tone-optimum)**2+.21*(a.wing-shape)**2))
   for(let k=0;k<4;k++)if(rand()<output*(.47+.53*fit)*(shock?.045:1)/4)offspring.push(id)
  }
  while(offspring.length>cap){
   const k=Math.floor(rand()*offspring.length),last=offspring.pop()
   if(k<offspring.length)offspring[k]=last
  }
  for(const id of offspring){
   if(rand()>=r.mutation/100){next[j].push(id);continue}
   const a={...r.nodes[id],parent:id,day:m.t,gen:r.g,site:j}
   const key=['tone','tone','wing','pattern'][Math.floor(rand()*4)],max={tone:6,wing:2,pattern:3}[key]
   a[key]+=a[key]===0?1:a[key]===max?-1:rand()<.5?1:-1
   next[j].push(r.nodes.push(a)-1)
  }
 }
 // Decisioni simultanee. Una fondatrice porta una covata verso un sito vuoto.
 const targets=[]
 for(const [j,p] of P.entries())if(!p.adults.length&&p.sites.some(i=>!m.cells[i].water&&!m.cells[i].ash)){
  const candidates=[]
  for(let k=0;k<P.length;k++)if(next[k].length>=5){
   const d=distance(p.sites[0],P[k].sites[0])/H
   if(rand()<r.dispersal/100*Math.min(1,next[k].length/16)*Math.exp(-2.6*d))candidates.push(k)
  }
  if(candidates.length)targets.push([j,candidates[Math.floor(rand()*candidates.length)]])
 }
 for(const [j,k] of targets){
  const id=next[k][Math.floor(rand()*next[k].length)]
  next[j]=Array(Math.min(5,P[j].sites.filter(i=>!m.cells[i].water&&!m.cells[i].ash).length)).fill(id)
  events.push({day:m.t,gen:r.g,type:'arrivo',from:k,site:j,id})
 }
 for(const [j,p] of P.entries()){
  if(p.adults.length&&!next[j].length)events.push({day:m.t,gen:r.g,type:'estinzione',from:null,site:j,id:r.history.at(-1).patches[j].dominant})
  p.adults=next[j]
 }
 for(const ids of next)for(const id of ids)previous.delete(id)
 for(const id of previous)r.nodes[id].end=r.g
 r.events.push(...events)
 radCensus(r,m.t)
}
function observatoryWorld(seed=3,map=1,scale=6,inland=true){
 const m=continentWorld(seed,map,scale,inland)
 m.survey={snapshots:[]}
 record(m)
 return m
}
function census(m,r){
 if(!m.survey||m.t%30)return
 const snaps=m.survey.snapshots
 if(snaps.at(-1)?.day===m.t)return
 const codes=new Uint8Array(N)
 let land=0,trees=0,arid=0
 for(let i=0;i<N;i++){
  const c=m.cells[i],type=region(c)
  if(!c.water)land++
  if(c.tree)trees++
  if(type===5)arid++
  codes[i]=65+type+(c.tree?8:0)+(m.forest.wood[i]?.age<90?16:0)
 }
 let data=''
 for(let i=0;i<N;i+=4096)data+=String.fromCharCode(...codes.subarray(i,i+4096))
 snaps.push({day:m.t,data,land,trees,arid,families:r.families})
 if(snaps.length>41)snaps.splice(1,1)
}
function continentWorld(seed=3,map=1,scale=4,inland=false){
 const m=forestWorld(seed,map,scale,['ridge','coast','wild'].includes(inland)?inland:inland==='arch'?'arch':inland?'inland':true)
 intervene(m,'colonie');intervene(m,'fioritura');intervene(m,'bombi',24)
 return m
}
function formRelief(m,inland=false,arch=false,wild=false,border=null){
 const C=m.cells,p=(m.seed%47)*.33+m.map*1.3
 const g=m.geo={inland:inland&&border!=='coast',wind:1,heat:0,order:[],rain:0,evap:0,seaOut:0,balance:0,melt:0}
 if(border)g.border=border
 const shape=wild?archTerrain(m.seed,m.map):null
 if(shape)g.groups=shape.groups
 for(let i=0;i<N;i++){
  const c=C[i],x=i%W/W,y=(i/W|0)/H
  const ridge=.48+.08*Math.sin(7*y+p)+.035*Math.cos(21*y+p)
  const coast=1-Math.hypot((x-.5)*1.94,(y-.5)*1.88)
  const variation=.065*Math.sin(21*x+p)*Math.cos(14*y)+.028*Math.sin(63*x+y*33)+.025*Math.cos(46*y-x*13+p)
  const mountain=Math.exp(-((x-ridge)**2)*92)*(.67+.19*Math.sin(19*y+p)+.13*Math.cos(x*54))
  const basins=Math.min(
   Math.hypot((x-.19)*1.45,y-.30)-.121,
   Math.hypot((x-.34)*1.12,y-.76)-.092,
   Math.hypot((x-.73)*1.48,y-.58)-.145,
   Math.hypot((x-.87)*1.2,y-.19)-.078)
  const u=x%0.5-.25,v=y%0.5-.25
  const shoreDist=1-Math.hypot(u*4.85,v*5.1)+variation*1.6+.074*Math.sin(9*Math.atan2(v,u)+p)
  const land=arch?(Math.max(Math.abs(u),Math.abs(v))<.221?shoreDist:-1):inland?(basins+variation*.35)*2.65:coast-.09+variation*1.6
  c.z=Math.round(clip(land*2.7)*Math.max(1,(.19+variation+(arch?.53*Math.exp(-65*(u*u+v*v))*(.8+.28*Math.sin(41*x+p)):mountain))*3300))
  if(shape)c.z=shape.heights[i]
  if(border)rimHeight(c,x,y,p,border)
 }
 drain38(m,false)
 hydroDay(m,1)
}
function drain38(m,update){
 const C=m.cells,g=m.geo,border=g.border
 g.order=[]
 const queue=[],seen=new Uint8Array(N)
 // Espansione dal mare in ordine di quota. Ogni cella scarica su una già estratta.
 const push=i=>{
  seen[i]=1
  let k=queue.length
  while(k>0){
   const j=(k-1)>>1
   if(C[queue[j]].spill<=C[i].spill)break
   queue[k]=queue[j];k=j
  }
  queue[k]=i
 }
 for(let i=0;i<N;i++){
  const c=C[i]
  c.sea=c.z===0;c.down=-1;c.spill=c.z;c.area=1;if(!update)c.snow=0;c.flow=0
  if(c.sea)push(i)
 }
 while(queue.length){
  const i=queue[0],last=queue.pop()
  if(queue.length){
   let k=0
   while(2*k+1<queue.length){
    let j=2*k+1
    if(j+1<queue.length&&C[queue[j+1]].spill<C[queue[j]].spill)j++
    if(C[last].spill<=C[queue[j]].spill)break
    queue[k]=queue[j];k=j
   }
   queue[k]=last
  }
  g.order.push(i)
  for(const j of vicini[i])if(!seen[j]){
   C[j].down=i;C[j].spill=Math.max(C[j].z,C[i].spill+1);push(j)
  }
 }
 g.order.reverse()
 for(const i of g.order){
  const c=C[i]
  if(!c.sea)C[c.down].area+=c.area
  c.river=!c.sea&&c.area>=Math.round(N/180)
  c.water=c.sea||c.river
 }
 shore(m)
 for(const dir of [1,-1])for(let y=0;y<H;y++){
  let barrier=0
  for(let k=0;k<W;k++){
   const i=y*W+(dir===1?k:W-1-k),c=C[i]
   const lift=clip((c.z-barrier)/350)
   c[dir===1?'westRain':'eastRain']=clip(1.12+.65*lift-(border==='ridge'?.00031:.00042)*Math.max(0,barrier-c.z),.14,1.8)
   barrier=Math.max(c.z,barrier-(border==='ridge'?12500:2600)/W)
  }
 }
 C.forEach((c,i)=>{
  c.shade=clip((C[Math.max(0,i-1)].z-C[Math.min(i+1,N-1)].z)*.004,-2,2)
  c.baseTemp=15+11*((i/W|0)/H-.5)-.0065*c.z
  if(update)return
  c.temp=c.baseTemp;c.precip=0
  c.moist=c.water?1:clip(.35*(c.westRain+c.eastRain)+(c.near?.22:0))
  c.food=c.water?0:clip(c.moist*clip((c.temp+3)/15))
  c.tree=!c.water&&c.z<2150&&c.moist>.36&&hash(m.seed^Math.imul(i+1,81239))%100<Math.round(c.moist*37)
 })
}
function hydroDay(m,rain){
 const g=m.geo,C=m.cells,season=9*Math.sin((m.t-9)*Math.PI/60)
 let input=0,evap=0,out=0,delta=0,melt=0
 for(const c of C){
  c.flow=0;c.temp=c.baseTemp+season+g.heat+(c.heatDelta||0)+(m.planet?.cold||0)
  if(c.sea)continue
  const p=.042*rain*(c.rainFactor??1)*(g.wind===1?c.westRain:c.eastRain)
  input+=p;c.precip=p
  const before=c.snow+(c.water?0:c.moist)
  if(c.temp<0)c.snow+=p
  const thaw=Math.min(c.snow,Math.max(0,c.temp)*.012)
  c.snow-=thaw;melt+=thaw
  if(m.planet&&!c.water){
   c.ice38=clip(c.ice38+Math.min(.035,c.snow*.14)*(c.temp<0?1:0)-Math.max(0,c.temp)*.003)
  }
  const liquid=thaw+(c.temp>=0?p:0)
  if(c.water)c.flow=liquid
  else{
   const wet=c.moist+liquid
   const loss=Math.min(wet,.006+Math.max(0,c.temp)*.00115)
   evap+=loss
   const runoff=Math.max(0,(wet-loss-.65)*.22,wet-loss-1)
   c.moist=wet-loss-runoff;c.flow=runoff
  }
  delta+=c.snow+(c.water?0:c.moist)-before
 }
 for(const i of g.order){
  const c=C[i]
  if(c.sea){out+=c.flow;continue}
  if(!c.water){
   const soak=Math.min(Math.max(0,1-c.moist),c.flow*.22)
   c.moist+=soak;c.flow-=soak;delta+=soak
  }
  C[c.down].flow+=c.flow
 }
 Object.assign(g,{rain:input,evap,seaOut:out,melt,balance:input-evap-out-delta})
}
function region(c){
 if(c.water)return c.sea?0:1
 if(c.snow>.02||c.temp<0)return 2
 if(c.z>2220)return 3
 if(c.moist>.78&&c.z<750&&c.near)return 4
 if(c.moist<.19)return 5
 return c.tree?6:7
}
function geoStats(m){
 const g=m.geo
 if(!g)return {westMoist:null,eastMoist:null,seaOut:null,snowPack:null,melt:null,waterError:null,dryCells:null}
 const count=[0,0],sum=[0,0]
 let snowPack=0,dryCells=0
 m.cells.forEach((c,i)=>{
  snowPack+=c.snow
  if(c.water)return
  const side=+(i%W>=W/2)
  count[side]++;sum[side]+=c.moist
  if(region(c)===5)dryCells++
 })
 return {westMoist:sum[0]/count[0],eastMoist:sum[1]/count[1],seaOut:g.seaOut,snowPack,melt:g.melt,waterError:g.balance,dryCells}
}
function forestWorld(seed=3,map=1,scale=1,geo=false){
 const m=newWorld(seed,map,scale,geo)
 const f=m.forest={carry:true,delay:7,threshold:35,produced:0,removed:0,eaten:0,log:[],birds:[],bank:Array(N).fill(null),wood:Array(N).fill(null)}
 const sites=scale>1?m.cells.flatMap((c,i)=>c.tree&&hash(i^seed)%12===0?[i]:[]):[205,694,350].map(center=>m.cells.map((c,i)=>i).filter(i=>!m.cells[i].water).sort((a,b)=>distance(a,center)-distance(b,center))[0])
 m.cells.forEach((c,i)=>{
  if(scale===1)c.tree=!c.water&&sites.some(j=>distance(j,i)<=2)&&(hash(seed^i)%4!==0||sites.includes(i))
  if(c.tree)f.wood[i]={age:180,node:null,fruit:0}
 })
 for(let id=0;id<14*scale;id++){
  const i=sites[id%sites.length]??0
  f.birds.push({id,i,prev:i,load:null,trail:[i]})
 }
 record(m)
 return m
}
function fruitDrop(m,source,bird,h){
 const f=m.forest,neighbors=vicini[source.i]
 const i=bird&&f.carry?bird.i:neighbors[h%neighbors.length]
 const c=m.cells[i],node=f.log.length
 const status=c.water||c.rim?'acqua':c.ash?'cenere':f.wood[i]||f.bank[i]?'occupata':'attesa'
 f.log.push({node,parent:source.parent,from:source.i,i,picked:source.day,day:m.t,bird:bird?.id??null,
  carried:!!(bird&&f.carry),distance:distance(i,source.i),status,sprout:null,mature:null})
 if(status==='attesa'){
  f.bank[i]=node
  if(m.herb)f.log[node].embryo=embryo43(m,source.bot,0,bird&&f.carry?'uccello':'caduta',h^node)
 }
}
function forestDay(m){
 const f=m.forest,t=m.t%120,key=m.seed^Math.imul(m.t,0x542bc193),ripe=[]
 for(let i=0;i<N;i++){
  const c=m.cells[i],a=f.wood[i],e=f.log[f.bank[i]]
  if(e){
   if(m.t-e.day>140){e.status='scaduto';f.bank[i]=null}
   else if(t<35&&m.t-e.day>=20&&c.moist>=f.threshold/100&&(!m.geo||c.temp>4&&c.z<2250)){
    f.wood[i]={node:e.node,age:0,fruit:0};e.status='giovane';e.sprout=m.t;f.bank[i]=null
    if(m.herb)root43(m,f.wood[i],i,true,e.embryo)
   }
  }
  if(!a)continue
  if(a.age<90){
   if(c.moist>=.18&&(!m.geo||c.temp>3))a.age++
   if(a.age===90){c.tree=true;const row=f.log[a.node];row.status='adulto';row.mature=m.t}
   continue
  }
  a.age++
  const start=m.herb&&m.morph.rules.selection43?38+4*Number(m.herb.records[a.bot].dna[4]):40+hash(m.seed^Math.imul(i+1,99321))%18
  if(t===start&&(!m.geo||c.temp>5)){a.fruit=Math.min(5,1+Math.floor(c.moist*6));f.produced+=a.fruit}
  if(t>=start+12&&a.fruit){
   if(t<90)ripe.push(i)
   else{
    for(let n=0;n<a.fruit;n++)fruitDrop(m,{i,bot:a.bot,parent:a.node,day:m.t},null,hash(key^i^Math.imul(n,57843)))
    a.fruit=0
   }
  }
 }
 for(let k=0;k<f.birds.length;k++){
  const b=f.birds[(k+m.t)%f.birds.length],h=hash(key^Math.imul(b.id+1,99173))
  b.prev=b.i
  let target=b.load?.target
  if(!b.load){
   let best=Infinity
   for(const j of ripe)if(f.wood[j].fruit){
    const score=distance(j,b.i)+hash(h^j)%300/100
    if(score<best){best=score;target=j}
   }
   if(target==null)target=vicini[b.i][h%vicini[b.i].length]
  }
  b.i+=Math.sign(target%W-b.i%W)+W*Math.sign((target/W|0)-(b.i/W|0))
  if(m.cells[b.i].rim)b.i=b.prev
  b.trail.push(b.i);if(b.trail.length>15)b.trail.shift()
  if(b.load){
   if(m.t>=b.load.due){fruitDrop(m,b.load,b,hash(h^587));b.load=null}
  }else if(b.i===target&&ripe.includes(target)&&f.wood[target].fruit){
   const a=f.wood[target];a.fruit--;f.eaten++
   if(m.guide)link44(m,'uccelli','V'+(1+m.herb.records[a.bot].branch),'frutto')
   b.load={i:target,bot:a.bot,parent:a.node,day:m.t,due:m.t+f.delay,target:hash(h^775)%N}
  }
 }
}
function forestStats(m){
 const f=m.forest
 const r={canopy:null,colonists:null,youngTrees:null,fruitEaten:null,treeSeeds:null,remoteTrees:null,groves:null}
 if(!f)return r
 let adults=0,young=0,remote=0,seeds=0,colonists=0,groves=0
 const seen=new Set()
 f.wood.forEach((a,i)=>{
  if(f.bank[i]!=null)seeds++
  if(!a)return
  if(a.age<90){young++;return}
  adults++
  if(a.node!=null){colonists++;if(f.log[a.node].distance>=4)remote++}
  if(seen.has(i))return
  const queue=[i];seen.add(i)
  let founder=false
  for(const j of queue){
   if(f.wood[j].node==null)founder=true
   for(const z of vicini[j])if(f.wood[z]?.age>=90&&!seen.has(z)){seen.add(z);queue.push(z)}
  }
  if(!founder&&queue.length>=3)groves++
 })
 return {canopy:adults,colonists,youngTrees:young,fruitEaten:f.eaten,treeSeeds:seeds,remoteTrees:remote,groves}
}
function editForest(m,i,action){
 const f=m.forest
 if(!f||!['acqua','fuoco','bosco','prato'].includes(action)||action==='acqua'&&!m.cells[i].water)return
 f.removed+=f.wood[i]?.fruit??0
 for(const n of [f.bank[i],f.wood[i]?.node])if(n!=null)f.log[n].status='rimosso'
 f.bank[i]=null;f.wood[i]=m.cells[i].tree?{age:180,node:null,fruit:0}:null
}
const eventTypes={
 heat:['Temperatura','°C',-25,25,6],rain:['Pioggia','% del normale',0,400,20],
 coupling:['Dipendenza tra forme','% interazione',0,100,0],growth:['Ricrescita','% del normale',0,400,40],hunt:['Pressione di caccia','% del normale',0,300,0],
 food:['Pascolo','% della capacità',0,100,95],voles:['Arvicole','per cella',0,8,4],
 release:['Introduci animali','individui',1,5000,30],remove:['Rimozione','% dei bersagli',0,100,50],
 energy:['Riserve animali','Δ energia',-25,25,5],shape:['Modifica morfologica','% del tratto',0,100,80],
 diet:['Specializzazione','% del tratto',0,100,85],gene:['Vigilanza o fiuto','% del tratto',0,100,80]
}
const fieldTypes=['heat','rain','growth','hunt','coupling']
// Le prime quattro colonne sono risorse ambientali, le successive specie del catalogo.
const sources21=['Pascolo','Sottobosco','Frutti','Arvicole']
const parts21={
 body:['Tronco','Snello','Massiccio','Corazzato'],
 head:['Muso','Corto','Allungato','Becco','Zanne'],
 ears:['Orecchie','Tonde','Lunghe','A punta','Corna'],
 feet:['Zampe','Corte','Da corsa','Unghiate'],
 tail:['Coda','Ciuffo','Pennacchio','Fluida','Anelli'],
 back:['Dorso','Liscio','Cresta','Aculei','Vela'],
 coat:['Manto','Uniforme','Macchie','Strisce','Sella']
}
const vital21={
 mass:['Taglia',65,145],burn:['Metabolismo %',50,180],sight:['Percezione %',0,100],
 pace:['Mobilità %',15,100],social:['Socialità',-100,100],woods:['Affinità bosco %',0,100],
 maturity:['Maturità (g)',5,100],life:['Longevità (g)',30,500],litter:['Piccoli per parto',1,4],
 gene:['Vigilanza / fiuto %',0,100],shape:['Forma iniziale %',0,100],diet:['Dieta iniziale %',0,100],
 pigment:['Colore',0,15],accent:['Contrasto',0,15]
}
function blueprint(k=0){
 return {body:0,head:k?1:0,ears:k?2:1,feet:1,tail:k?1:0,back:0,coat:0,pigment:k?6:7,accent:k?2:5,
  mass:k?108:90,burn:100,sight:55,pace:100,social:0,woods:50,maturity:k?34:14,life:k?220:115,litter:1,gene:50,shape:50,diet:50}
}
function validBlueprint(v){
 return v&&Object.entries(parts21).every(([key,values])=>Number.isInteger(v[key])&&v[key]>=0&&v[key]<values.length-1)
 &&Object.entries(vital21).every(([key,[,lo,hi]])=>Number.isInteger(v[key])&&v[key]>=lo&&v[key]<=hi)&&v.life>v.maturity
}
function syncWeb(m){
 const b=m.bio,c=m.eco.catalog
 if(!b)return
 while(b.bodies.length<c.length){
  const k=c[b.bodies.length].k
  b.bodies.push(blueprint(k))
  b.links.push(k?[0,0,0,95]:[100,100,0,0])
 }
 for(let i=0;i<c.length;i++){
  const row=b.links[i]
  while(row.length<c.length+4)row.push(c[i].k&&!c[row.length-4].k?100:0)
 }
}
function bioWorld(seed=6,map=1,scale=10,kind='ridge'){
 const m=ecoWorld(seed,map,scale,kind)
 m.bio={bodies:[],links:[],history:[],changes:[]}
 syncWeb(m)
 return m
}
function webSnapshot(m){
 return structuredClone({catalog:m.eco.catalog,bodies:m.bio.bodies,links:m.bio.links})
}
function checkWeb(m,d){
 const c=d.catalog
 if(!Array.isArray(c)||c.length<m.eco.catalog.length||c.length>300||!Array.isArray(d.bodies)||!Array.isArray(d.links)||c.length!==d.bodies.length||c.length!==d.links.length)throw Error('Dimensione del catalogo incoerente.')
 const names=new Set()
 c.forEach((s,j)=>{
  if(typeof s.name!=='string'||!/^\p{L}[\p{L}\p{N} _-]{0,25}$/u.test(s.name)||names.has(s.name.toLowerCase())||![0,1].includes(s.k))throw Error('Nome non valido o duplicato. Usa lettere e numeri, fino a 26 caratteri.')
  names.add(s.name.toLowerCase())
  const orig=m.eco.catalog[j]
  if(orig&&(orig.name!==s.name||orig.k!==s.k))throw Error('Le specie già censite devono conservare nome, ordine e classe.')
  if(!validBlueprint(d.bodies[j]))throw Error('Controlla i tratti di '+s.name+' e la durata della vita rispetto alla maturità.')
  if(!Array.isArray(d.links[j])||d.links[j].length!==c.length+4||!d.links[j].every(v=>Number.isInteger(v)&&v>=0&&v<=100))throw Error('Ogni peso della dieta deve essere un intero da 0 a 100.')
 })
}
function commitWeb(m,d){
 checkWeb(m,d)
 const next=structuredClone(d)
 m.eco.catalog=next.catalog;m.bio.bodies=next.bodies;m.bio.links=next.links
 m.bio.changes.push({day:m.t,...webSnapshot(m)})
 ecoRecord(m,m.history.at(-1))
}
function restoreWeb(m){
 resume22(m)
 const b=m.bio
 while(b.pending?.length&&b.pending[0].day<=m.t){
  const d=b.pending.shift()
  d.bodies.forEach((v,j)=>{b.bodies[j]={...v};b.links[j].splice(0,d.links[j].length,...d.links[j])})
  b.changes.push(d)
 }
}
// Un carattere esadecimale per locus. Il registro conserva anche gli estinti.
const loci22={...parts21,pigment:['Colore',...Array.from({length:16},(_,i)=>'Tinta '+(i+1))],
 accent:['Contrasto',...Array.from({length:16},(_,i)=>'Tinta '+(i+1))],
 limbs:['Arti','Bassi','Medi','Alti'],span:['Torace','Compatto','Medio','Esteso'],size:['Mole','Minuta','Media','Grande']}
const keys22=Object.keys(loci22)
function dna22(v){return keys22.map(k=>(v[k]??1).toString(16)).join('')}
const reg23=['Crescita','Difesa','Pigmentazione']
const limits23=[...keys22.map(k=>loci22[k].length-1),3,3,3]
function develop23(pair){
 const d=limits23.map((_,i)=>{
  const a=parseInt(pair[0][i],16),b=parseInt(pair[1][i],16)
  if(i<9)return Math.min(a,b)
  if(i<12)return Math.round((a+b)/2)
  return a===b?a:1
 })
 for(const i of [9,10,11])d[i]=clip(d[i]+d[12]-1,0,2)
 if(!d[13])d[5]=0
 if(d[13]===2)d[5]=2
 if(!d[14])d[6]=0
 if(d[14]===2){d[6]=2;d[7]=(d[7]+2)%16}
 return d.slice(0,12).map(x=>x.toString(16)).join('')
}
function meiosis23(pair,cross,rng){
 let strand='',origin=''
 for(let i=0;i<15;i+=5){
  const first=+(rnd(rng)<.5),swap=rnd(rng)*100<cross,cut=1+Math.floor(4*rnd(rng))
  for(let j=0;j<5;j++){
   const k=first^+(swap&&j>=cut)
   strand+=pair[k][i+j];origin+=k
  }
 }
 return {strand,origin}
}
const jobs28=['Attacco','Blocco','Costruzione','Pattuglia']
const crafts31=['Selezione dei semi','Intreccio di fibre','Essiccazione','Ceste rinforzate','Dispensa ventilata']
const tasks31=['Raccolta','Fibre','Manutenzione']
const needs31=[[],[],[0],[1],[2,3]]
function init31(r){r.art={xp:[0,0,0],knows:{},last:-1}}
const works32={farm:'Campo',ditch:'Canale',depot:'Deposito',fence:'Palizzata',trail:'Sentiero'}
const lines33=['Melata','Docilità']
const targets34=['Resa','Siccità','Nettare']
const stages35=['Stabile','Scarsità','Carestia','Collasso','Inattivo']
const eras38=['Temperata','Glaciale','Interglaciale','Calda']
// Quindici marcatori biallelici, associati ai segmenti ereditati nella meiosi.
const flora43=[
 ['Elianto dei prati','Helianthia campestris','014212'],
 ['Stella di brughiera','Astridia violacea','123431'],
 ['Campana del bosco','Silvanella rosea','231123'],
 ['Narciso delle rive','Rivularia alba','302340'],
 ['Ago delle vette','Acicularia montana','034132'],
 ['Quercia ramata','Ramosa cuprea','112341'],
 ['Salice di palude','Paludaria flexilis','221413']
]
const petals43=[16,72,64,56,48],leaf43=[8,80,32,112],limits43=[4,4,5,5,5,4]
// Le posizioni sono indicizzate come i fotogrammi del pianeta.
// Le interazioni usano la classificazione alla fine del giorno dell'evento.
// Taccuino deterministico. Ogni avviso contiene le osservazioni che lo hanno generato.
// Le cinque discipline leggono lo stesso stato e misurano esiti complementari.
const faculty46=[
 ['Livia Valli','Zoologia','Animali','viventi del ramo animale'],
 ['Nadir Serra','Botanica','Piante','viventi del ramo vegetale'],
 ['Iris Costa','Genetica','Genotipi','genotipi vegetali distinti'],
 ['Elio Mori','Ecologia','Aree','quadrati 5×5 occupati dal ramo animale'],
 ['Alba Riva','Paleontologia','Fossili','fossili maturi conservati nel mondo']
]
function measures46(w,animal,plant){
 const aid=+animal.slice(1)-1,pid=+plant.slice(1)-1
 const blocks=new Set(),dna=new Set(),width=w.scale*40
 for(const a of w.animals)if(branch42(w,a.sp,w.book[a.id].origin39)===aid)
  blocks.add(Math.floor(a.i%width/5)+Math.floor(a.i/width/5)*(width/5))
 for(const r of w.herb.records)if(r?.branch===pid&&r.end===null)dna.add(r.dna)
 return [w.tree.nodes[aid].n,w.herb.nodes[pid].n,dna.size,blocks.size,w.strata.history.at(-1)?.visible||0]
}
function brief46(w,animal,plant){
 const fa=report45(w,animal),fl=report45(w,plant),g=w.morph.rules
 const stats=measures46(w,animal,plant)
 const plans=[fa.plans[0],fl.plans[0],
  {key:'mutation43',label:'Mutazione per seme (%)',base:g.mutation43,change:g.mutation43<35?35:0,sign:g.mutation43<35?1:-1,reason:'La mutazione può aumentare la varietà dei genotipi. Anche la ricombinazione produce combinazioni nuove.'},
  {...fa.plans.find(p=>p.key==='rain'),reason:'Cambiare le piogge può modificare la distribuzione delle risorse e lo spazio occupato dagli animali.'},
  {key:'deposit37',label:'Deposizione',base:g.deposit37,change:!g.deposit37,sign:g.deposit37?-1:1,reason:'Senza nuovo sedimento i resti sono meno protetti. Per maturare occorrono almeno dieci giorni e uno strato superiore.'}]
 const review=[
  fa.lines.at(-1)+' Anche la disponibilità di cibo può cambiare il numero di sopravvissuti.',
  fl.lines.at(-1)+' I semi già presenti possono ritardare la risposta.',
  'Fra '+stats[1]+' piante del ramo si distinguono '+stats[2]+' genotipi a sei caratteri. A parità di abbondanza la varietà può cambiare.',
  'Il ramo animale occupa '+stats[3]+' quadrati di 5 × 5 celle. Un calo di individui può coincidere con una dispersione maggiore.',
  'Nel mondo si conservano '+stats[4]+' fossili maturi. Resti sepolti in maturazione · '+w.strata.buried.length+'. L’erosione può cancellare tracce di una popolazione numerosa.'
 ]
 return {day:w.t,seed:w.seed,scale:w.scale,kind:w.rad.kind,animal,plant,names:[fa.name,fl.name],stats,plans,review}
}
function issue46(w){
 const lib=w.natural.academy??={issues:[],campaigns:[],marks:{}}
 if(!w.herb.nodes.length||!w.tree.nodes.length)return
 const pick=(nodes,prefix)=>{
  const change=w.natural.notes.findLast(e=>e.day===w.t&&e.code[0]===prefix)
  const living=nodes.filter(n=>n.n)
  return change?.code||prefix+((living[lib.issues.length%living.length]?.id??0)+1)
 }
 lib.issues.push(brief46(w,pick(w.tree.nodes,'R'),pick(w.herb.nodes,'V')))
}
function campaign46({world,animal,plant,team,days,reps,title},progress=()=>{}){
 setGrid(world.scale)
 const brief=brief46(world,animal,plant)
 const studies=[]
 // Ogni disciplina confronta due copie fresche, con il proprio unico fattore fissato.
 let steps=0
 for(const lead of team){
  const plan=brief.plans[lead],runs=[]
  function turn(w,value){
   if(['mutation43','deposit37','bees43'].includes(plan.key)){
    restoreWeb(w);w.morph.rules[plan.key]=value
   }else if(plan.key==='threshold'||plan.key==='carry')w.forest[plan.key]=value
   else w.config[plan.key]=value
   advance(w)
   return measures46(w,animal,plant)
  }
  for(let i=0;i<reps;i++){
   const a=structuredClone(world),b=structuredClone(world)
   delete a.natural;delete b.natural
   if(i)a.s=b.s=hash(world.s^Math.imul(i,71993))
   const run={rng:a.s,series:[[brief.stats,brief.stats]]}
   for(let j=0;j<days;j++){
    run.series.push([turn(a,plan.base),turn(b,plan.change)])
    progress({lead,step:++steps})
   }
   runs.push(run)
  }
  const diffs=runs.map(r=>{const [a,b]=r.series.at(-1);return b.map((v,k)=>v-a[k])})
  const delta=faculty46.map((_,k)=>diffs.reduce((sum,d)=>sum+d[k],0)/reps)
  const signs=diffs.map(d=>Math.sign(d[lead])*plan.sign)
  const verdict=signs.every(x=>x===1)?'Direzione prevista':signs.every(x=>x===-1)?'Direzione opposta':signs.every(x=>!x)?'Parità finale':'Esiti misti'
  const temporary=runs.filter((r,i)=>!signs[i]&&r.series.some(([a,b])=>a[lead]!==b[lead])).length
  studies.push({lead,runs,delta,verdict,temporary})
 }
 return {brief,days,reps,title,studies}
}

function init45(w){
 w.natural={notes:[],trials:[],papers:[]}
 for(let i=1;i<w.guide.frames.length;i++)observe45(w,i)
 if(!w.natural.papers.length)write45(w,0)
}
function observe45(w,index){
 const frames=w.guide.frames,a=frames[index-1],b=frames[index]
 if(!a||!b)return
 const notes=[]
 for(const code of new Set([...Object.keys(a.cells),...Object.keys(b.cells)])){
  const x=a.cells[code]?.length||0,y=b.cells[code]?.length||0
  const born=(code[0]==='R'?w.tree:w.herb).nodes[+code.slice(1)-1].day
  let kind=''
  if(!x&&y)kind=born>a.day?'Prima osservazione':'Ritorno'
  else if(x&&!y)kind='Assenza'
  else if(x>=10&&Math.abs(y-x)>=Math.max(5,x*.25))kind=y<x?'Calo':'Espansione'
  if(kind)notes.push({code,from:a.day,day:b.day,x,y,kind})
 }
 notes.sort((a,b)=>Math.abs(a.x-a.y)-Math.abs(b.x-b.y))
 w.natural.notes.push(...notes)
 if(b.day===w.t)write45(w,index,notes.at(-1))
}
function write45(w,index,note){
 const live=Object.keys(w.guide.frames.at(-1).cells)
 const code=note?.code||live[index%live.length]||'R1'
 if(!live.length&&!note&&!w.tree.nodes.length)return
 const report=report45(w,code)
 const plan=report.plans[0],days=plan.key==='threshold'||plan.key==='carry'?120:code[0]==='V'?30:12
 const prediction='Previsione al G'+(w.t+days)+' · '+(plan.sign>0?'più':'meno')+' viventi di '+code+' rispetto al controllo.'
 const reason=note?note.kind+' fra G'+note.from+' e G'+note.day+' · '+note.x+' → '+note.y:'Rassegna periodica'
 w.natural.papers.push({report,plan,days,prediction,reason,seed:w.seed,kind:w.rad.kind})
 issue46(w)
}
function report45(w,code){
 const plant=code[0]==='V',h=plant?w.herb:w.tree,n=h.nodes[+code.slice(1)-1]
 const name=plant?h.names[n.key]||n.name:title42(w,n)
 const frames=w.guide.frames,end=frames.at(-1),start=frames.find(f=>f.day>=Math.max(n.day,w.t-30))
 const since=Math.max(n.day,w.t-29),edges=network44(w.guide,since,w.t,code)
 const count=(type,incoming)=>edges.filter(e=>e[2]===type&&e[incoming?1:0]===code).reduce((sum,e)=>sum+e[3],0)
 const losses=count('caccia',true),kills=count('caccia',false),grazes=count('pascolo',false),fruit=count('frutto',false)
 const visits=count('visita',true),dispersed=count('dispersione',true),bees=count('impollinazione',true)
 const lines=[(plant?n.common:w.eco.catalog[n.sp].name)+' · '+(n.parent===null?'fondazione':'da '+code[0]+(1+n.parent))+' al G'+n.day+'. Al G'+w.t+' il ramo conta '+(n.n===1?'un vivente':n.n+' viventi')+'. Il massimo registrato è '+n.peak+'.']
 if(start&&start!==end){
  const c=changes44(start,end,code)
  lines.push('Fra G'+start.day+' e G'+end.day+' le celle occupate passano da '+c.past.size+' a '+c.now.size+'. '+c.kept+' risultano occupate a entrambe le date, '+c.gain+' solo alla fine e '+c.loss+' solo all’inizio.')
 }else lines.push('Per descrivere lo spostamento servono almeno due rilievi del ramo.')
 const period='G'+since+'–G'+w.t+' · '
 const phrase=(count,singular,plural)=>count+' '+(count===1?singular:plural)
 if(plant){
  const r=h.records[n.rep]
  lines.push('Esemplare #'+r.id+', generazione '+r.gen+', codice '+r.dna+'. Semi materni in attesa '+n.seeds+'.')
  lines.push(period+(n.wood?phrase(count('frutto',true),'frutto consumato','frutti consumati')+' e '+phrase(dispersed,'germinazione','germinazioni')+' da semi trasportati dagli uccelli.':phrase(visits,'visita','visite')+' di bombi e '+phrase(bees,'germinazione','germinazioni')+' da polline trasportato dai bombi. I due conteggi possono riferirsi a coorti diverse.'))
 }else{
  const v=n.last.v
  lines.push('Esemplare #'+n.last.id+' al G'+n.last.day+' · '+['body','head','coat'].map(k=>parts21[k][0].toLowerCase()+' '+parts21[k][v[k]+1].toLowerCase()).join(', ')+'.')
  lines.push(period+phrase(grazes,'pasto','pasti')+' al pascolo, '+phrase(fruit,'frutto','frutti')+', '+phrase(kills,'cattura compiuta','catture compiute')+' e '+phrase(losses,'cattura subita.','catture subite.'))
 }
 const plans=[]
 function plan(key,label,base,change,reason,sign=1){
  if(base===change)return
  plans.push({key,label,base,change,reason,sign})
 }
 const p=w.config
 if(plant){
  if(n.wood){
   const t=w.forest.threshold
   plan('threshold','Umidità minima (%)',t,t>0?Math.max(0,t-20):25,'Una soglia più bassa può favorire la germinazione dei semi disponibili.',t>0?1:-1)
   plan('carry','Dispersione degli uccelli',w.forest.carry,!w.forest.carry,'La dispersione può portare i semi oltre le celle già occupate.',w.forest.carry?-1:1)
  }else{
   const b=w.morph.rules.bees43
   plan('bees43','Obiettivo bombi',b,b?0:24,visits?'Le visite osservate suggeriscono un possibile contributo dei bombi al reclutamento.':'Il contributo dei bombi è da verificare. Gli incroci locali potrebbero compensarlo.',b?-1:1)
   plan('pollen','Impollinazione (%)',p.pollen,p.pollen?0:100,'Una minore produzione di semi può ridurre i nuovi germogli.',p.pollen?-1:1)
  }
 }else{
  if(losses||(!kills&&!grazes&&!w.book[n.last.id].k)){
   plan('attack','Caccia di base (%)',p.attack,p.attack?0:26,losses?'Le catture subite potrebbero limitare la popolazione.':'La pressione dei predatori è una spiegazione da verificare.',p.attack?1:-1)
  }
  if(kills||w.book[n.last.id].k){
   plan('huntVoles','Accesso alle arvicole',+p.huntVoles,+!p.huntVoles,'Le arvicole potrebbero sostenere i predatori quando scarseggiano le altre prede.',p.huntVoles?-1:1)
  }
  plan('growth','Ricrescita (%)',p.growth,p.growth<150?180:60,grazes?'Il pascolo osservato suggerisce che la ricrescita possa limitare il ramo.':'La ricrescita potrebbe sostenere il ramo indirettamente attraverso la rete alimentare.',p.growth<150?1:-1)
 }
 plan('rain','Precipitazioni (%)',p.rain,p.rain>60?35:140,'La disponibilità d’acqua può condizionare le risorse e la sopravvivenza.',p.rain>60?-1:1)
 if(!n.n)lines.push('Ramo assente. Una prova senza ritorni non permette di valutare la sopravvivenza.')
 return {name,code,lines,plans,day:w.t,initial:n.n}
}
function forecast45(data,progress=()=>{}){
 const {world,code,plan,days,reps}=data
 setGrid(world.scale)
 const read=w=>(code[0]==='R'?w.tree:w.herb).nodes[+code.slice(1)-1].n
 const runs=[]
 for(let j=0;j<reps;j++){
  const a=structuredClone(world),b=structuredClone(world)
  delete a.natural;delete b.natural
  if(j)a.s=b.s=hash(world.s^Math.imul(j,71993))
  const run={rng:a.s,series:[[read(a),read(b)]]}
  // Fissiamo lo stesso fattore sui due bracci anche in presenza di modifiche programmate.
  function step(w,value){
   if(plan.key==='bees43'){restoreWeb(w);w.morph.rules.bees43=value}
   else if(['carry','threshold'].includes(plan.key))w.forest[plan.key]=value
   else w.config[plan.key]=value
   advance(w)
   return read(w)
  }
  for(let d=0;d<days;d++){
   run.series.push([step(a,plan.base),step(b,plan.change)])
   progress(j*days+d+1)
  }
  const [x,y]=run.series.at(-1)
  run.delta=y-x;runs.push(run)
 }
 const mean=runs.reduce((v,r)=>v+r.delta,0)/reps
 const agree=runs.filter(r=>r.delta*plan.sign>0).length,ties=runs.filter(r=>r.delta===0).length
 const verdict=ties===reps?'Nessuna differenza finale':agree===reps?'Direzione prevista in ogni coppia':!agree&&!ties?'Direzione opposta in ogni coppia':'Esiti discordanti o parzialmente nulli'
 const transient=runs.filter(r=>r.delta===0&&r.series.some(([x,y])=>x!==y)).length
 const difference=transient?' · scarti temporanei in '+transient+' coppie con esito finale pari':''
 return {runs,mean,agree,ties,verdict:verdict+difference}
}

// Confronto di settori di 10 × 10 celle su due carte archiviate.
const habitats47=['Mare','Fiume','Ghiaccio','Neve','Bosco','Suolo arido','Prato','Cenere']
function sites47(w,from,to){
 const width=w.scale*40,height=w.scale*25,first=w.planet.frames[from],last=w.planet.frames[to]
 const sites=[]
 for(let y=0;y<height;y+=10)for(let x=0;x<width;x+=10){
  const before=Array(8).fill(0),after=Array(8).fill(0)
  let changed=0
  for(let j=y;j<Math.min(y+10,height);j++)for(let i=x+j*width;i<x+j*width+10;i++){
   const a=first.data.charCodeAt(i)&7,b=last.data.charCodeAt(i)&7
   before[a]++;after[b]++;changed+=a!==b
  }
  const gone=before.map((n,k)=>after[k]===0&&n>=8?n:0)
  const loss=Math.max(...gone),type=loss?gone.indexOf(loss):before.indexOf(Math.max(...before))
  sites.push({x,y,key:x+y*width,from,to,changed,type,loss,before,after})
 }
 // Priorità alle trasformazioni che hanno interessato una comunità censita.
 const byKey=new Map(sites.map(s=>[s.key,s]))
 for(const site of sites){site.early={};site.late={}}
 for(const [index,field] of [[from,'early'],[to,'late']]){
  for(const [k,cells] of Object.entries(w.guide.frames[index].cells))for(const i of cells){
   const counts=byKey.get(i-i%width%10-Math.floor(i/width)%10*width)[field]
   counts[k]=(counts[k]||0)+1
  }
 }
 for(const s of sites){
  s.absent=Object.keys(s.early).filter(k=>!s.late[k])
  const rich=Object.keys(s.early).length
  s.score=(s.loss?500:0)+Math.min(10,rich)*15+Math.min(5,s.absent.length)*18+s.before[4]*.45+s.changed*.25+s.loss*.15
 }
 return sites.sort((a,b)=>b.score-a.score||a.key-b.key)
}
function scene47(w,site,index){
 const width=w.scale*40,frame=w.guide.frames[index],map=w.planet.frames[index]
 const points={},counts={}
 for(const [code,cells] of Object.entries(frame.cells))for(const i of cells){
  const x=i%width-site.x,y=Math.floor(i/width)-site.y
  if(x<0||x>=10||y<0||y>=10)continue
  counts[code]=(counts[code]||0)+1
  ;(points[i]??=[]).push(code)
 }
 const types={}
 for(const k of Object.keys(counts)){
  const sample=frame.samples[k]
  types[k]=k[0]==='R'?{hunter:!!w.book[sample.id].k}:{wood:w.herb.nodes[+k.slice(1)-1].wood,hue:+w.herb.records[sample].dna[2]}
 }
 return {width,day:frame.day,site,points,counts,map,types}
}

function guideWorld(seed=6,map=1,scale=6,kind='ridge',choice=0,epochs=24){
 const w=herbWorld(seed,map,scale,kind,choice,epochs)
 w.guide={frames:[],links:[]}
 census44(w)
 init45(w)
 return w
}
function snapshot44(w){
 const cells={},samples={}
 for(const a of w.animals){
  const code='R'+(1+branch42(w,a.sp,w.book[a.id].origin39))
  ;(cells[code]??=[]).push(a.i)
 }
 for(const n of w.tree.nodes)if(n.n)samples['R'+(1+n.id)]=n.last
 for(const r of w.herb.records)if(r&&r.end===null){
  const code='V'+(1+r.branch)
  ;(cells[code]??=[]).push(r.i)
 }
 for(const n of w.herb.nodes)if(n.n)samples['V'+(1+n.id)]=n.rep
 return {day:w.t,cells,samples}
}
function link44(w,src,dst,type){
 if(!w.guide)return
 w.guide.pending.push([src,dst,type])
}
function census44(w){
 const g=w.guide,edges={}
 function code(u){
  if(typeof u==='string')return u
  const a=w.book[u]
  return 'R'+(1+branch42(w,a.sp,a.origin39))
 }
 for(const [a,b,type] of g.pending||[]){
  const key=code(a)+'/'+code(b)+'/'+type
  edges[key]=(edges[key]||0)+1
 }
 delete g.pending
 g.links.push(edges)
 if(w.planet.frames.at(-1).day===w.t){
  g.frames.push(snapshot44(w))
  if(w.natural)observe45(w,g.frames.length-1)
 }
}
function changes44(a,b,code){
 const past=new Set(a.cells[code]),now=new Set(b.cells[code])
 let kept=0
 for(const i of now)if(past.has(i))kept++
 return {past,now,kept,gain:now.size-kept,loss:past.size-kept}
}
function network44(g,from,to,code){
 const total={}
 for(let d=from;d<=to;d++)for(const [key,n] of Object.entries(g.links[d])){
  const [a,b]=key.split('/')
  if(!code||a===code||b===code)total[key]=(total[key]||0)+n
 }
 return Object.entries(total).map(([key,n])=>[...key.split('/'),n]).sort((a,b)=>b[3]-a[3])
}

function herbWorld(seed=6,map=1,scale=6,kind='ridge',choice=0,epochs=24){
 const m=treeWorld(seed,map,scale,kind,choice,epochs)
 m.herb={records:[null],nodes:[],index:{},names:{},history:[],events:[],visits:0,carried:0}
 Object.assign(m.morph.rules,{mutation43:12,match43:true,selection43:true,bees43:24})
 setBees(m,24)
 for(let i=0;i<N;i++){
  const a=m.flora.plants[i],b=m.forest.wood[i]
  if(a)root43(m,a,i,false)
  if(b)root43(m,b,i,true)
 }
 tally43(m)
 return m
}
function root43(m,a,i,wood,seed=null){
 const h=m.herb,c=m.cells[i],mother=h.records[seed?.mom],father=h.records[seed?.dad]
 const k=mother?.k??(wood?(c.z>1200?4:c.near||c.moist>.8?6:5):a.gene>.5?(c.near?3:0):(c.tree?2:1))
 const dna=seed?.dna??flora43[k][2],form=dna.slice(0,2)
 const key=k+'/'+form
 let id=h.index[key]
 // Un tratto ricombinato deve ricomparire nel discendente radicato.
 if(id==null&&mother&&mother.dna.slice(0,2)!==form)id=mother.branch
 if(id==null){
  id=h.nodes.length;h.index[key]=id
  const [common,name]=flora43[k],parent=mother?.branch??null
  const n={id,key,k,wood,day:m.t,parent,common:mother?common+' · '+form:common,
   name:mother?name.split(' ')[0]+' '+['lati','tenui','brevi','longi'][+dna[0]]+['folia','lobata','pinna','dentata'][+dna[1]]:name,
   first:h.records.length,rep:h.records.length,n:0,peak:0,seeds:0,end:null,visits:0}
  h.nodes.push(n);h.events.push({day:m.t,type:mother?'ramo':'radice',id})
 }
 const r={id:h.records.length,k,i,day:m.t,dna,branch:id,mom:mother?.id??0,dad:father?.id??0,via:seed?.via??'fondatore',gen:mother?1+Math.max(mother.gen,father?.gen??0):0,mut:seed?.mut??-1,age:a.age,end:null}
 h.records.push(r);a.bot=r.id
 if(m.guide&&seed){
  if(r.via==='uccello')link44(m,'uccelli','V'+(id+1),'dispersione')
  if(r.via==='bombo')link44(m,'bombi','V'+(id+1),'impollinazione')
  if(father)link44(m,'V'+(1+father.branch),'V'+(1+mother.branch),'polline')
 }
}
function embryo43(m,mom,dad,via,salt){
 const h=m.herb,x=h.records[mom],y=h.records[dad],rng={s:hash(salt^m.seed^Math.imul(m.t,19477))}
 const bits=Array.from(x.dna,(v,j)=>y&&rnd(rng)<.5?y.dna[j]:v)
 const mut=rnd(rng)*100<m.morph.rules.mutation43?Math.floor(rnd(rng)*6):-1
 if(mut>=0)bits[mut]=String((+bits[mut]+1+Math.floor(rnd(rng)*(limits43[mut]-1)))%limits43[mut])
 return {mom,dad,via,dna:bits.join(''),mut}
}
function tally43(m){
 const h=m.herb
 for(const n of h.nodes){n.n=n.seeds=n.bloom=n.fruit=0;n.best=-1}
 let born=0,hybrids=0,mutants=0,trees=0,alive=0
 function count(a,i,wood){
  if(!a.bot)root43(m,a,i,wood)
  const r=h.records[a.bot],n=h.nodes[r.branch]
  r.seen=m.t;r.age=a.age;r.bloom=!!a.bloom;r.fruit=a.fruit||0
  alive++;trees+=+wood;n.n++;n.bloom+=+r.bloom;n.fruit+=r.fruit
  if(r.mom&&r.day===m.t){
   born++;mutants+=+(r.mut>=0)
   if(r.dad&&h.records[r.dad].branch!==h.records[r.mom].branch)hybrids++
  }
  const score=r.gen*100+(r.bloom?40:0)+(r.fruit?30:0)+(r.mut>=0?15:0)+Math.min(14,r.age)
  if(score>n.best){n.rep=r.id;n.best=score}
 }
 function seed(b){if(b?.embryo)h.nodes[h.records[b.embryo.mom].branch].seeds++}
 for(let i=0;i<N;i++){
  if(m.flora.plants[i])count(m.flora.plants[i],i,false)
  if(m.forest.wood[i])count(m.forest.wood[i],i,true)
  seed(m.flora.bank[i]);seed(m.forest.log[m.forest.bank[i]])
 }
 for(const r of h.records)if(r&&r.end===null&&r.seen!==m.t)r.end=m.t
 for(const n of h.nodes){
  if(!n.n&&n.end===null){n.end=m.t;h.events.push({day:m.t,id:n.id,type:'assenza'})}
  if(n.n&&n.end!==null){n.end=null;h.events.push({day:m.t,id:n.id,type:'ritorno'})}
  n.peak=Math.max(n.peak,n.n)
 }
 const daily={day:m.t,alive,trees,born,hybrids,mutants,visits:h.visits,carried:h.carried,counts:h.nodes.map(n=>n.n)}
 if(h.history.at(-1)?.day===m.t)h.history.pop()
 h.history.push(daily)
}

function treeWorld(seed=6,map=1,scale=6,kind='ridge',choice=0,epochs=24){
 const m=museumWorld(seed,map,scale,kind,choice,epochs)
 m.tree={nodes:[],owner:{},names:{},events:[],history:[]}
 treeDay42(m)
 return m
}
function branch42(m,sp,u){
 const a=m.tree.owner[sp]
 return a?.[u]??a?.base
}
function historical42(w,sp,u,day){
 let n=w.tree.nodes[branch42(w,sp,u)]
 while(n&&n.day>day)n=w.tree.nodes[n.parent]
 return n?.id
}
function title42(w,node){return w.tree.names[node.key]?.name||node.binomial}
function rename42(w,id,text){
 const node=w.tree.nodes[id],name=text.trim().normalize('NFC').replace(/\s+/g,' ')
 if(!node||node.parent===null)throw Error('Seleziona un ramo emerso nella simulazione.')
 if(name&&!/^\p{L}[\p{L}\p{M} ’'-]{1,39}$/u.test(name))throw Error('Usa da 2 a 40 caratteri fra lettere, spazi, apostrofi e trattini.')
 const key=name.toLocaleLowerCase('it')
 if(name&&(w.eco.catalog.some(s=>s.name.toLowerCase()===key)||w.tree.nodes.some(n=>n.binomial.toLowerCase()===key||n!==node&&title42(w,n).toLocaleLowerCase('it')===key)))throw Error('Nome già presente nel catalogo.')
 if(name)w.tree.names[node.key]={name,day:w.t}
 else delete w.tree.names[node.key]
}
function common42(nodes,a,b){
 const ancestry=new Set()
 for(let n=nodes[a];n;n=nodes[n.parent])ancestry.add(n.id)
 for(let n=nodes[b];n;n=nodes[n.parent])if(ancestry.has(n.id))return n
 return null
}
function treeDay42(m){
 const h=m.tree,day=m.t,d=m.divergence.history.at(-1),nodes=h.nodes
 function create(sp,parent,origins,gap){
  const id=nodes.length,base=m.museum.records[sp].name
  const code=(id+1).toString(16).split('').map(v=>['al','ber','cor','del','eri','fal','gar','hel','iri','lor','mir','nor','ori','pel','qua','ros'][parseInt(v,16)]).join('')
  let genus=parent?.genus??base.split(' ')[0],family=parent?.family??genus+'idae'
  if(parent&&gap>=.45)genus='Neo'+code+'therium'
  if(parent&&gap>=.65)family=genus+'idae'
  const binomial=parent?genus+' '+code+'ensis':base
  const key=parent?parent.key+'|'+day+':'+origins.join('.'):'S'+sp
  const n={id,sp,parent:parent?.id??null,key,binomial,genus,family,origins,day,gap,n:0,peak:0,end:null,first:null,last:null,series:[],peakDay:day,flow:0,compatible:false}
  nodes.push(n)
  h.events.push({day,id,type:parent?'scissione':'fondazione'})
  return n
 }
 for(const t of Object.values(m.museum.records))if(!h.owner[t.sp]){
  const n=create(t.sp,null,[],0)
  h.owner[t.sp]={base:n.id}
 }
 if(d.day===day){
  for(const label of d.labels)if(label.confirmed){
   const sp=label.sp
   const parents=new Set(label.parts.flat().map(u=>branch42(m,sp,u)))
   for(const id of parents){
    const parent=nodes[id]
    if(!parent)continue
    const parts=label.parts.map(xs=>xs.filter(u=>branch42(m,sp,u)===id)).filter(xs=>xs.length)
    if(parts.length<2)continue
    const size=xs=>m.animals.filter(a=>a.sp===sp&&xs.includes(m.book[a.id].origin39)).length
    parts.sort((a,b)=>size(b)-size(a)||a[0]-b[0])
    const main=parts.shift()
    for(const xs of parts){
     const rows=d.pairs.filter(e=>e.sp===sp&&(xs.includes(e.u)&&main.includes(e.v)||xs.includes(e.v)&&main.includes(e.u)))
     if(!rows.length)continue
     const n=create(sp,parent,xs,Math.min(...rows.map(e=>e.gap)))
     for(const u of xs)h.owner[sp][u]=n.id
    }
   }
  }
  const connected=new Set()
  for(const e of d.pairs)if(e.expected>0){
   const u=branch42(m,e.sp,e.u),v=branch42(m,e.sp,e.v)
   if(u!==v){connected.add(u);connected.add(v)}
  }
  for(const n of nodes){
   const ok=connected.has(n.id)
   if(ok&&!n.compatible)h.events.push({day,id:n.id,type:'compatibilità'})
   n.compatible=ok
  }
 }
 const groups=nodes.map(()=>[])
 for(const a of m.animals){
  const r=m.book[a.id],id=branch42(m,a.sp,r.origin39)
  groups[id].push(a)
  if(r.day===day&&r.father){
   const father=branch42(m,a.sp,m.book[r.father].origin39)
   if(father!==id){
    nodes[id].flow++;nodes[father].flow++
    h.events.push({day,id,type:'incrocio',father,child:a.id})
   }
  }
 }
 for(const n of nodes){
  const group=groups[n.id]
  if(!group.length){
   if(n.end===null){if(n.parent!==null&&n.series.at(-1)?.day!==n.last.day)n.series.push(n.last);n.end=day;h.events.push({day,id:n.id,type:'scomparsa'})}
   n.n=0;continue
  }
  if(n.end!==null){h.events.push({day,id:n.id,type:'ritorno'});n.end=null}
  n.n=group.length;if(n.n>n.peak){n.peak=n.n;n.peakDay=day}
  const a=group.reduce((x,y)=>y.gen>x.gen||x.gen===y.gen&&y.age>x.age?y:x)
  n.last={id:a.id,day,i:a.i,v:{...phenotype(m,a,true,undefined,a.age),shape:a.shape*100,diet:a.diet*100}}
  if(n.parent!==null){
   const frame=m.planet.frames.length-1,cells=group.map(a=>a.i)
   Object.assign(n.last,{frame,cells,lineages:new Set(group.map(a=>a.root)).size,forms:new Set(group.map(a=>m.book[a.id].dna)).size,
    wood:cells.reduce((v,i)=>v+Number(m.cells[i].tree),0),z:Math.round(cells.reduce((v,i)=>v+m.cells[i].z,0)/n.n)})
   if(!n.first||m.planet.frames[frame].day===day)n.series.push(n.last)
  }
  if(!n.first){
   n.first=n.last
   const parent=nodes[n.parent]
   n.changes=parent?Object.keys(parts21).filter(k=>m.book[parent.last.id].dna[keys22.indexOf(k)]!==m.book[n.first.id].dna[keys22.indexOf(k)]):[]
  }
 }
 if(!day||day%6===0)h.history.push({day,counts:nodes.map(n=>n.n)})
}
function newick42(w){
 const nodes=w.tree.nodes
 function render(n){
  const children=nodes.filter(c=>c.parent===n.id).sort((a,b)=>a.day-b.day)
  let cursor=n.end??w.t,sub="'"+title42(w,n).replaceAll("'","''")+"'"
  while(children.length){
   const date=children.at(-1).day,parts=[sub+':'+(cursor-date)]
   while(children.length&&children.at(-1).day===date)parts.push(render(children.pop()))
   sub='('+parts.join(',')+')';cursor=date
  }
  return sub+':'+(cursor-n.day)
 }
 return nodes.filter(n=>n.parent===null).map(n=>render(n)+';').join('\n')
}

function museumWorld(seed=6,map=1,scale=6,kind='ridge',choice=0,epochs=24){
 const m=divergenceWorld(seed,map,scale,kind,choice,epochs)
 m.museum={records:{},events:[]}
 museumDay41(m)
 return m
}
function name41(m,j){
 const species=m.eco.catalog[j]
 const stems=species.k?['Vulpor','Lycorn','Ferrav','Noctiv','Silvav','Rupiv']:['Lepor','Sylvan','Herbiv','Saltor','Prativ','Dendror']
 const endings=['ella','odon','opsis','therium','iscus','inus']
 const tags=['aureus','nemoralis','argenteus','rubescens','montanus','longipes','umbratilis','litoralis','borealis','maculatus','silvestris','varius']
 const n=(hash(m.seed)%432+j*97)%432
 return stems[n%6]+endings[Math.floor(n/6)%6]+' '+tags[Math.floor(n/36)]
}
// I reperti storici conservano il fenotipo del giorno e posizioni su griglia originale.
function museumDay41(m){
 const h=m.museum,buckets=new Map()
 for(const a of m.animals){
  if(!buckets.has(a.sp))buckets.set(a.sp,[])
  buckets.get(a.sp).push(a)
 }
 const frame=m.planet.frames.length-1,day=m.t
 for(const [sp,group] of buckets){
  const taxon=h.records[sp]??={sp,name:name41(m,sp),first:day,peak:0,peakDay:day,series:[],last:null,absent:null}
  if(taxon.absent!==null){
   h.events.push({day,sp,type:'ritorno'});taxon.absent=null
  }else if(!taxon.last)h.events.push({day,sp,type:'comparsa'})
  if(group.length>taxon.peak){taxon.peak=group.length;taxon.peakDay=day}
  const a=group.reduce((best,a)=>a.gen>best.gen||a.gen===best.gen&&a.age>best.age?a:best)
  const v={...phenotype(m,a,true,undefined,a.age),shape:a.shape*100,diet:a.diet*100}
  const cells=group.map(x=>x.i),lineages=new Set(group.map(x=>x.root)).size
  const shot={day,frame,id:a.id,i:a.i,v,cells,lineages,forms:new Set(group.map(x=>m.book[x.id].dna)).size,
   wood:cells.reduce((n,i)=>n+Number(m.cells[i].tree),0),z:Math.round(cells.reduce((n,i)=>n+m.cells[i].z,0)/cells.length)}
  taxon.last=shot
  if(m.planet.frames[frame].day===day||!taxon.series.length||h.events.at(-1)?.day===day&&h.events.at(-1).sp===sp)taxon.series.push(shot)
 }
 for(const t of Object.values(h.records))if(!buckets.has(t.sp)&&t.absent===null){
  t.absent=day
  if(t.series.at(-1).day!==t.last.day)t.series.push(t.last)
  h.events.push({day,sp:t.sp,type:'scomparsa'})
 }
}

function divergenceWorld(seed=6,map=1,scale=6,kind='ridge',choice=0,epochs=24){
 const m=rangeWorld(seed,map,scale,kind,choice)
 m.divergence={epochs,pools:{},trials:[],history:[],candidates:[],splits:[]}
 Object.assign(m.morph.rules,{barrier40:75,sterility40:75})
 for(const a of m.animals)markers40(m,a)
 sample40(m)
 return m
}
function markers40(m,a,mother,father){
 const d=m.divergence,r=m.book[a.id],rng={s:hash(m.seed^Math.imul(a.id,59021))}
 if(!mother){
  const key=a.sp+'/'+r.origin39
  if(!d.pools[key]){
   const src={s:hash(m.seed^Math.imul(a.sp+1,23117))}
   const hap=()=>Array.from({length:15},()=>+(rnd(src)<.5)).join('')
   let pool=Array.from({length:12},()=>[hap(),hap()])
   src.s=hash(src.s^Math.imul(r.origin39+2,72943))
   const pick=()=>meiosis23(pool[Math.floor(rnd(src)*12)],m.morph.cross,src).strand
   for(let j=0;j<d.epochs;j++)pool=Array.from({length:12},()=>[pick(),pick()])
   d.pools[key]=pool
  }
  r.mark40=d.pools[key][Math.floor(rnd(rng)*12)].slice()
  r.load40=0
 }else{
  const parents=[m.book[mother.id],m.book[father.id]]
  r.mark40=parents.map((p,k)=>Array.from(r.origin[k],(v,i)=>{
   const bit=p.mark40[+v][i]
   return !m.eco.frozen&&rnd(rng)<m.morph.rate/1500?String(1-bit):bit
  }).join(''))
  r.load40=clip((gap40(...parents)-.20)/.37)
 }
}
function dose40(r,j){return (+r.mark40[0][j]+ +r.mark40[1][j])/2}
function gap40(a,b){
 let sum=0
 for(let j=0;j<15;j++)sum+=Math.abs(dose40(a,j)-dose40(b,j))
 return sum/15
}
function fertility40(r,g){return 1-r.load40*g.sterility40/100}
function trial40(m,a,b){
 const x=m.book[a.id],y=m.book[b.id],g=m.morph.rules,d=gap40(x,y)
 const accept=acceptance40(d,g),fertile=fertility40(x,g)*fertility40(y,g)
 const rng={s:hash(m.seed^Math.imul(a.id,5939)^Math.imul(b.id,15787)^Math.imul(m.t,39827))}
 const result=rnd(rng)>=accept?'barriera':rnd(rng)>=fertile?'ipofertilità':'compatibili'
 const e={day:m.t,sp:a.sp,i:a.i,mother:a.id,father:b.id,u:x.origin39,v:y.origin39,d,accept,fertile,result,born:0}
 m.divergence.trials.push(e)
 return e
}
function acceptance40(d,g){return 1-clip((d-.22)/.32*g.barrier40/100)}
// Censimento virtuale degli adulti. Nessun consumo di numeri casuali.
function assay40(x,y,g){
 let tested=0,total=0
 function compare(a,b){
  for(const f of a.F)for(const m of b.M){
   tested++;total+=acceptance40(gap40(f,m),g)*fertility40(f,g)*fertility40(m,g)
   if(x===y&&total>0)return // per la riproduzione interna conta solo la presenza
  }
 }
 compare(x,y);if(x!==y)compare(y,x)
 return {tested,expected:tested?total/tested:null}
}
function classify40(d,list,pairs,day){
 const labels=[]
 for(const sp of new Set(list.map(p=>p.sp))){
  const viable=list.filter(p=>p.sp===sp&&p.n>=3&&p.internal>0).map(p=>p.u).sort((a,b)=>a-b)
  if(viable.length<2)continue
  const remaining=new Set(viable),parts=[]
  for(const u of viable){
   if(!remaining.delete(u))continue
   const component=[u]
   for(const v of component)for(const pair of pairs){
    if(pair.sp!==sp||!(pair.expected>0)||pair.u!==v&&pair.v!==v)continue
    const other=pair.u===v?pair.v:pair.u
    if(remaining.delete(other))component.push(other)
   }
   parts.push(component.sort((a,b)=>a-b))
  }
  if(parts.length<2)continue
  const code=JSON.stringify(parts)
  const prior=d.history.at(-1)?.labels.find(l=>l.sp===sp&&l.code===code)
  const label={sp,parts,code,since:prior?.since??day,confirmed:false}
  label.confirmed=day-label.since>=12
  if(label.confirmed&&!prior?.confirmed)d.splits.push({...label,day})
  labels.push(label)
 }
 return labels
}

function sample40(m){
 const d=m.divergence,groups={}
 for(const a of m.animals){
  const r=m.book[a.id],u=r.origin39
  if(u<0)continue
  const p=groups[a.sp+'/'+u]??={sp:a.sp,u,n:0,F:[],M:[],mean:Array(15).fill(0)}
  if(r.progress>=10*r.mat)p[r.sex].push(r)
  p.n++;for(let j=0;j<15;j++)p.mean[j]+=dose40(r,j)
 }
 const list=Object.values(groups)
 for(const p of list){p.mean=p.mean.map(v=>v/p.n);p.internal=assay40(p,p,m.morph.rules).expected}
 const pairs=[]
 for(const x of list)for(const y of list)if(x.sp===y.sp&&x.u<y.u){
  const gap=x.mean.reduce((s,v,j)=>s+Math.abs(v-y.mean[j]),0)/15
  const row={sp:x.sp,u:x.u,v:y.u,n:x.n,k:y.n,gap,...assay40(x,y,m.morph.rules)}
  pairs.push(row)
 }
 d.history.push({day:m.t,pairs,labels:classify40(d,list,pairs,m.t)})
 // Una separazione provvisoria richiede prove ripetute e riproduzione interna.
 const ts=d.trials.filter(e=>e.day>m.t-30)
 for(const p of pairs){
  if(p.gap<.35||Math.min(p.n,p.k)<3)continue
  const local=z=>ts.some(e=>e.sp===p.sp&&e.u===z&&e.v===z&&e.born)
  const between=ts.filter(e=>e.sp===p.sp&&Math.min(e.u,e.v)===p.u&&Math.max(e.u,e.v)===p.v)
  if(new Set(between.map(e=>e.mother+'/'+e.father)).size<2||between.some(e=>e.result==='compatibili'))continue
  if(local(p.u)&&local(p.v)&&!d.candidates.some(e=>e.sp===p.sp&&e.u===p.u&&e.v===p.v))
   d.candidates.push({...p,day:m.t,attempts:between.length})
 }
}

function rangeWorld(seed=6,map=1,scale=6,kind='ridge',choice=0){
 const count=choice||({4:1,6:2,8:2,10:3,12:4}[scale]||1)
 const m=planetWorld(seed,map,scale,kind,count)
 m.planet.frames[0].havens=[]
 m.range={choice,links:[],journeys:[],contacts:[],mix:[],history:[],shelter:Array(N).fill(0),gradient:[],guides:{},zones:m.culture.lands.map((v,k)=>v>=24?k:-1).filter(k=>k>=0)}
 Object.assign(m.morph.rules,{seek39:true,travel39:true})
 for(const a of m.animals)born39(m,a)
 routes39(m)
 return m
}
function born39(m,a,parent,father){
 const z=m.culture.zone[a.i],r=m.book[a.id]
 r.origin39=parent?m.book[parent.id].origin39:z
 a.track39={i:a.i,day:m.t,last:z,start:a.i,trail:[],long:false}
 if(father){
  const u=r.origin39,v=m.book[father.id].origin39
  if(u>=0&&v>=0&&u!==v)m.range.mix.push({day:m.t,i:a.i,id:a.id,sp:a.sp,u,v})
 }
}
// Fronte multiplo dalle terre di origine. Ogni incontro conserva un percorso testimone.
function routes39(m){
 const h=m.range,z=m.culture.zone,C=m.cells,core=new Set(h.zones)
 const owner=new Int32Array(N).fill(-1),parent=new Int32Array(N).fill(-1),queue=[],pairs=new Map()
 const chain=i=>{const a=[];while(i>=0){a.push(i);i=parent[i]}return a}
 for(let i=0;i<N;i++)if(core.has(z[i])&&usable32(C[i])){queue.push(i);owner[i]=z[i]}
 for(const i of queue)for(const j of vicini[i]){
  if(!usable32(C[j]))continue
  if(owner[j]===-1){owner[j]=owner[i];parent[j]=i;queue.push(j)}
  else if(owner[i]<owner[j]){
   const u=owner[i],v=owner[j],key=u+'/'+v
   if(!pairs.has(key))pairs.set(key,{u,v,path:chain(i).reverse().concat(chain(j))})
  }
 }
 for(const l of h.links)if(!l.end){
  const k=l.u+'/'+l.v,now=pairs.get(k)
  if(!now)l.end=m.t
  else{
   if(l.path.some(i=>!usable32(C[i]))){l.end=m.t;continue}
   pairs.delete(k)
  }
 }
 h.links.push(...Array.from(pairs.values(),l=>({...l,day:m.t,end:0})))
 h.guides={}
 for(const l of h.links)if(!l.end)for(const side of [l.u,l.v]){
  const path=side===l.u?l.path:l.path.slice().reverse(),g=h.guides[side]??={}
  const q=[path[0]]
  for(let k=0;k<path.length;k++)g[path[k]]=Math.min(g[path[k]]??Infinity,path.length-1-k)
  for(const i of q)if(g[i]<path.length+8)for(const j of vicini[i]){
   if(z[j]===side&&usable32(C[j])&&g[j]==null){g[j]=g[i]+1;q.push(j)}
  }
 }
}
function dawn39(m){
 const h=m.range,C=m.cells,q=[],cold=m.planet.era===1
 const ash=C.reduce((n,c)=>n+(c.ash>0),0)
 if(m.t%6===0||m.planet.ash.length||ash!==h.ashCount||ash)routes39(m)
 h.ashCount=ash
 h.gradient=Array(N).fill(-1)
 for(let i=0;i<N;i++){
  const c=C[i]
  h.shelter[i]=cold&&usable32(c)&&c.ice38<.16&&c.temp>0&&c.food>.16?h.shelter[i]+1:0
  if(h.shelter[i]>=4){q.push(i);h.gradient[i]=0}
 }
 for(const i of q)for(const j of vicini[i])if(h.gradient[j]<0&&usable32(C[j])){
  h.gradient[j]=h.gradient[i]+1;q.push(j)
 }
}
function bias39(m,a,i,j){
 const h=m.range,g=m.morph.rules,t=a.track39,guide=h.guides[t.last]
 if(g.travel39&&guide?.[i]!=null&&hash(a.id^m.seed)%3===0)
  return 1.65*clip(guide[i]-(guide[j]??guide[i]+1),-1,1)
 if(g.seek39&&h.gradient[i]>0&&h.gradient[j]>=0&&(m.cells[i].ice38>.08||m.cells[i].temp<1||a.en<6))
  return 1.2*(h.gradient[i]-h.gradient[j])
 return 0
}
function census39(m,occ){
 const h=m.range,z=m.culture.zone,seen=new Set(h.contacts.map(e=>e.key))
 let sheltered=0,far=0
 for(const a of m.animals){
  const t=a.track39,i=a.i,u=m.book[a.id].origin39,v=z[i]
  if(v<0&&t.last>=0&&t.trail.at(-1)!==i)t.trail.push(i)
  if(v>=0){
   if(t.last>=0&&v!==t.last)h.journeys.push({day:m.t,id:a.id,sp:a.sp,u:t.last,v,i,path:[t.start,...t.trail,i],forced:!!t.forced})
   t.start=i;t.last=v;t.trail=[];t.forced=false
  }
  if(h.shelter[i]>=4)sheltered++
  if(distance(t.i,i)>=Math.ceil(H*.1)){
   far++
   if(!t.long){t.long=true;h.journeys.push({day:m.t,id:a.id,sp:a.sp,i,from:t.i,span:distance(t.i,i)})}
  }
  if(u<0)continue
  for(const j of vicini[i]){
   const b=occ[j]
   if(!b||a.id>=b.id||a.sp!==b.sp)continue
   const w=m.book[b.id].origin39
   if(w<0||w===u)continue
   const key=[a.sp,Math.min(u,w),Math.max(u,w)].join('/')
   if(!seen.has(key)){seen.add(key);h.contacts.push({day:m.t,i,key,id:a.id,other:b.id,u,v:w,sp:a.sp})}
  }
 }
 h.history.push({day:m.t,bridges:h.links.filter(l=>!l.end).length,refuges:h.shelter.filter(v=>v>=4).length,sheltered,far,crossings:h.journeys.filter(e=>e.path).length,contacts:h.contacts.length,mix:h.mix.length})
}

function planetWorld(seed=6,map=1,scale=6,kind='ridge',count=6){
 const m=strataWorld(seed,map,scale,kind),rng={s:hash(seed^38173)}
 const p=m.planet={plates:[],frames:[],notes:[],events:[],clock:0,sea:0,cold:0,era:0,vents:[],ash:[],revision:0}
 for(let k=0;k<count;k++){
  const theta=rnd(rng)*Math.PI*2
  if(count<6){
   const cols=count<=3?count:Math.ceil(count/2),rows=Math.ceil(count/cols)
   p.plates.push({x:(k%cols+.3+rnd(rng)*.4)*W/cols,y:(Math.floor(k/cols)+.3+rnd(rng)*.4)*H/rows,dx:count===1?0:Math.cos(theta),dy:count===1?0:Math.sin(theta)})
   continue
  }
  p.plates.push({x:(k%3+.25+rnd(rng)*.5)*W/3,y:(k>=3?1:0)*H/2+(.25+rnd(rng)*.5)*H/2,dx:Math.cos(theta),dy:Math.sin(theta)})
 }
 Object.assign(m.morph.rules,{drift38:100,climate38:-1,level38:0,volcano38:true,vent38:0,point38:-1})
 // Profondità crescente a partire dalla riva.
 const q=[]
 m.cells.forEach((c,i)=>{
  c.bed38=c.sea?null:c.z;c.lift38=0;c.lava38=0;c.ice38=0
  if(!c.sea&&c.near)q.push(i)
 })
 for(const i of q)for(const j of vicini[i]){
  const c=m.cells[j]
  if(c.bed38===null){c.bed38=Math.max(-1200,Math.min(0,m.cells[i].bed38)-Math.round(155/scale));q.push(j)}
 }
 m.cells.forEach((c,i)=>{c.bed38??=-1200;c.plate38=plate38(p,i).id})
 frame38(m)
 return m
}
function plate38(p,i){
 const x=i%W,y=i/W|0,X=x+H*.026*Math.sin(y*17/H+x*6/W),Y=y+H*.024*Math.cos(x*24/W-y*6/H)
 let id=-1,next=-1,a=Infinity,b=Infinity
 for(let k=0;k<p.plates.length;k++){
  const r=p.plates[k],d=(r.x-X)**2+(r.y-Y)**2
  if(d<a){b=a;next=id;a=d;id=k}else if(d<b){b=d;next=k}
 }
 if(next<0)return {id,u:p.plates[0],v:p.plates[0],edge:0,stress:0}
 const u=p.plates[id],v=p.plates[next],dx=v.x-u.x,dy=v.y-u.y
 const edge=clip(1-(Math.sqrt(b)-Math.sqrt(a))/(H*.16))
 return {id,u,v,edge,stress:edge*((u.dx-v.dx)*dx+(u.dy-v.dy)*dy)/Math.max(1,Math.hypot(dx,dy))}
}
function planetDay38(m){
 const p=m.planet,g=m.morph.rules,C=m.cells
 p.ash=[]
 const step=m.t%6===0,eruption=g.vent38===m.t||g.volcano38&&m.t%30===0
 if(!step&&!eruption)return
 const prev=p.era,oldSea=p.sea
 if(step){
  p.era=g.climate38<0?[0,1,2,3][Math.floor(m.t/24)%4]:g.climate38
  p.cold=[0,-16,1,6][p.era]
  p.sea=g.level38+[0,-135,15,105][p.era]
 }
 const speed=step&&p.plates.length>1?g.drift38*.01:0
 p.clock+=speed
 for(const u of p.plates){
  u.x+=speed*u.dx*H*.004;u.y+=speed*u.dy*H*.004
  if(u.x<W*.04||u.x>W*.96)u.dx=-u.dx
  if(u.y<H*.04||u.y>H*.96)u.dy=-u.dy
  u.x=clip(u.x,W*.04,W*.96);u.y=clip(u.y,H*.04,H*.96)
 }
 let summit=-1,score=-Infinity,raised=0,rift=0
 const bed=C.map(c=>c.bed38)
 for(let i=0;i<N;i++){
  const c=C[i]
  if(c.rim)continue
  const {id,u,v,edge,stress}=plate38(p,i)
  c.plate38=id
  if(speed){
   const f=edge*.5,d=speed*H*.004
   const x=clip(i%W-d*(u.dx*(1-f)+v.dx*f),0,W-1),y=clip((i/W|0)-d*(u.dy*(1-f)+v.dy*f),0,H-1)
   const j=Math.floor(x)+W*Math.floor(y),a=x%1,b=y%1
   const h=k=>C[k]&&!C[k].rim?bed[k]:bed[i]
   c.bed38=(1-b)*((1-a)*h(j)+a*h(j+1))+b*((1-a)*h(j+W)+a*h(j+W+1))
   const delta=stress*speed*(stress>0?62:37)
   c.lift38=clip(c.lift38+delta,-1300,2450)
   if(delta>5)raised++
   if(delta< -5)rift++
  }
  if(eruption){
   const rank=Math.abs(stress)+hash(i^m.seed^Math.imul(m.t,17491))/4294967296*.33
   if(rank>score){score=rank;summit=i}
  }
 }
 if(eruption){
  if(g.vent38===m.t&&C[g.point38]&&!C[g.point38].rim)summit=g.point38
  const radius=H*.055
  p.vents.push({day:m.t,i:summit})
  for(let i=0;i<N;i++){
   const c=C[i],r=Math.hypot(i%W-summit%W,(i/W|0)-(summit/W|0))/radius
   if(c.rim||r>1.3)continue
   c.lava38+=Math.round(960*Math.max(0,1-r)**1.5)
   c.ash=Math.max(c.ash,8);pasture(m,c,0)
   if(!p.ash.includes(sector37(i)))p.ash.push(sector37(i))
  }
 }
 const wet=C.map(c=>c.water)
 let low=Infinity,sink=0
 C.forEach((c,i)=>{
  if(c.rim)return
  const h=c.bed38+c.lift38+c.lava38-p.sea
  c.z=Math.round(clip(h,0,5500))
  if(h<low){low=h;sink=i}
 })
 if(!C.some(c=>!c.z))C[sink].z=0
 drain38(m,true)
 p.revision++
 let flooded=0,emerged=0,moved=0,dead=0
 C.forEach((c,i)=>{
  if(c.water){
   if(!wet[i])flooded++
   c.snow=0;c.ice38=0;c.moist=1;c.tree=false;pasture(m,c,0)
   m.voles[i]=0;clearFlora(m,i);c.ash=0
   const wood=m.forest.wood[i],bank=m.forest.bank[i]
   for(const n of [wood?.node,bank])if(m.forest.log[n])m.forest.log[n].status='acqua'
   m.forest.wood[i]=null;m.forest.bank[i]=null
  }else if(wet[i]){emerged++;c.moist=.76}
 })
 const used=new Set(m.animals.map(a=>a.i))
 m.animals=m.animals.filter(a=>{
  if(!C[a.i].water&&!C[a.i].ash)return true
  const target=vicini[a.i].find(j=>usable32(C[j])&&!used.has(j))
  if(target!=null){if(a.track39)a.track39.forced=true;a.i=target;used.add(target);moved++;return true}
  retire(m,a,C[a.i].water?'sommersione':'eruzione');m.death[a.k]++;dead++;return false
 })
 p.events.push({day:m.t,era:p.era,change:prev!==p.era,sea:p.sea,delta:p.sea-oldSea,raised,rift,flooded,emerged,moved,dead,vent:eruption?summit:-1})
}
function frame38(m){
 const p=m.planet,C=m.cells,tiles=new Uint16Array(N)
 let land=0,ice=0,forest=0,zmax=0,temp=0
 C.forEach((c,i)=>{
  const glacial=c.ice38>=.16
  land+=!c.water;ice+=glacial;forest+=+c.tree;zmax=Math.max(zmax,c.z);temp+=c.temp
  const type=c.sea?0:c.river?1:c.ash?7:glacial?2:c.snow>.02?3:c.tree?4:c.moist<.22?5:6
  tiles[i]=256+type+8*c.plate38+64*Math.round(c.z/10)
 })
 let data=''
 for(let i=0;i<N;i+=4096)data+=String.fromCharCode(...tiles.subarray(i,i+4096))
 const count=m.eco.catalog.map((_,j)=>m.animals.filter(a=>a.sp===j).length)
 p.frames.push({...(m.range?{havens:m.range.shelter.flatMap((v,i)=>v>=4?[i]:[])}:{}),day:m.t,era:p.era,sea:p.sea,temp:Math.round(temp/N*10)/10,zmax,land,ice,forest,alive:m.animals.length,count,fossils:m.strata.history.at(-1)?.visible||0,sites:m.archive.ruins.length,data,plates:p.plates.map(u=>({...u}))})
}

const rocks37=['Limo','Arenaria','Argilla','Cenere']
function strataWorld(seed=6,map=1,scale=6,kind='ridge'){
 const m=archiveWorld(seed,map,scale,kind)
 m.strata={columns:{},layers:[null],bones:[],events:[],history:[],loose:[],buried:[]}
 Object.assign(m.morph.rules,{pulse37:0,severity37:75,deposit37:true,erosion37:true})
 return m
}
function pulse37(m,severity,delay=1){
 const g=m.morph
 tune22(m,g.rate,g.neutral,g.cross,{...g.rules,pulse37:m.t+delay,severity37:severity})
}
function sector37(i){return Math.floor(i%W/10)+Math.floor(i/W/10)*(W/10)}
function remains37(m,a,cause){
 const s=m.strata,c=m.cells[a.i]
 const q={id:a.id,i:a.i,sp:a.sp,root:a.root,day:m.t,cause,wet:c.moist,age:a.age,shape:a.shape,diet:a.diet}
 s.loose.push(q)
}
function catastrophe37(m){
 const s=m.strata,g=m.morph.rules
 if(m.t!==g.pulse37)return
 const seed=hash(m.seed^Math.imul(m.t,85471)),kill=id=>hash(seed^Math.imul(id,45289))%100<g.severity37
 const counts=()=>m.eco.catalog.map((_,j)=>m.animals.filter(a=>a.sp===j).length)
 const roots=new Set(m.animals.map(a=>a.root))
 const e={day:m.t,severity:g.severity37,before:counts(),roots:roots.size,dead:0}
 m.animals=m.animals.filter(a=>{
  if(!kill(a.id))return true
  retire(m,a,'catastrofe');m.death[a.k]++;e.dead++;return false
 })
 e.after=counts();e.lost=roots.size-new Set(m.animals.map(a=>a.root)).size
 e.extinct=e.before.map((v,j)=>v&&!e.after[j]?j:-1).filter(j=>j>=0)
 for(const c of m.cells)if(usable32(c)){
  const loss=c.food*.007*g.severity37
  c.food-=loss;if(m.soil.active)c.litter+=loss
 }
 s.events.push(e)
}
function geology37(m){
 const s=m.strata,g=m.morph.rules,globalAsh=m.t===g.pulse37
 const d={deaths:0,layers:0,eroded:0,burials:0,fossils:0,destroyed:0,visible:0,alive:m.animals.length,species:new Set(m.animals.map(a=>a.sp)).size}
 const batch=new Map()
 for(const q of s.loose){
  if(q.day===m.t)d.deaths++
  const key=sector37(q.i)
  if(!batch.has(key))batch.set(key,[])
  batch.get(key).push(q)
 }
 if(m.t%6===0||globalAsh||m.planet?.ash.length){
  const retained=[]
  for(let y=0;y<H;y+=10)for(let x=0;x<W;x+=10){
   const key=sector37(y*W+x),rng={s:hash(m.seed^Math.imul(key,19013)^Math.imul(m.t,31469))}
   const i=Math.min(y+5,H-1)*W+x+5,c=m.cells[i]
   const col=s.columns[key]??={key,i,stack:[]},pile=col.stack,loose=batch.get(key)||[]
   const ash=globalAsh||m.planet?.ash.includes(key)
   if(!ash&&m.t%6){retained.push(...loose);continue}
   const erosionRoll=rnd(rng)
   if(!ash&&g.erosion37&&pile.length&&erosionRoll<.035+.15*(1-c.moist)){
    const layer=s.layers[pile.pop()];layer.lost=m.t;d.eroded++
    for(const n of layer.items){
     const f=s.bones[n];f.lost=m.t
     if(f.mature)d.destroyed++
    }
   }
   if(!g.deposit37||(!ash&&rnd(rng)>.4+.54*c.moist)){
    for(const q of loose)if(m.t-q.day<7)retained.push(q)
    continue
   }
   const layer={id:s.layers.length,key,day:m.t,rock:ash?3:c.moist<.42?1:c.moist>.76?2:0,items:[],lost:0}
   pile.push(layer.id);s.layers.push(layer);d.layers++
   for(const q of loose){
    const delay=m.t-q.day
    if(delay>10)continue
    const chance=(ash?.89:.28+.52*q.wet)*Math.exp(-delay/5)*(q.cause==='predazione'?.5:1)
    if(rnd(rng)>chance)continue
    const f={...q,n:s.bones.length,layer:layer.id,buried:m.t,quality:Math.round(100*clip(.32+.45*chance+.23*rnd(rng))),mature:0,lost:0}
    layer.items.push(f.n);s.bones.push(f);s.buried.push(f.n);d.burials++
   }
  }
  s.loose=retained
 }
 s.buried=s.buried.filter(n=>{
  const f=s.bones[n]
  if(f.lost)return false
  const stack=s.columns[s.layers[f.layer].key].stack
  if(m.t-f.buried>=10&&stack.at(-1)!==f.layer){
   f.mature=m.t;d.fossils++;return false
  }
  return true
 })
 d.visible=(s.history.at(-1)?.visible||0)+d.fossils-d.destroyed
 s.history.push(d)
}
function archiveWorld(seed=6,map=1,scale=6,kind='ridge'){
 const m=crisisWorld(seed,map,scale,kind)
 m.archive={ruins:[],wild:[],seeds:[],events:[],history:[]}
 Object.assign(m.morph.rules,{feral:true,reuse:true,relics:true,volunteer:true})
 return m
}
function ruin36(m,h){
 const a=m.archive,v=m.cells[h.i],history=m.crisis.sites[h.id]?.history||[]
 const works=m.niche.events.filter(e=>e.home===h.id).map(e=>e.key)
 const r={id:a.ruins.length+1,home:h.id,i:h.i,day:m.t,founder:h.founder,born:h.born,sp:h.sp,
  cause:v.ash?'Incendio':v.water?'Acqua':history.at(-1)?.stage===3?'Collasso':'Degrado',
  works,peak:history.reduce((n,x)=>Math.max(n,x.people),0),crop:m.mosaic.sites[h.id]?.crop||0,
  integrity:100,reused:0,when:0}
 a.ruins.push(r)
}
function seed36(m,key,i){
 const id=+key,crop=m.mosaic.sites[key]?.crop
 if(!m.morph.rules.volunteer||!crop||!usable32(m.cells[i]))return
 if(m.collective.dens[id].hp&&m.crisis.sites[id]?.stage!==3&&m.society.groups[id]?.members.length>=2)return
 m.archive.seeds.push({id:m.archive.seeds.length+1,home:id,i,crop,start:m.t,end:0,to:0,gain:0})
}
function release36(m,p,key){
 const g=m.morph.rules,a=m.archive,h=m.herd,work=m.niche.events[p.field],den=m.collective.dens[key]
 if(!g.feral||!p.feed||!p.ids.length||den.hp&&m.crisis.sites[key]?.stage!==3&&m.society.groups[key]?.members.length>=2)return
 const i=work.i,options=[i,...vicini[i]].filter(j=>usable32(m.cells[j])&&!m.niche.plots[j])
 if(!options.length)return
 options.sort((x,y)=>m.cells[y].food-m.cells[x].food)
 const ids=p.ids.splice(0)
 for(const j of ids)h.stock[j].escaped=m.t
 const mean=k=>ids.reduce((n,j)=>n+h.stock[j].traits[k],0)/ids.length
 a.wild.push({id:a.wild.length+1,home:+key,start:m.t,i:options[0],source:i,ids,founders:[...ids],sweet:mean(0),calm:mean(1),end:0,births:0,lean:0})
}
function wild36(m){
 const a=m.archive,stock=m.herd.stock,C=m.cells
 for(const p of a.wild){
  if(p.end)continue
  const rng={s:hash(m.seed^Math.imul(m.t,6089)^Math.imul(p.id,17939))}
  const here=C[p.i]
  if(!usable32(here)||m.niche.plots[p.i]||here.food<.14){
   const sites=vicini[p.i].filter(i=>usable32(C[i])&&!m.niche.plots[i])
   if(sites.length)p.i=sites.sort((x,y)=>C[y].food-C[x].food)[0]
  }
  const v=C[p.i],need=p.ids.length*.015
  const take=usable32(v)&&!m.niche.plots[p.i]?Math.min(v.food,need):0
  if(take){v.food-=take;if(m.soil.active)v.litter+=take}
  p.lean=take<need*.7?p.lean+1:0
  if(p.lean>=2||(m.t-p.start)%4===0&&m.t>p.start){
   const ranked=p.ids.map(id=>({z:stock[id],score:rnd(rng)-.65*stock[id].traits[1]-.3*stock[id].traits[0]})).sort((x,y)=>y.score-x.score)
   const deaths=Math.min(p.ids.length,p.lean>=2?2:1)
   for(const {z} of ranked.slice(-deaths))z.end=m.t
   p.ids=ranked.slice(0,ranked.length-deaths).map(o=>o.z.id)
   if(!p.lean&&ranked.length>=2){
    const parents=ranked.slice(0,2).map(o=>o.z)
    const pair=parents.map(z=>z.traits.map((_,k)=>clip(z.pair[+(rnd(rng)<.5)][k]+(!m.eco.frozen&&rnd(rng)*100<m.morph.rate?Math.round(20*rnd(rng)-10):0),0,100)))
    const z={id:stock.length,home:p.home,day:m.t,end:null,gen:1+Math.max(...parents.map(u=>u.gen)),parents:parents.map(u=>u.id),pair,traits:pair[0].map((x,k)=>(x+pair[1][k])/200),wild:p.id}
    stock.push(z);p.ids.push(z.id);p.births++
   }
  }
  if(!p.ids.length)p.end=m.t
 }
}
function archiveDay36(m){
 const a=m.archive,g=m.morph.rules,dens=m.collective.dens
 const d={patches:0,resown:0,ruins:0,reused:0,buried:0,colonies:0,wild:0,escaped:0,births:0,calm:0,initial:0}
 for(const p of a.seeds){
  if(p.end){if(p.to&&p.end===m.t)d.resown++;continue}
  const v=m.cells[p.i],traits=m.mosaic.crops[p.crop].traits
  if(!usable32(v)||m.niche.plots[p.i]||m.t-p.start>25+Math.floor(25*traits[1])){p.end=m.t;continue}
  const before=v.food
  if(v.temp>4&&v.snow<.1)pasture(m,v,clip(before+.03*v.moist*(1-before)*traits[0]*(v.regrowth??1)*m.config.growth*.01))
  p.gain+=v.food-before;d.patches++
 }
 for(const p of a.wild)if(!p.end){
  d.colonies++;d.wild+=p.ids.length
  if(p.start===m.t)d.escaped+=p.founders.length
  for(const id of p.ids){
   const z=m.herd.stock[id]
   d.calm+=z.traits[1];d.initial+=p.calm
   if(z.wild&&z.day===m.t)d.births++
  }
 }
 if(d.wild){d.calm/=d.wild;d.initial/=d.wild}else d.calm=d.initial=null
 for(const r of a.ruins){
  if(r.reused||!r.integrity)continue
  const cell=m.cells[r.i]
  if(r.day<m.t)r.integrity=Math.max(0,r.integrity-(cell.ash||cell.water?15:cell.tree?1.4:.8))
  if(!r.integrity){d.buried++;r.buried=m.t;continue}
  d.ruins++
  if(!g.reuse||!g.build||!usable32(cell)||m.t-r.day<3)continue
  let best=null,dist=Infinity
  for(const h of dens){
   if(!h?.hp||h.id===r.home||h.restored||h.hp>=6||!m.society.groups[h.id])continue
   const gap=dist30(r.i,h.i)
   if(gap<=4&&gap<dist){best=h;dist=gap}
  }
  if(!best)continue
  const artisan=m.society.groups[best.id].members.find(id=>m.book[id].progress>=10*m.book[id].mat)
  const worker=artisan&&m.animals.find(b=>b.id===artisan)
  if(!worker||worker.en<2||dist30(worker.i,r.i)>4)continue
  const gain=Math.min(6-best.hp,r.integrity*.018)
  if(gain<.3)continue
  worker.en-=.18;best.hp+=gain;best.restored=r.id;r.reused=best.id;r.when=m.t
  const target=m.niche.sites[best.id]??={}
  let saved=''
  for(const k of ['depot','fence']){
   if(!g.relics||!g[k]||target[k]||!r.works.includes(k))continue
   const event=m.niche.events.length
   target[k]={i:best.i,born:m.t,until:m.t+Math.ceil(r.integrity/8),event,total:0}
   m.niche.events.push({day:m.t,key:k,home:best.id,i:best.i,agent:artisan,food:0,fiber:0,end:0})
   saved=k;break
  }
  d.reused++;d.ruins--
  a.events.push({day:m.t,ruin:r.id,from:r.home,to:best.id,artisan,gain,saved})
 }
 a.history.push(d)
}
function crisisWorld(seed=6,map=1,scale=6,kind='ridge'){
 const m=mosaicWorld(seed,map,scale,kind)
 m.crisis={sites:{},history:[],events:[]}
 Object.assign(m.morph.rules,{shock35:0,end35:0,center35:-1,radius35:0,buffer35:false})
 return m
}
function shock35(m,kind,days,center=-1,radius=0){
 const g=m.morph
 tune22(m,g.rate,g.neutral,g.cross,{...g.rules,shock35:kind,end35:m.t+days,center35:center,radius35:radius})
}
function hit35(m,i){
 const g=m.morph.rules
 return g.center35<0||dist30(g.center35,i)<=g.radius35
}
function closed35(m,i,j){
 if(!m.crisis?.block)return false
 if(hit35(m,i)||hit35(m,j))return true
 const g=m.morph.rules,x=i%W,y=Math.floor(i/W),u=j%W-x,v=Math.floor(j/W)-y
 const a=g.center35%W-x,b=Math.floor(g.center35/W)-y,t=clip((a*u+b*v)/(u*u+v*v||1))
 return Math.hypot(a-u*t,b-v*t)<=g.radius35
}
function dawn35(m){
 const c=m.crisis,g=m.morph.rules,shock=m.t<=g.end35?g.shock35:0
 c.block=!!(shock&2)
 c.daily={shock,short:0,famine:0,collapsed:0,newCollapse:0,recovered:0,blocked:0,failed:0,imports:0,hungry:0,damage:0}
 if(shock&1)for(let i=0;i<N;i++){
  const v=m.cells[i]
  if(v.water||v.rim||v.ash||!hit35(m,i))continue
  const loss=v.food*.32
  v.food-=loss;c.daily.damage+=loss
  if(m.soil.active)v.litter+=loss
 }
}
function census35(m,live){
 const c=m.crisis,d=c.daily,dens=m.collective.dens
 for(const [key,store] of Object.entries(m.guild.stores)){
  const id=+key
  c.sites[id]??={id,stage:0,streak:0,idle:0,good:0,history:[],first:m.t}
 }
 for(const s of Object.values(c.sites)){
  const id=s.id,h=dens[id],store=m.guild.stores[id],food=store?.food||0
  if(!h.hp&&s.ended)continue
  const people=(m.society.groups[id]?.members||[]).map(i=>live.get(i)).filter(a=>a&&!a.k&&dist30(a.i,h.i)<=3)
  const hungry=people.filter(a=>a.en<7).length
  const deficit=people.length>0&&hungry*2>=people.length&&!food
  const imports=store?.imports35||0,harvest=store?.harvest35||0
  d.imports+=imports;d.hungry+=hungry
  const before=s.stage
  s.streak=deficit?s.streak+1:0
  s.idle=imports+harvest===0?s.idle+1:0
  s.good=people.length&&food&&!deficit?s.good+1:0
  if(before===3&&s.good<2)s.stage=3
  else if((s.streak>=6&&s.idle>=3)||(before===2&&!people.length&&s.idle>=3))s.stage=3
  else if(!people.length)s.stage=4
  else s.stage=s.streak>=3?2:deficit?1:0
  if(s.stage===3){
   d.collapsed++
   if(h.hp>0)h.hp=Math.max(.01,h.hp-.2)
   if(before!==3)d.newCollapse++
  }
  if(s.stage===2)d.famine++
  if(s.stage===1)d.short++
  if(before===3&&s.stage===0)d.recovered++
  const row={day:m.t,id,stage:s.stage,people:people.length,hungry,food,imports,harvest,streak:s.streak,idle:s.idle}
  s.history.push(row)
  if(before!==s.stage)c.events.push({...row,before})
  if(!h.hp)s.ended=m.t
 }
 c.history.push(d);delete c.daily
}
function mosaicWorld(seed=6,map=1,scale=6,kind='ridge'){
 const m=herdWorld(seed,map,scale,kind)
 m.mosaic={sites:{},history:[],crops:[null],routes:[],visits:[],serial:0}
 Object.assign(m.morph.rules,{apiary:true,pack34:true,seed34:true,goal34:-1})
 return m
}
function factor34(m,id,c){
 const s=m.mosaic.sites[id],v=m.mosaic.crops[s?.crop]
 if(!v)return 1
 const [yielding,dry,nectar]=v.traits
 return (.65+.7*yielding+.65*(1-c.moist)*dry-.24*nectar)*(s.pollinated>=m.t?1.32:1)
}
function mosaicDay34(m,rows){
 const q=m.mosaic,g=m.morph.rules,C=m.cells,dens=m.collective.dens,stores=m.guild.stores
 const d={fields:0,hives:0,bees:0,visits:0,breeds:0,cross:0,carriers:0,depart:0,arrive:0,grain:0,fibers:0,transitFood:0,transitFiber:0,lossFood:0,lossFiber:0,feed:0,wood:0,yield:0,dry:0,nectar:0}
 const workers=new Map(rows.map(r=>[r.id,r]))
 function crop(id,parents,pair,goal){
  const traits=pair[0].map((x,i)=>(x+pair[1][i])/200)
  return {id:q.crops.length,day:m.t,home:id,gen:parents.length?1+Math.max(...parents.map(i=>q.crops[i].gen)):0,parents,pair,traits,goal}
 }
 // Grain travels out, then reserved fibre travels back with the same animal.
 for(const v of q.routes)if(!v.end){
  const s=q.sites[v.from],t=stores[v.to],u=stores[v.from]
  if(closed35(m,dens[v.from].i,dens[v.to].i)&&dens[v.from].hp&&dens[v.to].hp){
   m.crisis.daily.blocked++;v.delay=(v.delay||0)+1;v.paused=(v.paused||0)+1
   if(v.paused<=3)continue
   v.interrupted=true;m.crisis.daily.failed++
  }else if(m.crisis)v.paused=0
  if(v.interrupted||!dens[v.from].hp||!dens[v.to].hp||!road31(m,dens[v.from].i,dens[v.to].i)){
   v.end=m.t;v.failed=true
   if(!v.delivered)d.lossFood+=v.n
   d.lossFiber+=v.n;s.carrier=null;continue
  }
  if(m.t===v.start+(v.delay||0)+v.leg){
   t.food+=v.n;if(m.crisis)t.imports35=(t.imports35||0)+v.n;v.delivered=m.t;d.grain+=v.n
   if(v.variety)q.sites[v.to].imported=v.variety
  }
  if(m.t===v.start+(v.delay||0)+2*v.leg){
   u.fiber+=v.n;d.fibers+=v.n;v.end=m.t;d.arrive++
   s.carrier.busy=0;s.carrier.trips++;s.carrier.rest=m.t+1
  }
 }
 const fields=[]
 for(const [key,site] of Object.entries(m.niche.sites)){
  const id=+key,f=site.farm
  const s=q.sites[id]??={id,crop:0,field:-1,bees:0,carrier:null}
  const row=workers.get(id),st=stores[id]
  if(!dens[id].hp){s.carrier=null;s.bees=0;continue}
  if(!f||!g.farm){s.bees=0;continue}
  if(s.field!==f.event){
   s.field=f.event;s.pollinated=0;
   if(s.imported){s.crop=s.imported;s.imported=0}
   s.donor=0;s.bees=0
   if(!s.crop&&m.archive&&g.volunteer){
    const patch=m.archive.seeds.find(p=>!p.end&&p.home!==id&&p.start<m.t&&dist30(p.i,f.i)<=4)
    if(patch){s.crop=patch.crop;patch.to=id;patch.end=m.t}
   }
   if(!s.crop){
    const rng={s:hash(m.seed^Math.imul(id,31873))}
    const strand=()=>targets34.map(()=>Math.floor(101*rnd(rng)))
    s.crop=q.crops.push(crop(id,[],[strand(),strand()],-1))-1
   }
  }
  s.i=f.i;fields.push(s)
  if(g.apiary&&row&&!s.bees&&st.fiber&&st.food){
   st.fiber--;d.wood++;st.food--;d.feed++;s.bees=3;s.fed=m.t
  }
  if(g.apiary&&s.bees){
   if(m.t-s.fed>=5){
    if(row&&st.food){st.food--;d.feed++;s.bees=Math.min(8,s.bees+1)}
    else s.bees=Math.max(0,s.bees-2)
    s.fed=m.t
   }
   if(s.bees){d.bees+=s.bees;d.hives++}
  }
 }
 // Pollination uses yesterday's genotypes throughout the flight phase.
 if(g.apiary)for(const s of fields){
  if(!s.bees||C[s.i].temp<4||C[s.i].snow>.1)continue
  let best=-Infinity,other
  for(const z of fields){
   if(s===z||C[z.i].temp<4||C[z.i].snow>.1)continue
   const distance=dist30(s.i,z.i)
   if(distance>5+s.bees)continue
   const score=q.crops[z.crop].traits[2]-.06*distance+hash(z.id^Math.imul(s.id,349)^Math.imul(m.t,751))/4294967296*.4
   if(score>best){best=score;other=z}
  }
  if(!other)continue
  other.donor=s.crop;other.pollinated=m.t+3
  q.visits.push({day:m.t,from:s.id,to:other.id,source:s.i,target:other.i,pollen:s.crop,plant:other.crop})
  d.visits++
 }
 for(const s of fields){
  const id=s.id,f=m.niche.sites[id].farm,row=workers.get(id)
  if(m.t>f.born&&(m.t-f.born)%5===0){
   const mom=q.crops[s.crop],dad=q.crops[s.pollinated>=m.t?s.donor:0]||mom
   const rng={s:hash(m.seed^Math.imul(id,13001)^Math.imul(m.t,7177))}
   const goal=g.seed34&&row?(g.goal34<0?hash(m.seed^id)%3:g.goal34):-1
   const gamete=z=>targets34.map((_,k)=>clip(z.pair[+(rnd(rng)<.5)][k]+(!m.eco.frozen&&rnd(rng)*100<m.morph.rate?Math.round(20*rnd(rng)-10):0),0,100))
   let chosen
   for(let j=0;j<5;j++){
    const seed=crop(id,[mom.id,dad.id],[gamete(mom),gamete(dad)],goal)
    if(!chosen||goal>=0&&seed.traits[goal]>chosen.traits[goal])chosen=seed
   }
   s.crop=q.crops.push(chosen)-1
   if(dad!==mom)d.cross++
   if(goal>=0)d.breeds++
  }
  d.fields++
  const v=q.crops[s.crop].traits
  d.yield+=v[0];d.dry+=v[1];d.nectar+=v[2]
 }
 for(const k of ['yield','dry','nectar'])d[k]=d.fields?d[k]/d.fields:null
 if(g.pack34&&g.trade){
  const used=new Set()
  for(const {id,hut,store:st} of rows){
   const s=q.sites[id]
   if(!s||used.has(id)||st.food<(g.buffer35?5:2)||st.food<=st.fiber||s.carrier?.busy||s.carrier?.rest>=m.t)continue
   let partner,dist=Infinity
   for(const z of rows){
    if(z.hut.sp!==hut.sp||used.has(z.id)||z.store.fiber<=z.store.food||m.society.edges[pair29(id,z.id)]?.trust<0)continue
    const l=dist30(hut.i,z.hut.i)
    if(l>6&&l<=24&&l<dist&&!closed35(m,hut.i,z.hut.i)&&road31(m,hut.i,z.hut.i)){partner=z;dist=l}
   }
   if(!partner)continue
   const a=s.carrier??={id:++q.serial,trips:0,busy:0,rest:0}
   const n=Math.min(a.trips>=2?3:2,st.food-(g.buffer35?4:1),partner.store.fiber)
   st.food-=n+1;d.feed++;partner.store.fiber-=n
   const v={id:q.routes.length+1,start:m.t,from:id,to:partner.id,animal:a.id,variety:s.crop,leg:Math.ceil(dist/6),n,end:0,delivered:0,failed:false}
   q.routes.push(v);a.busy=v.id;d.depart++
   used.add(id);used.add(partner.id)
  }
 }
 for(const s of Object.values(q.sites))if(s.carrier)d.carriers++
 for(const v of q.routes)if(!v.end){if(!v.delivered)d.transitFood+=v.n;d.transitFiber+=v.n}
 q.history.push(d)
}
function herdWorld(seed=6,map=1,scale=6,kind='ridge'){
 const m=nicheWorld(seed,map,scale,kind)
 m.herd={pens:{},events:[],history:[],stock:[null]}
 Object.assign(m.morph.rules,{husbandry:true,breed:true,tutor:true,reward:true,goal33:-1})
 return m
}
function herdDay33(m,rows,live){
 const h=m.herd,g=m.morph.rules,book=m.book
 const d={pens:0,animals:0,born:0,loss:0,managed:0,feed:0,energy:0,lessons:0,selected:0,docile:0,yield:0,care:0,keeperCare:0,offspringCare:0,offspring:0,gen:0}
 const active=new Map(rows.map(row=>[row.id,row]))
 for(const a of m.animals){
  const r=book[a.id]
  if(!a.k){
   d.care+=r.mind.traits[4]
   if(r.day===m.t&&r.parent){d.offspring++;d.offspringCare+=r.mind.traits[4]}
  }
 }
 d.care/=Math.max(1,m.animals.filter(a=>!a.k).length)
 d.offspringCare=d.offspring?d.offspringCare/d.offspring:null
 for(const [key,p] of Object.entries(h.pens)){
  if(m.niche.sites[key]?.farm?.event===p.field&&g.farm)continue
  if(m.archive)release36(m,p,key)
  for(const id of p.ids)h.stock[id].end=m.t
  d.loss+=p.ids.length;delete h.pens[key]
 }
 for(const [key,site] of Object.entries(m.niche.sites)){
  if(!site.farm||!g.farm)continue
  const farm=site.farm,id=+key,cell=m.cells[farm.i],row=active.get(id)
  const p=h.pens[key]??={field:farm.event,ids:[],start:m.t,keeper:0,energy:0,feed:0}
  const rng={s:hash(m.seed^Math.imul(farm.i,31039)^Math.imul(m.t,13577))}
  function spawn(a,b){
   const strand=parent=>[0,1].map(k=>{
    if(!parent)return Math.floor(101*rnd(rng))
    const v=parent.pair[+(rnd(rng)<.5)][k]
    return clip(v+(!m.eco.frozen&&rnd(rng)*100<m.morph.rate?Math.round(24*rnd(rng)-12):0),0,100)
   })
   const pair=[strand(a),strand(b)],traits=pair[0].map((x,i)=>(x+pair[1][i])/200)
   const z={id:h.stock.length,home:id,day:m.t,end:null,gen:a?1+Math.max(a.gen,b.gen):0,parents:a?[a.id,b.id]:[],pair,traits}
   h.stock.push(z);p.ids.push(z.id)
   if(a)d.born++
  }
  if(m.t===p.start)for(let k=0;k<6;k++)spawn()
  const candidates=row?m.society.groups[id].members.filter(i=>{
   const a=live.get(i),r=book[i]
   return a&&!a.k&&a.en>1&&dist30(a.i,farm.i)<=3&&r.progress>=10*r.mat
  }):[]
  const merit=i=>book[i].mind.traits[4]+(book[i].keeper?.days||0)*.012
  candidates.sort((a,b)=>merit(b)-merit(a))
  const keeper=g.husbandry&&p.ids.length&&candidates.length&&(row.store.food||p.fed>=m.t)?candidates[0]:0
  p.keeper=keeper
  const r=book[keeper],a=live.get(keeper)
  if(keeper){
   if(!(p.fed>=m.t)){row.store.food--;p.fed=m.t+2;p.feed++;d.feed++}
   r.keeper??={line:hash(keeper^m.seed)%2,days:0,teacher:0,energy:0}
   r.keeper.days++;a.en-=.06;d.managed++;d.keeperCare+=r.mind.traits[4]
   if(g.tutor){
    const pupil=candidates.find(j=>!book[j].keeper)
    if(pupil){
     book[pupil].keeper={line:r.keeper.line,days:0,teacher:keeper,energy:0}
     d.lessons++;h.events.push({day:m.t,type:'Lezione',home:id,keeper,other:pupil,line:r.keeper.line,parents:[]})
    }
   }
  }
  const insects=p.ids.map(i=>h.stock[i])
  const need=.013*insects.length,take=Math.min(need,cell.food)
  if(take){cell.food-=take;if(m.soil.active)cell.litter+=take}
  const supply=need?Math.min(1,(take+(keeper?.065:0))/need):0
  if(keeper&&g.reward){
   const output=insects.reduce((q,z)=>q+z.traits[0]*(.4+.6*z.traits[1]),0)
   const energy=Math.min(22-a.en,1.56*take+.23/3,.095*supply*output*(.28+1.25*r.mind.traits[4]))
   if(energy>0){a.en+=energy;d.energy+=energy;p.energy+=energy;r.keeper.energy+=energy}
  }
  if(m.t>p.start&&(m.t-p.start)%3===0&&insects.length>=2){
   const line=g.goal33>=0?g.goal33:(r?.keeper.line??0),select=!!keeper&&g.breed
   const ranked=insects.map(z=>({z,score:rnd(rng)+(select?(1+2*r.mind.traits[4])*z.traits[line]+.35*z.traits[1-line]:0)})).sort((a,b)=>b.score-a.score)
   const [u,v]=ranked.map(o=>o.z)
   const count=Math.min(8-insects.length+2,Math.floor(1+2*supply))
   for(let j=0;j<count;j++)spawn(u,v)
   if(select)d.selected++
   h.events.push({day:m.t,type:select?'Selezione':'Casuale',home:id,keeper,other:0,line:select?line:-1,parents:[u.id,v.id]})
   const remove=ranked.slice(-2).map(o=>o.z)
   for(const z of remove){z.end=m.t;d.loss++}
   p.ids=p.ids.filter(i=>h.stock[i].end==null)
  }
  if(!p.ids.length)continue
  d.pens++
  for(const j of p.ids){
   const z=h.stock[j]
   d.animals++;d.yield+=z.traits[0];d.docile+=z.traits[1];d.gen=Math.max(d.gen,z.gen)
  }
 }
 for(const k of ['yield','docile'])d[k]=d.animals?d[k]/d.animals:null
 d.keeperCare=d.managed?d.keeperCare/d.managed:null
 h.history.push(d)
}
function nicheWorld(seed=6,map=1,scale=6,kind='ridge'){
 const m=guildWorld(seed,map,scale,kind)
 m.niche={sites:{},plots:{},paths:{},history:[],events:[]}
 for(const k in works32)m.morph.rules[k]=true
 return m
}
function usable32(v){return v&&!v.rim&&!v.water&&!v.ash}
function dawn32(m){
 const n=m.niche,g=m.morph.rules,C=m.cells
 const d=n.daily={farm:0,ditch:0,depot:0,fence:0,trail:0,water:0,gain:0,guard:0,steps:0,seeds:0,bundles:0,saved:0,abandoned:0}
 for(const [i,p] of Object.entries(n.paths)){
  if(!usable32(C[i])||--p.wear<=0)delete n.paths[i]
 }
 for(const [id,s] of Object.entries(n.sites)){
  const hut=m.collective.dens[id]
  for(const key of ['farm','ditch','depot','fence']){
   const w=s[key]
   if(!w)continue
   if(m.t>w.until||!hut.hp||!usable32(C[hut.i])||!usable32(C[w.i])||key==='ditch'&&!s.farm){
    w.end=m.t;d.abandoned++
    n.events[w.event].end=m.t
    if(key==='farm'){
     if(m.archive)seed36(m,id,w.i)
     delete n.plots[w.i]
    }
    delete s[key]
   }
  }
  if(g.ditch&&g.farm&&s.ditch&&s.farm){
   const source=C[s.ditch.i],field=C[s.farm.i]
   const amount=Math.max(0,Math.min(.045,(source.moist-field.moist)*.5,source.moist-.12,1-field.moist))
   source.moist-=amount;field.moist+=amount;d.water+=amount
   s.ditch.flow=amount;s.ditch.total+=amount
  }
 }
}
function build32(m,rows,live){
 const n=m.niche,g=m.morph.rules,d=n.daily,C=m.cells
 const occupied=new Set(m.collective.dens.filter(h=>h?.hp>0).map(h=>h.i))
 for(const {id,hut,store,agent} of rows){
  const s=n.sites[id]??={},a=live.get(agent)
  if(a.en<=1)continue
  function build(key,i,food,fiber,life){
   a.en-=.12;store.food-=food;store.fiber-=fiber;d.seeds+=food;d.bundles+=fiber
   s[key]={i,born:m.t,until:m.t+life,total:0,event:n.events.length}
   n.events.push({day:m.t,key,home:id,i,agent,food,fiber,end:0})
  }
  if(g.farm&&!s.farm&&store.food>=2){
   const options=vicini[hut.i].filter(i=>usable32(C[i])&&!C[i].tree&&!occupied.has(i)&&!n.plots[i])
   options.sort((i,j)=>C[i].food-C[j].food)
   if(options.length){
    const i=options[0];build('farm',i,1,0,24);n.plots[i]=id;continue
   }
  }
  if(g.farm&&g.ditch&&s.farm&&!s.ditch&&store.fiber){
   const v=C[s.farm.i]
   const source=vicini[s.farm.i].filter(i=>usable32(C[i])&&!occupied.has(i)&&!n.plots[i]&&C[i].z>=v.z&&C[i].moist>v.moist+.005).sort((i,j)=>C[j].moist-C[i].moist)[0]
   if(source!=null){build('ditch',source,0,1,18);continue}
  }
  if(g.fence&&!s.fence&&store.fiber>=2){
   const danger=vicini[hut.i].some(i=>m.collective.claims[i]&&m.collective.claims[i].home!==id)||m.society.groups[id].members.length>=3
   if(danger){build('fence',hut.i,0,2,20);continue}
  }
  if(g.depot&&!s.depot&&store.food>=3&&store.fiber>=2)build('depot',hut.i,0,2,32)
 }
 for(const a of m.animals){
  if(!g.trail||a.prev==null||a.prev===a.i||!usable32(C[a.i]))continue
  const p=n.paths[a.i]??={wear:0}
  if(p.wear>=9)d.steps++
  p.wear=Math.min(23,p.wear+4)
 }
 if(g.trail)for(const p of Object.values(n.paths))if(p.wear>=9)d.trail++
 for(const s of Object.values(n.sites))for(const k of Object.keys(s))if(g[k]&&(k!=='ditch'||g.farm))d[k]++
 n.history.push(d);delete n.daily
}
function guildWorld(seed=6,map=1,scale=6,kind='ridge'){
 const m=clanWorld(seed,map,scale,kind)
 m.guild={events:[],history:[],stores:{}}
 Object.assign(m.morph.rules,{invent:true,teach:true,skill:true,trade:true})
 for(const a of m.animals)init31(m.book[a.id])
 return m
}
function road31(m,i,j){
 const steps=Math.ceil(dist30(i,j))
 for(let k=1;k<steps;k++){
  const t=k/steps,x=Math.round(i%W*(1-t)+j%W*t),y=Math.round(Math.floor(i/W)*(1-t)+Math.floor(j/W)*t)
  const v=m.cells[x+y*W]
  if(v.water||v.rim||v.ash)return false
 }
 return true
}
function guildDay31(m){
 const c=m.guild,g=m.morph.rules,dens=m.collective.dens,live=new Map(m.animals.map(a=>[a.id,a]))
 const d={sites:0,food:0,fiber:0,harvest:0,weave:0,eaten:0,used:0,rot:0,lost:0,invent:0,teach:0,trade:0,specialists:0,advanced:0}
 const rng={s:hash(m.seed^Math.imul(m.t,0x5147f1))},rows=[],book=m.book
 function note(type,h,j,a,b,tech=-1,parents=[]){
  c.events.push({day:m.t,type,home:h,target:j,a,b,tech,parents})
  d[type]++
  return c.events.length
 }
 function teach(source,target,h,j){
  if(!g.teach)return
  const p=book[source].art,q=book[target].art
  const k=needs31.findIndex((ns,k)=>p.knows[k]&&!q.knows[k]&&ns.every(n=>q.knows[n]))
  if(k>=0)q.knows[k]=note('teach',h,j,source,target,k,[p.knows[k]])
 }
 for(const [key,store] of Object.entries(c.stores)){
  if(m.crisis){store.imports35=0;store.harvest35=0}
  if(!dens[key].hp){d.rot+=store.food;d.lost+=store.fiber;delete c.stores[key]}
  else if(store.food&&(m.t+Number(key))%store.life===0){
   if(g.depot&&m.niche?.sites[key]?.depot&&Math.floor((m.t+Number(key))/store.life)%2)m.niche.daily.saved++
   else{store.food--;d.rot++}
  }
 }
 for(const [key,h] of Object.entries(m.society.groups)){
  const hut=dens[key],id=hut.id
  if(!g.build||!g.village||!hut.village||hut.hp<3||h.members.length<2)continue
  const residents=h.members.filter(i=>dist30(live.get(i).i,hut.i)<=3)
  if(!residents.length)continue
  const store=c.stores[key]??={food:0,fiber:0,life:4}
  const workers=residents.filter(i=>book[i].progress>=10*book[i].mat&&live.get(i).en>2)
  const known=k=>residents.some(i=>book[i].art.knows[k])
  store.life=known(4)?18:known(2)?9:4
  const cap=(known(4)?24:known(3)?16:10)+(g.depot&&m.niche?.sites[id]?.depot?8:0)
  d.sites++
  if(known(4))d.advanced++
  for(const id of residents){
   const a=live.get(id)
   if(store.food&&a.en<(a.k?15:7)&&m.bio.links[a.sp].slice(0,2).some(x=>x>0)){
    store.food--;d.eaten++;a.en+=.23
   }
  }
  for(const i of workers){
   if(m.crisis?.sites[id]?.stage>=2&&m.crisis.sites[id].stage<=3&&live.get(i).en<5&&(m.t+i)%2===0)continue
   const a=live.get(i),r=book[i],art=r.art
   const candidates=[a.i,...vicini[a.i]].filter(j=>{
    const v=m.cells[j];return !v.water&&!v.rim&&!v.ash&&v.food>=.2
   })
   const food=candidates.find(j=>m.bio.links[a.sp][+m.cells[j].tree]>0)
   const fiber=candidates.find(j=>m.cells[j].tree)
   const scores=[food!=null&&store.food<cap?1-store.food/cap:-10,fiber!=null&&store.fiber<cap?1-store.fiber/cap:-10,store.fiber&&hut.hp<5.5?1.12:-10]
   const values=scores.map((n,k)=>n+rnd(rng)*.38+(g.skill?Math.min(.6,art.xp[k]*.065):0))
   const job=values.indexOf(Math.max(...values))
   if(values[job]<0)continue
   const expert=g.skill&&art.xp[job]>=5
   a.en-=expert?.035:.065
   art.last=job;art.xp[job]++
   if(job===2){store.fiber--;d.used++;hut.hp+=art.knows[1]?.48:.28}
   else{
    const cell=m.cells[job?fiber:food]
    const amount=!job&&art.knows[0]?.16:.2
    cell.food-=amount
    digest(m,cell,a,amount)
    if(job){d.weave++;store.fiber++}else{d.harvest++;store.food++;if(m.crisis)store.harvest35=(store.harvest35||0)+1}
   }
   if(g.invent){
    const k=needs31.findIndex((ns,k)=>!art.knows[k]&&ns.every(n=>art.knows[n])&&(k===4?art.xp.reduce((x,y)=>x+y)>=10:k%2===job&&art.xp[job]>=(k<2?2:5)))
    if(k>=0&&rnd(rng)<.18+.28*r.mind.traits[2])art.knows[k]=note('invent',id,0,i,0,k,needs31[k].map(n=>art.knows[n]))
   }
  }
  if(g.teach&&residents.length>1){
   const mentor=residents.reduce((a,b)=>Object.keys(book[a].art.knows).length>=Object.keys(book[b].art.knows).length?a:b)
   const pupils=residents.filter(i=>i!==mentor)
   teach(mentor,pupils[hash(m.seed^id^Math.imul(m.t,701))%pupils.length],id,id)
  }
  if(workers.length)rows.push({id,hut,store,agent:workers[0]})
 }
 // Match complementary surpluses once per site. The two inventories change together.
 if(g.trade){
  const used=new Set()
  for(const row of rows){
   const {id,hut,store:s,agent:a}=row
   if(used.has(id)||s.food<=s.fiber||g.buffer35&&s.food<=3)continue
   let partner=null,best=Infinity
   for(const other of rows){
    const t=other.store
    if(used.has(other.id)||t.fiber<=t.food||t.fiber-t.food+s.food-s.fiber<3||other.hut.sp!==hut.sp)continue
    const dist=dist30(hut.i,other.hut.i)
    if(dist>12||closed35(m,hut.i,other.hut.i))continue
    const edge=m.society.edges[pair29(id,other.id)]
    if(edge?.trust<0)continue
    const cost=dist-(edge?.pact?3:0)
    if(cost<best&&road31(m,hut.i,other.hut.i)){partner=other;best=cost}
   }
   if(!partner)continue
   const {id:j,store:t,agent:b}=partner
   s.food--;s.fiber++;t.fiber--;t.food++;if(m.crisis)t.imports35=(t.imports35||0)+1
   used.add(id);used.add(j)
   live.get(a).en-=.04;live.get(b).en-=.04
   note('trade',id,j,a,b)
   teach(a,b,id,j);teach(b,a,j,id)
  }
 }
 if(m.niche){
  build32(m,rows,live)
  if(m.herd){herdDay33(m,rows,live);d.feed=m.herd.history.at(-1).feed}
  if(m.mosaic){
   mosaicDay34(m,rows)
   if(m.crisis)census35(m,live)
   const z=m.mosaic.history.at(-1),prev=m.mosaic.history.at(-2)
   d.servicesFood=z.feed+z.lossFood+z.transitFood-(prev?.transitFood||0)
   d.servicesFiber=z.wood+z.lossFiber+z.transitFiber-(prev?.transitFiber||0)
  }
  d.seeds=m.niche.history.at(-1).seeds;d.bundles=m.niche.history.at(-1).bundles
 }
 for(const s of Object.values(c.stores)){d.food+=s.food;d.fiber+=s.fiber}
 for(const a of m.animals){
  const xp=book[a.id].art.xp,total=xp.reduce((x,y)=>x+y)
  if(total>=5&&Math.max(...xp)>=total*.75)d.specialists++
 }
 c.history.push(d)
}
function clanWorld(seed=6,map=1,scale=6,kind='ridge'){
 const m=societyWorld(seed,map,scale,kind)
 m.clans={history:[],events:[],trips:[],routes:{}}
 Object.assign(m.morph.rules,{kin:true,dynasty:true,split:true,village:true})
 return m
}
function heir30(r,id){return !!id&&(r.parent===id||r.father===id)}
function dist30(i,j){return Math.hypot(i%W-j%W,Math.floor(i/W)-Math.floor(j/W))}
function log30(m,type,home,target,ids,trip=0){
 m.clans.events.push({day:m.t,type,home,target,ids,trip})
}
// Arrival is evaluated after movement, before daily residence and elections.
function arrivals30(m,sites){
 const c=m.clans,g=m.morph.rules,live=new Map(m.animals.map(a=>[a.id,a]))
 for(const v of c.trips){
  if(v.end)continue
  const party=v.ids.map(id=>live.get(id)).filter(Boolean)
  v.tracks.push(party.map(a=>[a.id,a.i]))
  const near=party.filter(a=>a.en>1&&dist30(a.i,v.goal)<1.5)
  const cell=m.cells[v.goal]
  const failed=m.niche?.plots[v.goal]?"Campo coltivato":!g.split||!g.build?'Regola disattivata':party.length<2?'Perdita di un migrante':
   cell.rim||cell.water||cell.ash?'Terreno inospitale':[v.goal,...vicini[v.goal]].some(i=>sites.has(i))?'Meta occupata':''
  if(!failed&&near.length<2&&m.t-v.start<12)continue
  v.end=m.t
  for(const id of v.ids)delete c.routes[id]
  if(!failed&&near.length>=2){
   const dens=m.collective.dens
   const h={id:dens.length,i:v.goal,sp:near[0].sp,born:m.t,hp:0,builders:{},founder:near[0].id,source:v.from}
   dens.push(h);sites.set(v.goal,h);v.to=h.id
   for(const a of near){
    const t=m.book[a.id].team
    t.home=h.id;t.visit=m.t;a.en-=.45;h.builders[a.id]=1;h.hp++;work28(m,a.id,2);m.collective.daily.work++
   }
   log30(m,'Fondazione',v.from,h.id,near.map(a=>a.id),v.id)
  }else{
   v.reason=failed||'Tempo esaurito'
   log30(m,'Fallimento',v.from,0,v.ids,v.id)
  }
 }
}
function census30(m,sites){
 const c=m.clans,g=m.morph.rules,live=new Map(m.animals.map(a=>[a.id,a])),families=new Map()
 const d={families:0,largest:0,villages:0,travel:0,departures:0,settled:0,lost:0,heirs:0}
 for(const a of m.animals)families.set(a.root,(families.get(a.root)||0)+1)
 for(const n of families.values()){if(n>=2)d.families++;d.largest=Math.max(n,d.largest)}
 for(const [key,h] of Object.entries(m.society.groups)){
  const hut=m.collective.dens[key],ids=h.members
  if(g.village&&ids.length>=2&&hut.hp>=3){
   if(!hut.village&&Object.keys(hut.builders).length>=2&&m.t-hut.born>=4){
    hut.village=m.t;log30(m,'Insediamento',hut.id,0,ids)
   }
   if(hut.village)d.villages++
  }
  if(!g.split||ids.length<4||hut.hp<3||m.t-(hut.lastTrip??hut.born)<4)continue
  const available=ids.filter(id=>!c.routes[id]&&id!==h.leader&&live.get(id).en>3)
  if(available.length<2)continue
  const kin=id=>available.filter(j=>m.book[j].root===m.book[id].root).length
  available.sort((a,b)=>(g.kin?kin(b)-kin(a):0)||m.book[b].civic.rep-m.book[a].civic.rep)
  const first=available.shift(),second=g.kin&&available.find(j=>m.book[j].root===m.book[first].root)||available[0]
  const party=[first,second]
  const rng={s:hash(m.seed^hut.id^Math.imul(m.t,17171))}
  if(rnd(rng)>.2+.15*(ids.length-4)+(g.kin&&m.book[first].root===m.book[second].root?.28:0))continue
  let goal=-1,best=-Infinity
  for(let k=0;k<24;k++){
   const x=hut.i%W+Math.floor(rnd(rng)*13)-6,y=Math.floor(hut.i/W)+Math.floor(rnd(rng)*13)-6
   if(x<0||x>=W||y<0||y>=H)continue
   const i=x+y*W,v=m.cells[i]
   if(m.niche?.plots[i]||dist30(i,hut.i)<4||v.water||v.rim||v.ash||[i,...vicini[i]].some(j=>sites.has(j)))continue
   const score=v.food+.18*vicini[i].filter(j=>!m.cells[j].water&&!m.cells[j].rim).length-.1*party.reduce((n,id)=>n+dist30(i,live.get(id).i),0)
   if(score>best){best=score;goal=i}
  }
  if(goal<0)continue
  const trip={id:c.trips.length+1,start:m.t,from:hut.id,ids:party,goal,tracks:[party.map(id=>[id,live.get(id).i])]}
  c.trips.push(trip);hut.lastTrip=m.t
  for(const id of party){c.routes[id]=trip.id;m.book[id].team.home=0}
  h.members=ids.filter(id=>!party.includes(id))
  log30(m,'Scissione',hut.id,0,party,trip.id)
 }
 d.travel=Object.keys(c.routes).length
 for(let i=c.events.length-1;i>=0&&c.events[i].day===m.t;i--){
  const k={Scissione:'departures',Fondazione:'settled',Fallimento:'lost',Dinastia:'heirs'}[c.events[i].type]
  if(k)d[k]++
 }
 c.history.push(d)
}
function init29(r){
 r.civic={rep:50,owed:{},given:0,returned:0,days:0}
}
function societyWorld(seed=6,map=1,scale=6,kind='ridge'){
 const m=collectiveWorld(seed,map,scale,kind)
 m.society={history:[],events:[],edges:{},groups:{}}
 Object.assign(m.morph.rules,{leaders:true,esteem:true,returns:true,pacts:true,strife:true})
 for(const a of m.animals)init29(m.book[a.id])
 return m
}
function pair29(i,j){return i<j?i+'-'+j:j+'-'+i}
function council29(m){
 const s=m.society,g=m.morph.rules,groups={},book=m.book
 const d={groups:0,leaders:0,changes:0,gifts:0,returns:0,pacts:0,fights:0}
 const note=(type,x,y,a,b,value=0)=>s.events.push({day:m.t,type,x,y,a,b,value})
 const active=new Map(m.animals.map(a=>[a.i,a]))
 for(const a of m.animals){
  const r=book[a.id],v=r.civic,t=r.team,e=m.radio.events[r.voice.sent]
  v.rep=clip(50+(v.rep-50)*.96+(t.day===m.t?2:0)-(e?.day===m.t&&e.intent!==e.context?6:0),0,100)
  if(!t.home||!g.build)continue
  const h=groups[t.home]??={members:[],leader:0}
  h.members.push(a.id)
 }
 const merit=r=>(g.esteem?r.civic.rep:50)+(g.hierarchy?(r.school.rank-1000)*.09:0)
 for(const [key,h] of Object.entries(groups)){
  if(h.members.length<2)continue
  d.groups++
  if(!g.leaders)continue
  const old=s.groups[key]?.leader
  let best=-Infinity
  for(const id of h.members){
   const r=book[id],score=merit(r)+(old===id?2:0)+(g.dynasty&&heir30(r,old)?7:0)
   if(r.progress>=10*r.mat&&score>best){best=score;h.leader=id}
  }
  if(h.leader){
   d.leaders++;book[h.leader].civic.days++
   if(old&&old!==h.leader){if(m.clans&&heir30(book[h.leader],old))log30(m,'Dinastia',+key,0,[old,h.leader]);d.changes++;note('Successione',+key,+key,old,h.leader)}
  }
 }
 s.groups=groups
 const edge=(x,y)=>s.edges[pair29(x,y)]??={x:Math.min(x,y),y:Math.max(x,y),trust:0,last:m.t,pact:false}
 for(const [key,e] of Object.entries(s.edges)){
  e.trust*=.94
  if(!groups[e.x]||!groups[e.y]||m.t-e.last>12){delete s.edges[key];continue}
  if(!g.pacts||e.trust<1)e.pact=false
 }
 // One transfer per donor per day. Only an earlier day's debt can be repaid.
 for(const a of m.animals){
  const r=book[a.id],v=r.civic,x=r.team.home
  if(!groups[x]||a.en<4)continue
  let best=0,b=null
  for(const i of vicini[a.i]){
   const z=active.get(i)
   if(!z||z.sp!==a.sp||a.en-z.en<1.6)continue
   const other=book[z.id],y=other.team.home
   if(!groups[y])continue
   const debt=g.returns&&v.owed[z.id]?.day<m.t
   const score=a.en-z.en+(debt?10:0)+(x===y||s.edges[pair29(x,y)]?.pact?1:0)+(g.esteem?(other.civic.rep-50)*.06:0)
   if(score>best){best=score;b=z}
  }
  if(!b)continue
  const w=book[b.id].civic,y=book[b.id].team.home,debt=g.returns&&v.owed[b.id]?.day<m.t
  const pact=s.edges[pair29(x,y)]?.pact
  if(!debt&&rnd({s:hash(a.id^Math.imul(m.t,7187)^m.seed)})>.1+.45*r.mind.traits[0]+(pact?.36:0)+(g.esteem?(w.rep-50)*.006:0))continue
  a.en-=.75;b.en+=.75;v.given++;d.gifts++
  if(debt){
   if(!--v.owed[b.id].n)delete v.owed[b.id]
   v.returned++;d.returns++
  }else if(g.returns){
   const entry=w.owed[a.id]??={day:m.t,n:0}
   entry.n++;entry.day=m.t
  }
  v.rep=Math.min(100,v.rep+(debt?5:3))
  note(debt?'Restituzione':'Dono',x,y,a.id,b.id,.75)
  if(x!==y){
   const e=edge(x,y)
   if(e.exchange!==m.t){e.exchange=m.t;e.contacts=(e.contacts||0)+1}
   e.last=m.t;e.trust=Math.min(8,e.trust+(debt?3:2))
  }
 }
 const resolve=h=>h.leader?book[h.leader].mind.traits[0]-.5:0
 for(const [key,p] of Object.entries(s.pressure)){
  const {x,y}=p
  if(!g.strife||!groups[x]||!groups[y])continue
  const e=edge(x,y)
  if(e.pact)continue
  const left=groups[x],right=groups[y]
  if(rnd({s:hash(m.seed^Math.imul(m.t,937)^x^Math.imul(y,337))})>.55-.4*(resolve(left)+resolve(right))-.08*e.trust)continue
  const strength=h=>h.members.length+(h.leader?merit(book[h.leader])/60:0)
  const won=strength(left)>strength(right)
  const winner=won?x:y,loser=won?y:x
  const agent=h=>h.leader||h.members[0]
  const u=agent(groups[winner]),v=agent(groups[loser])
  const mark=m.collective.claims[p.i]
  if(!mark||![x,y].includes(mark.home))continue
  mark.home=winner;mark.strength=6
  for(const id of [u,v]){
   const a=m.animals.find(z=>z.id===id)
   a.en-=Math.min(Math.max(0,a.en-.1),id===u?.18:.45)
  }
  e.last=m.t;e.trust=Math.max(-6,e.trust-1);d.fights++
  note('Conflitto',winner,loser,u,v,p.i)
 }
 for(const e of Object.values(s.edges)){
  const a=groups[e.x],b=groups[e.y]
  if(g.pacts&&!e.pact&&e.contacts>=2&&e.trust>=3.5-resolve(a)-resolve(b)){
   e.pact=true;note('Alleanza',e.x,e.y,a.leader||a.members[0],b.leader||b.members[0],+e.trust.toFixed(2))
  }
  if(e.pact)d.pacts++
 }
 delete s.pressure;s.history.push(d)
}
function init28(r){
 r.team={home:0,jobs:[0,0,0,0],last:-1,day:-1,shared:0}
}
function collectiveWorld(seed=6,map=1,scale=6,kind='ridge'){
 const m=voicesWorld(seed,map,scale,kind)
 m.collective={dens:[null],claims:{},history:[],hunts:[]}
 Object.assign(m.morph.rules,{pack:true,build:true,border:true})
 for(const a of m.animals)init28(m.book[a.id])
 return m
}
function work28(m,id,task){
 const t=m.book[id].team
 t.last=task;t.day=m.t;t.jobs[task]++
}
function flank28(i,j,p){
 return (i%W-p%W)*(j%W-p%W)+(Math.floor(i/W)-Math.floor(p/W))*(Math.floor(j/W)-Math.floor(p/W))<=0
}
function start28(m,occ){
 const c=m.collective,rules=m.morph.rules
 c.daily={plans:0,attempts:0,caught:0,guided:0,shared:0,work:0,patrol:0,disputes:0,protected:0,complete:0,tiles:0}
 c.plans={}
 for(const hut of c.dens)if(hut&&hut.hp>0){
  const cell=m.cells[hut.i]
  hut.hp=cell.water||cell.ash||cell.rim?0:Math.max(0,hut.hp-(rules.village&&hut.village?.04:.08))
  if(m.archive&&!hut.hp&&hut.village)ruin36(m,hut)
 }
 for(const i in c.claims){
  const mark=c.claims[i]
  if(!rules.build||!rules.border||!c.dens[mark.home].hp||m.cells[i].water||m.cells[i].ash||--mark.strength<=0)delete c.claims[i]
 }
 if(!rules.pack)return
 // Un obiettivo per coppia. Un partecipante non può unirsi ad altre battute nello stesso turno.
 for(const prey of m.animals){
  const nearby=vicini[prey.i].map(i=>occ[i]).filter(b=>b&&b.en>1&&!c.plans[b.id]&&m.bio.links[b.sp][4+prey.sp]&&m.book[b.id].progress>=10*m.book[b.id].mat)
  if(!nearby.length)continue
  const merit=a=>m.book[a.id].mind.traits[3]+.25*a.gene+.15*clip(a.en/22)
  nearby.sort((a,b)=>merit(b)-merit(a))
  for(const a of nearby){
   const call=m.radio.events[m.book[a.id].voice.sent]
   const signal=call?.day===m.t&&call.intent===1
   const candidates=new Set(nearby)
   for(const i of vicini[a.i])if(occ[i])candidates.add(occ[i])
   let helper,best=-1,guided=false
   for(const b of candidates){
    if(b===a||b.sp!==a.sp||b.en<1||c.plans[b.id])continue
    const rec=m.book[b.id]
    if(rec.progress<rec.mat*10)continue
    const hears=signal&&b.reply?.guess===1&&b.reply.index===m.book[a.id].voice.sent
    const ready=vicini[prey.i].includes(b.i)&&flank28(a.i,b.i,prey.i)
    if(!ready&&!vicini[b.i].some(j=>!occ[j]&&!m.cells[j].water&&!m.cells[j].rim&&!m.cells[j].ash&&vicini[prey.i].includes(j)&&flank28(a.i,j,prey.i)))continue
    const score=rec.mind.traits[0]+(ready?1:0)+(hears?1:0)
    if(score>best){best=score;helper=b;guided=hears}
   }
   if(!helper)continue
   const plan={leader:a.id,helper:helper.id,prey:prey.id,p:prey.i,from:a.i,guided}
   c.plans[a.id]=c.plans[helper.id]=plan;c.daily.plans++;break
  }
 }
}
function score28(m,a,j,occ){
 const c=m.collective,plan=c.plans[a.id],t=m.book[a.id].team,mark=c.claims[j]
 let s=0
 if(m.clans&&m.morph.rules.split&&m.morph.rules.build&&m.clans.routes[a.id]){
  const goal=m.clans.trips[m.clans.routes[a.id]-1].goal
  s+=2.6*(dist30(a.i,goal)-dist30(j,goal))
 }
 if(plan&&!plan.done&&occ[plan.p]?.id===plan.prey){
  if(plan.leader===a.id&&j===plan.p)s+=6
  if(plan.helper===a.id&&vicini[plan.p].includes(j)&&flank28(plan.from,j,plan.p)&&(!occ[j]||occ[j]===a))s+=plan.guided?8:5.5
 }
 const hut=c.dens[t.home]
 if(hut?.hp>0){
  if(m.morph.rules.build&&(j===hut.i||vicini[hut.i].includes(j)))s+=.22
  if(mark&&m.morph.rules.border)s+=mark.home===t.home?.11:-.22
 }
 return s
}
function attack28(m,a,prey,occ,chance){
 const c=m.collective,d=c.daily,p=c.plans[a.id],hut=c.dens[m.book[prey.id].team.home]
 if(m.morph.rules.build&&hut?.hp>=3&&(hut.i===prey.i||vicini[hut.i].includes(prey.i))){
  chance*=.65;d.protected++
  if(m.morph.rules.fence&&m.niche?.sites[hut.id]?.fence){chance*=.55;m.niche.daily.guard++}
 }
 const roll=rnd(m)
 if(p&&p.leader===a.id&&p.prey===prey.id&&!p.done){
  p.done=true
  const helper=vicini[prey.i].map(j=>occ[j]).find(b=>b?.id===p.helper)
  if(helper&&!helper.dead&&helper.en>.35&&flank28(a.i,helper.i,prey.i)){
   const boosted=clip(chance*1.48)
   const success=roll<boosted
   helper.en-=.16
   work28(m,a.id,0);work28(m,helper.id,1)
   d.attempts++;d.guided+=+p.guided;d.caught+=+success
   const log={ages:[a.age,helper.age,prey.age],day:m.t,leader:a.id,helper:helper.id,prey:prey.id,from:a.i,block:helper.i,p:prey.i,success,guided:p.guided,chance,boosted,roll,share:0}
   c.hunts.push(log)
   return {success,helper,log}
  }
 }
 return {success:roll<chance}
}
function end28(m,occ){
 const c=m.collective,d=c.daily,rules=m.morph.rules
 if(m.society)m.society.pressure={}
 const sites=new Map()
 for(const h of c.dens)if(h?.hp>0)sites.set(h.i,h)
 if(m.clans)arrivals30(m,sites)
 const rng={s:hash(m.seed^Math.imul(m.t,0x231dc41))}
 for(const a of m.animals){
  const r=m.book[a.id],t=r.team,cell=m.cells[a.i]
  let hut=c.dens[t.home]
  if(!hut?.hp){t.home=0;hut=null}
  if(!rules.build||m.clans?.routes[a.id])continue
  const around=[a.i,...vicini[a.i]]
  const nearby=around.map(i=>sites.get(i)).find(h=>h?.sp===a.sp)
  if(nearby&&(!hut||m.t-t.visit>6)){hut=nearby;t.home=hut.id}
  const adult=r.progress>=10*r.mat
  if(!hut&&!m.niche?.plots[a.i]&&adult&&t.day!==m.t&&a.en>5&&!cell.ash&&!cell.water&&rnd(rng)<.08+.22*r.mind.traits[4]&&vicini[a.i].some(j=>occ[j]?.sp===a.sp)&&!around.some(i=>sites.has(i))){
   hut={id:c.dens.length,i:a.i,sp:a.sp,born:m.t,hp:0,builders:{},founder:a.id}
   t.home=hut.id;sites.set(a.i,hut);c.dens.push(hut)
  }
  if(!hut)continue
  const close=around.includes(hut.i)
  if(close)t.visit=m.t
  if(m.t-t.visit>10){t.home=0;continue}
  if(!adult||a.en<3)continue
  const free=t.day!==m.t
  if(close&&free&&hut.hp<6&&(hut.hp===0||rnd(rng)<.14+.68*r.mind.traits[4])){
   a.en-=.21;hut.hp+=cell.tree?1.32:1
   hut.builders[a.id]=(hut.builders[a.id]||0)+1
   d.work++;work28(m,a.id,2)
  }else if(rules.border&&free&&hut.hp>=3&&rnd(rng)<.12+.55*r.mind.traits[1]){
   a.en-=.06;work28(m,a.id,3);d.patrol++
   for(const i of around){
    const v=m.cells[i]
    if(v.rim||v.water||v.ash)continue
    const mark=c.claims[i]
    if(!mark||mark.home===hut.id)c.claims[i]={home:hut.id,strength:6}
    else{
     if(m.society){
      const x=hut.id,y=mark.home,key=pair29(x,y)
      if(rules.pacts&&m.society.edges[key]?.pact)continue
      m.society.pressure[key]={x,y,i}
     }
     d.disputes++;mark.strength-=2;if(mark.strength<=0)c.claims[i]={home:hut.id,strength:3}}
   }
  }
 }
 if(m.society)council29(m)
 if(m.clans)census30(m,sites)
 if(m.guild)guildDay31(m)
 if(m.archive){wild36(m);archiveDay36(m)}
 d.complete=rules.build?c.dens.filter(h=>h?.hp>=3).length:0
 d.tiles=Object.keys(c.claims).length
 c.history.push(d);delete c.daily;delete c.plans
}
const tones27=['Trillo','Fischio','Battito'],contexts27=['Allarme','Cibo','Aiuto']
function init27(r){
 r.voice={usage:Array(9).fill(0),lex:Array(9).fill(0),trust:{},sent:-1,heard:-1,aid:0,received:0}
}
function voicesWorld(seed=6,map=1,scale=6,kind='isles'){
 const m=cultureWorld(seed,map,scale,kind)
 m.radio={events:[],history:[]}
 Object.assign(m.morph.rules,{sound:true,deceit:true,aid:true,associate:true,conform:true})
 for(const a of m.animals)init27(m.book[a.id])
 return m
}
function interpret27(lex,tone){
 const counts=lex.slice(tone*3,tone*3+3),peak=Math.max(...counts)
 return peak&&counts.indexOf(peak)===counts.lastIndexOf(peak)?counts.indexOf(peak):-1
}
function emit27(m,a,meaning){
 const {lex,usage}=m.book[a.id].voice
 // Nessun codice condiviso all'avvio. Evita di riutilizzare un suono già associato ad altro.
 let best=-Infinity,chosen
 for(let t=0;t<3;t++){
  const i=t*3+meaning
  const bias=hash(m.seed^Math.imul(a.id,0x71b9e181)^Math.imul(i+1,0x478ab))/4294967296
  // Frequenze udite nel contesto, esclusi i richiami prodotti da sé.
  const norm=usage[meaning]+usage[meaning+3]+usage[meaning+6]
  const convention=m.morph.rules.conform&&norm?3*usage[i]/norm:0
  const score=bias+convention+lex[i]-.7*(lex[t*3+(meaning+1)%3]+lex[t*3+(meaning+2)%3])
  if(score>best){best=score;chosen=t}
 }
 return chosen
}
function signalDay27(m,occ){
 const radio=m.radio,rules=m.morph.rules,begin=radio.events.length
 const d={begin,calls:0,heard:0,decoded:0,correct:0,lies:0,fooled:0,turned:0,donations:0,energy:0}
 radio.history.push(d)
 if(!rules.sound)return
 const calls=[],rng={s:hash(m.seed^Math.imul(m.t,0x56c04e31))}
 for(const a of m.animals){
  const r=m.book[a.id],diet=m.bio.links[a.sp],c=m.cells[a.i]
  let risk=false,food=c.food*diet[+c.tree]>=19||m.forest.wood[a.i]?.fruit&&diet[2]>0||m.voles[a.i]&&diet[3]>0&&m.config.huntVoles
  const audience=[]
  for(const i of vicini[a.i]){
   const o=occ[i]
   if(!o)continue
   if(o.sp===a.sp)audience.push(o)
   if(m.bio.links[o.sp][4+a.sp])risk=true
   if(diet[4+o.sp]>0)food=true
  }
  const chance=rnd(rng),lie=rnd(rng)
  if(!audience.length||a.en<.2)continue
  const context=risk?0:a.en<(a.k?10:5)?2:food?1:-1
  if(context<0)continue
  const bluff=context===1&&rules.deceit&&r.voice.lex.some((v,i)=>i%3===0&&v>0)&&lie<.28*(1-r.mind.traits[4])
  if(!bluff&&chance>(context===2?.84:.19+.55*r.mind.traits[4]))continue
  const intent=bluff?0:context,tone=emit27(m,a,intent)
  const e={day:m.t,id:a.id,sp:a.sp,z:m.culture.zone[a.i],i:a.i,context,intent,tone,n:0,ok:0,fooled:0,turned:0,aid:0,listeners:[],gain:0}
  const index=radio.events.push(e)-1
  d.calls++;if(bluff)d.lies++
  r.voice.sent=index
  calls.push({a,audience,e,index})
 }
 // Le risposte usano soltanto ciò che era noto all'inizio del giorno.
 for(const {a,audience,e,index} of calls){
  a.en-=.018
  for(const b of audience){
   const v=m.book[b.id].voice,guess=interpret27(v.lex,e.tone)
   const trust=v.trust[a.id]??.65
   e.listeners.push([b.id,guess,Math.round(trust*100),0,0]);e.n++;d.heard++
   if(guess>=0)d.decoded++
   if(guess===e.context){d.correct++;e.ok++}
   if(guess<0||trust<.24)continue
   const priority=trust*(guess===0?1.4:1)
   if(!b.reply||b.reply.priority<priority)b.reply={index,guess,priority,slot:e.n-1}
  }
 }
 for(const {a,audience,e,index} of calls){
  const sender=m.book[a.id].voice
  if(rules.associate&&e.context===e.intent)sender.lex[e.tone*3+e.context]+=.25
  for(const b of audience){
   const r=m.book[b.id],v=r.voice
   v.heard=b.reply?.index??index
   if(rules.associate){
    v.usage[e.tone*3+e.context]++
    v.lex[e.tone*3+e.context]+=.35+.65*r.mind.traits[2]
    const prev=v.trust[a.id]??.65
    v.trust[a.id]=clip(prev+(e.context===e.intent?.08:-.36))
   }
   if(b.reply?.index!==index)continue
   e.listeners[b.reply.slot][3]=1
   if(b.reply.guess===2&&rules.aid&&a.en<(a.k?10:5)&&b.en>(b.k?13:7)){
    const gift=Math.min(.12+.68*r.mind.traits[4],(a.k?10:5)-a.en)
    b.en-=gift;a.en+=gift;v.aid+=gift;sender.received+=gift
    e.listeners[b.reply.slot][4]=gift
    e.aid+=gift;d.donations++;d.energy+=gift
   }
  }
 }
}
function dialect27(events,sp,zone){
 const counts=Array(9).fill(0)
 for(const e of events)if(e.sp===sp&&e.z===zone&&e.context===e.intent)counts[3*e.context+e.tone]++
 return counts
}
const ways26=['Ronda','Ritorno','Seguito','In esplorazione']
function init26(r){
 r.school={node:-1,rank:1000,wins:0,losses:0,taught:0,meal:-1,reward:0}
}
function cultureWorld(seed=6,map=1,scale=6,kind='isles'){
 const m=behaviorWorld(seed,map,scale,kind)
 Object.assign(m.morph.rules,{imitate:true,hierarchy:true,bridge:false})
 const zone=Array(N).fill(-1),lands=[]
 // Componenti terrestri iniziali, con le stesse diagonali usate dagli animali.
 for(let i=0;i<N;i++){
  if(zone[i]>=0||m.cells[i].water||m.cells[i].rim)continue
  const queue=[i]
  zone[i]=lands.length
  for(const z of queue)for(const j of vicini[z]){
   if(zone[j]>=0||m.cells[j].water||m.cells[j].rim)continue
   zone[j]=lands.length;queue.push(j)
  }
  lands.push(queue.length)
 }
 m.culture={zone,lands,nodes:[],history:[]}
 for(const a of m.animals)init26(m.book[a.id])
 census26(m,0,0)
 return m
}
function census26(m,duels,copies){
 const c=m.culture,rows={}
 for(const a of m.animals){
  const z=c.zone[a.i],h=m.book[a.id].school,node=c.nodes[h.node]
  const row=rows[a.sp+'/'+z]??={counts:[0,0,0,0],leader:a.id,depth:0}
  row.counts[node?.way??3]++
  row.depth=Math.max(row.depth,node?.depth??0)
  if(h.rank>m.book[row.leader].school.rank)row.leader=a.id
 }
 c.history.push({rows,duels,copies})
}
function distance26(rows,min=10){
 const shares=rows.map(r=>r.counts.slice(0,3)).filter(xs=>xs.reduce((a,b)=>a+b)>=min).map(xs=>xs.map(v=>v/xs.reduce((a,b)=>a+b)))
 let sum=0,n=0
 shares.forEach((xs,i)=>{for(let j=0;j<i;j++){
  sum+=xs.reduce((s,x,k)=>s+Math.abs(x-shares[j][k]),0)/2;n++
 }})
 return n?sum/n:null
}
function cultureDay(m,occ){
 const c=m.culture,rules=m.morph.rules,pending=[]
 const rng={s:hash(m.seed^Math.imul(m.t,0x24f08e91))}
 let duels=0,copies=0
 const broadcasts=new Map()
 if(rules.imitate&&rules.bridge)for(const a of m.animals){
  const r=m.book[a.id],v=r.school
  if(v.node<0||v.reward<=0)continue
  if(!broadcasts.has(a.sp))broadcasts.set(a.sp,[])
  broadcasts.get(a.sp).push(a)
 }
 // Un confronto per adulto e giorno. La nuova posizione sociale influenza la scelta del maestro.
 if(rules.hierarchy)for(const a of m.animals){
  const r=m.book[a.id],h=r.school
  if(h.duel===m.t||r.progress<10*r.mat)continue
  for(const j of vicini[a.i]){
   const b=occ[j]
   if(!b||a.sp!==b.sp)continue
   const q=m.book[b.id],v=q.school
   if(v.duel===m.t||q.progress<10*q.mat)continue
   const expected=1/(1+10**((v.rank-h.rank)/400))
   const result=+(rnd(rng)<clip(.5+.32*(a.en-b.en)/(a.k?48:22)+.22*(r.mind.traits[3]-q.mind.traits[3])))
   const change=24*(result-expected)
   h.rank+=change;v.rank-=change
   h.duel=v.duel=m.t;duels++
   h.wins+=result;v.losses+=result;v.wins+=1-result;h.losses+=1-result
   break
  }
 }
 for(const a of m.animals){
  const r=m.book[a.id],h=r.school,habit=c.nodes[h.node]
  const draw=rnd(rng),invent=rnd(rng),variant=rnd(rng)
  let best=-Infinity,teacher
  if(rules.imitate)for(const j of vicini[a.i]){
   const b=occ[j]
   if(!b||b.sp!==a.sp)continue
   const q=m.book[b.id],v=q.school,method=c.nodes[v.node]
   if(!method||v.reward<=0||method.way===habit?.way)continue
   const score=clip(v.reward/(b.k?2:.9))+(rules.hierarchy?clip((v.rank-1000)/150,-.6,.6):0)+(r.parent===b.id||r.father===b.id?.32:0)
   if(score>best){best=score;teacher=q}
  }
  // Il canale sperimentale sostituisce un maestro locale senza aggiungere incontri.
  let remote=false
  if(teacher&&rules.bridge){
   const pool=broadcasts.get(a.sp),u=hash(m.seed^Math.imul(m.t,3917)^Math.imul(a.id,17389))
   if(u%2===0)for(let k=0;k<Math.min(16,pool.length);k++){
    const b=pool[(hash(u+k)%pool.length)],q=m.book[b.id],v=q.school
    if(c.zone[b.i]===c.zone[a.i]||c.nodes[v.node].way===habit?.way)continue
    best=clip(v.reward/(b.k?2:.9))+(rules.hierarchy?clip((v.rank-1000)/150,-.6,.6):0)
    teacher=q;remote=true;break
   }
  }
  const plastic=r.mind.traits[2]
  if(teacher&&draw<clip((habit?(h.reward>0?.055:.29):.82)*(.55+plastic)*(.7+.4*best))){
   const source=teacher.school.node
   pending.push({id:a.id,way:c.nodes[source].way,source,remote,depth:c.nodes[source].depth+1,prestige:Math.round(teacher.school.rank)})
   teacher.school.taught++;copies++
  }else if(h.reward>0&&(!habit||invent<.007)){
   const way=habit?(habit.way+1+Math.floor(variant*2))%3:Math.floor(variant*3)
   pending.push({id:a.id,way,source:-1,depth:0})
  }
 }
 // Nessun allievo può ritrasmettere il nuovo metodo nello stesso giorno.
 for(const node of pending){
  const h=m.book[node.id].school
  h.node=c.nodes.push({...node,zone:c.zone[m.book[node.id].mind.path.at(-1)],day:m.t,previous:h.node})-1
 }
 census26(m,duels,copies)
}
const instincts25=['Gregarietà','Prudenza','Plasticità','Parata','Cura']
function behaviorWorld(seed,map,scale,kind){
 const m=ontoWorld(seed,map,scale,kind)
 m.beh={history:[]}
 m.morph.rules={learn:true,care:true,court:true,group:true}
 for(const a of m.animals)init25(m,a)
 m.beh.initial=instincts25.map((_,i)=>m.animals.reduce((s,a)=>s+m.book[a.id].mind.traits[i],0)/(m.animals.length||1))
 return m
}
function init25(m,a){
 const r=m.book[a.id],rng={s:hash(m.seed^Math.imul(a.id,0x3371bca7))}
 const pair=[r.parent,r.father].map(id=>{
  if(!id)return Array.from({length:5},()=>Math.floor(101*rnd(rng)))
  const parent=m.book[id].mind,first=+(rnd(rng)<.5)
  const cut=rnd(rng)*100<m.morph.cross?1+Math.floor(4*rnd(rng)):5
  return instincts25.map((_,j)=>{
   const value=parent.pair[first^+(j>=cut)][j]
   return clip(value+(!m.eco.frozen&&rnd(rng)*100<m.config.mutation?Math.round(30*rnd(rng)-15):0),0,100)
  })
 })
 r.mind={pair,traits:pair[0].map((x,i)=>(x+pair[1][i])/200),quality:[0,0],visits:[0,0],path:[a.i],social:0,days:0,given:0,received:0,offers:0,pairs:0,events:[]}
}
function note25(m,r,what,id){
 const events=r.mind.events
 events.unshift([m.t,what,id])
 if(events.length>5)events.pop()
}
function memory25(m,a,i,energy,occ){
 const h=m.book[a.id].mind,hab=+m.cells[i].tree
 h.days++;h.visits[hab]++;h.path.push(i)
 if(h.path.length>12)h.path.shift()
 let near=false,risk=0
 for(const j of vicini[i]){
  const o=occ[j]
  if(!o)continue
  if(o.sp===a.sp)near=true
  if(m.bio.links[o.sp][4+a.sp])risk=1
 }
 if(near){h.social++;m.beh.daily.contacts++}
 if(!m.morph.rules.learn)return
 const reward=clip(energy/(a.k?2:.9))-.38-risk*(.2+.65*h.traits[1])
 h.quality[hab]+=(.07+.45*h.traits[2])*(reward-h.quality[hab])
 if(risk)h.danger=[i,m.t]
}
function care25(m,a,occ){
 if(!m.morph.rules.care||a.en<=(a.k?9:4))return
 const r=m.book[a.id],h=r.mind
 let kid
 for(const j of vicini[a.i]){
  const c=occ[j]
  if(!c||c.sp!==a.sp||c.en>=(c.k?16:7))continue
  const p=m.book[c.id]
  if((p.parent===a.id||p.father===a.id)&&p.progress<p.mat*10&&(!kid||c.en<kid.en))kid=c
 }
 if(!kid)return
 const z=m.book[kid.id],amount=Math.min((a.k?1.4:.75)*h.traits[4],(kid.k?16:7)-kid.en)
 if(amount<=0)return
 a.en-=amount;kid.en+=amount;h.given+=amount;z.mind.received+=amount
 m.beh.daily.gifts++;m.beh.daily.energy+=amount
 note25(m,r,'Nutre',kid.id);note25(m,z,'Riceve da',a.id)
}
function court25(m,a,occ){
 if(!m.morph.rules.court)return mate23(m,a,occ)
 const r=m.book[a.id]
 if(r.sex!=='F')return
 const seen=new Set([a.i])
 let front=[a.i],best=-Infinity,male
 for(let depth=1;depth<=5;depth++){
  const next=[]
  for(const i of front)for(const j of vicini[i]){
   if(seen.has(j))continue
   seen.add(j)
   const site=m.cells[j]
   if(site.water||site.rim||site.ash)continue
   next.push(j)
   const b=occ[j]
   if(!b||b.sp!==a.sp||b.en<2)continue
   const p=m.book[b.id],h=p.mind
   if(p.sex!=='M'||p.progress<10*p.mat||h.last===m.t)continue
   const score=.53*h.traits[3]+.28*clip(b.en/(a.k?38:15))+.19*h.traits[4]-.038*(depth-1)
   if(score>best){best=score;male=b}
  }
  front=next
 }
 if(!male)return
 const q=m.book[male.id],h=q.mind
 h.last=m.t;h.offers++;r.mind.offers++;male.en-=.12+.32*h.traits[3]
 m.beh.daily.offers++
 const ok=best>.22+.35*r.mind.traits[1]
 note25(m,q,ok?'Parata accolta da':'Parata respinta da',a.id)
 note25(m,r,ok?'Accetta':'Rifiuta',male.id)
 if(!ok)return
 h.pairs++;r.mind.pairs++;m.beh.daily.pairs++
 return male
}
function finish25(m,occ){
 const d=m.beh.daily
 d.n=m.animals.length
 const seen=new Set()
 d.clusters=0;d.largest=0;d.grouped=0
 for(const a of m.animals){
  if(seen.has(a.i))continue
  const queue=[a.i]
  seen.add(a.i)
  for(const i of queue)for(const j of vicini[i]){
   if(occ[j]?.sp!==a.sp||seen.has(j))continue
   queue.push(j);seen.add(j)
  }
  if(queue.length>=3){d.clusters++;d.grouped+=queue.length}
  d.largest=Math.max(d.largest,queue.length)
 }
 d.means=instincts25.map((_,i)=>m.animals.reduce((s,a)=>s+m.book[a.id].mind.traits[i],0)/(d.n||1))
 d.births=m.animals.filter(a=>m.book[a.id].day===m.t&&m.book[a.id].parent).length
 m.beh.history.push(d);delete m.beh.daily
}
function ontoWorld(seed,map,scale,kind){
 const m=developmentWorld(seed,map,scale,kind)
 m.onto=true
 for(const a of m.animals)init24(m,a)
 return m
}
function init24(m,a){
 const r=m.book[a.id],v=m.bio.bodies[a.sp]
 // Le età precedenti all'ingresso sono una stima a riserve piene.
 a.age=Math.min(v.life,a.age)
 Object.assign(r,{entry:a.age,age:a.age,mat:v.maturity,life:v.life,progress:Math.min(a.age,v.maturity)*10,steps:''})
}
function age24(m,a){
 const r=m.book[a.id]
 r.age=++a.age
 if(r.progress<10*r.mat){
  const step=5+Math.round(5*clip(a.en/(a.k?16:7)))
  r.progress=Math.min(10*r.mat,r.progress+step)
  r.steps+=step.toString(16)
 }
}
function growth24(r,age){
 if(age===r.age)return r.progress/(10*r.mat)
 let total=Math.min(age,r.entry)*10
 for(let i=0;i<Math.min(age-r.entry,r.steps.length);i++)total+=parseInt(r.steps[i],16)
 return clip((total+10*Math.max(0,age-r.age))/(10*r.mat))
}
function organs24(u,r,age=r.age,sex=r.sex){
 const g=growth24(r,age),late=clip((age-.76*r.life)/(.24*r.life))
 const smooth=x=>clip(x)**2*(3-2*clip(x))
 const limb=smooth(g*1.35),eyes=smooth(g*2),jaw=smooth(g*1.6),shield=smooth((g-.25)*1.4)
 const puberty=smooth((g-.6)*2.5),male=sex==='M'
 const heart=(.65+.35*smooth(g*1.5))*(1-.18*late)
 const lungs=(.52+.48*smooth(g*1.18))*(1-.21*late)
 const stomach=(.68+.32*smooth(g*1.9))*(1-.12*late)
 u.onto={g,late,limb,eyes,jaw,shield,puberty,male,age,heart,lungs,stomach}
 u.life=r.life;u.maturity=r.mat
 u.mass=Math.round(u.mass*(.28+.72*g)* (1+puberty*(male?.09:-.03))*(1-.09*late))
 u.pace=Math.round(u.pace*(.56+.44*limb)*Math.sqrt(heart*lungs)*(1-.12*late))
 u.sight=Math.round(u.sight*(.4+.6*eyes)*(1-.28*late))
 if(shield<.24)u.back=0
 if(g<.35)u.coat=1
 if(g<.4&&u.ears===3)u.ears=0
 if(jaw<.5&&u.head===3)u.head=0
 if(g<.38)u.feet=0
 return u
}
function developmentWorld(seed,map,scale,kind){
 const m=morphWorld(seed,map,scale,kind)
 m.dev=true;m.morph.cross=50
 for(const a of m.animals)inherit23(m,a)
 return m
}
function inherit23(m,a,mother,father){
 const r=m.book[a.id],rng={s:hash(m.seed^Math.imul(a.id,0x542aab17))}
 r.sex=rnd(rng)<.5?'F':'M'
 if(!mother){
  const base=dna22(m.bio.bodies[a.sp])+'111'
  // Variazione recessiva nei fondatori, senza modificare il progetto iniziale.
  const second=[...base].map((c,i)=>{
   const x=parseInt(c,16),n=limits23[i]-1-x
   if(i>=12)return rnd(rng)<.45?(rnd(rng)<.5?'0':'2'):c
   return i<9&&n&&rnd(rng)<.23?(x+1+Math.floor(n*rnd(rng))).toString(16):c
  }).join('')
  r.pair=[base,second]
 }else{
  r.father=father.id
  r.gen=a.gen=1+Math.max(mother.gen,father.gen)
  for(const key of ['shape','gene','diet'])r[key]=a[key]=clip((mother[key]+father[key])/2+(a[key]-mother[key]))
  const gametes=[mother,father].map(p=>meiosis23(m.book[p.id].pair,m.morph.cross,rng))
  r.origin=gametes.map(g=>g.origin)
  r.pair=gametes.map(g=>g.strand)
  if(!m.eco.frozen&&rnd(rng)*100<m.morph.rate){
   const i=r.locus=Math.floor(15*rnd(rng)),side=r.side=+(rnd(rng)<.5),s=r.pair[side],n=limits23[i]
   const x=(parseInt(s[i],16)+1+Math.floor(rnd(rng)*(n-1)))%n
   r.before=develop23(r.pair)
   r.pair[side]=s.slice(0,i)+x.toString(16)+s.slice(i+1)
  }
 }
 r.dna=develop23(r.pair)
 if(m.onto)init24(m,a)
 if(m.beh)init25(m,a)
 if(m.culture)init26(r)
 if(m.radio)init27(r)
 if(m.collective)init28(r)
 if(m.society)init29(r)
 if(m.guild)init31(r)
}
function mate23(m,a,occ){
 if(m.book[a.id].sex!=='F')return
 const seen=new Set([a.i]),age=m.bio.bodies[a.sp].maturity
 let front=[a.i]
 for(let depth=1;depth<=8&&front.length;depth++){
  const next=[]
  for(const i of front)for(const j of vicini[i]){
   if(seen.has(j))continue
   seen.add(j)
   const site=m.cells[j]
   if(site.water||site.rim||site.ash)continue
   const b=occ[j]
   if(b&&b.sp===a.sp&&(m.onto?growth24(m.book[b.id],b.age)>=1:b.age>=age)&&!b.dead&&m.book[b.id].sex==='M')return b
   next.push(j)
  }
  front=next
 }
}
function morphWorld(seed,map,scale,kind){
 const m=bioWorld(seed,map,scale,kind)
 m.morph={rate:36,neutral:false,log:[]}
 for(const a of m.animals)inherit22(m,a)
 return m
}
function inherit22(m,a,parent,father){
 if(m.dev)return inherit23(m,a,parent,father)
 const r=m.book[a.id],p=parent&&m.book[parent.id]
 r.dna=p?p.dna:dna22(m.bio.bodies[a.sp])
 if(!p||m.eco.frozen)return
 // Flusso indipendente dal meteo e dalle decisioni di movimento.
 const h=hash(m.seed^Math.imul(a.id,0xd18c26ab))
 if(h/4294967296>=m.morph.rate/100)return
 const i=hash(h^0x987651)%keys22.length,n=loci22[keys22[i]].length-1
 const next=(parseInt(r.dna[i],16)+1+hash(h^0xab47)%(n-1))%n
 r.dna=r.dna.slice(0,i)+next.toString(16)+r.dna.slice(i+1)
 r.locus=i
}
function phenotype(m,a,visual=false,dnaOverride,age,sex){
 const v=m.bio.bodies[a.sp]
 if(!m.morph)return v
 const r=m.book[a.id],dna=dnaOverride??(m.morph.neutral&&!visual?m.book[r.root].dna:r.dna)
 const u={...v}
 for(let i=0;i<keys22.length;i++)u[keys22[i]]=parseInt(dna[i],16)
 u.mass=Math.round(v.mass*(1+.18*(u.size-1)+.08*(u.span-1)))
 u.pace=clip(v.pace+12*(u.limbs-1),10,100)
 return m.onto?organs24(u,r,age,sex):u
}
function tune22(m,rate,neutral,cross=m.morph.cross,rules=m.morph.rules){
 if(m.beh)m.morph.rules={...rules}
 if(m.dev)m.morph.cross=cross
 m.morph.log.push({day:m.t,rate,neutral,...(m.dev?{cross}:{}),...(m.beh?{rules:{...rules}}:{})})
 Object.assign(m.morph,{rate,neutral})
}
function resume22(m){
 const g=m.morph
 while(g?.pending?.length&&g.pending[0].day<=m.t){
  const d=g.pending.shift()
  tune22(m,d.rate,d.neutral,d.cross,d.rules)
 }
}
function bioCost(v){
 return (.21+v.mass*.001+.0009*v.sight+.00055*v.pace+.02*v.body+.012*v.back+.026*((v.limbs??1)-1))*v.burn/100
}
function bioStep(m,a,occ){
 if(m.onto)age24(m,a)
 else a.age++
 const C=m.cells,p=m.config,b=m.bio,r=b.links[a.sp],v=phenotype(m,a),i=a.i,k=a.k
 const max=k?48:22,meals=m.eco.meals[a.sp]
 a.en-=bioCost(v)+.08*(a.gene-.5)+.04*Math.abs(a.shape-.5)
 if(a.en<=0||a.age>v.life){
  retire(m,a,a.en<=0?'fame':'età');a.dead=true;occ[i]=null;m.death[k]++;return
 }
 const mind=m.beh&&m.book[a.id].mind,rules=m.morph?.rules
 const reply=a.reply,signal=reply&&m.radio.events[reply.index]
 let silent=i,baseline=-Infinity
 const school=m.culture&&m.book[a.id].school,way=school&&m.culture.nodes[school.node]?.way
 const move=rnd(m)*100<v.pace
 let target=i,best=-Infinity
 for(const j of move?[i,...vicini[i]]:[i]){
  const c=C[j],o=occ[j]
  if(c.water||c.ash||c.rim||(o&&o!==a&&!r[4+o.sp]))continue
  let score=rnd(m)*.48+(c.tree?1:-1)*.003*(v.woods-50)
  score-=.19*clip(c.snow)+.25*(c.ice38||0)+.1*clip((c.z-1700)/1000)
  if(o&&o!==a)score+=r[o.sp+4]*.047
  else score+=c.food*r[+c.tree]*.01+(m.forest.wood[j]?.fruit?1:0)*r[2]*.013+(p.huntVoles?Math.min(3,m.voles[j]):0)*r[3]*.003
  if(way===0&&!mind.path.includes(j))score+=.25
  if(way===1&&j===school.meal)score+=.28
  if(mind&&rules.learn){
   score+=.65*mind.quality[+c.tree]
   if(mind.danger?.[0]===j)score-=.6*clip(1-(m.t-mind.danger[1])/8)
  }
  for(const z of vicini[j]){
   const other=occ[z]
   if(!other||other===a)continue
   if(other.sp===a.sp)score+=v.social*.002
   if(mind&&other.sp===a.sp){
    const child=m.book[other.id],self=m.book[a.id]
    if(rules.kin&&self.root===child.root)score+=.48
    if(way===2)score+=.13
    if(rules.group)score+=(mind.traits[0]-.5)*.51
    if(rules.care){
     if((child.parent===a.id||child.father===a.id)&&child.progress<10*child.mat)score+=.6*mind.traits[4]
     if((self.parent===other.id||self.father===other.id)&&v.onto.g<1)score+=.31
    }
   }
   const awareness=.25+v.sight*.009+a.gene*.5+(v.ears===1?.14:0)
   score+=awareness*(mind?.traits?(.48+mind.traits[1]):1)*(r[4+other.sp]*.003-b.links[other.sp][4+a.sp]*.008)
  }
  if(m.collective)score+=score28(m,a,j,occ)
  if(rules?.trail&&j!==i&&m.niche?.paths[j]?.wear>=9)score+=.2
  if(signal&&reply.guess!==2){
   if(score>baseline){baseline=score;silent=j}
   const dist=Math.hypot(j%W-signal.i%W,Math.floor(j/W)-Math.floor(signal.i/W))
   score+=(reply.guess===0?.52:-.39)*dist*reply.priority
  }
  if(m.range)score+=bias39(m,a,i,j)
  if(score>best){best=score;target=j}
 }
 if(signal&&reply.guess!==2&&silent!==target){
  signal.listeners[reply.slot][3]=2
  signal.turned++;m.radio.history.at(-1).turned++
  if(reply.guess===0&&signal.context!==signal.intent){signal.fooled++;m.radio.history.at(-1).fooled++}
 }
 if(reply)delete a.reply
 let reward25=0
 function eat(column,amount,energy){
  if(v.onto)energy*=v.onto.stomach*(.88+.12*v.onto.jaw)
  reward25+=energy
  if(m.guide){
   const resource=column>=4?prey.id:column===2?'V'+(1+m.herb.records[tree.bot].branch):['prato','sottobosco',null,'arvicole'][column]
   link44(m,a.id,resource,column>=3?'caccia':column===2?'frutto':'pascolo')
  }
  const key=a.sp+'/'+column
  const flow=b.daily[key]??={amount:0,energy:0}
  flow.amount+=amount;flow.energy+=energy
  a.en=Math.min(max,a.en+energy)
  if(column>=4)meals.large++
  else if(column===3)meals.small++
  else if(column===2)meals.fruit+=energy
  else meals[column===0?'openDiet':'forestDiet']+=amount
  if(column===0||column>=4)a.right+=energy
  else a.left+=energy
 }
 feeding(a,0,0)
 const prey=occ[target]
 let fed=false
 if(prey&&prey!==a){
  const u=phenotype(m,prey),c=C[target]
  const defense=u.onto?.shield??1
  const armor=1+(m.morph?(u.limbs-1)*(c.tree?.14:-.14):0)-.12*u.body*defense-(u.back===2?.18:0)*defense-(u.ears===3?.08:0)*defense
  const power=(v.head===3?1.27:1)*(v.feet===2?1.18:1)*clip(v.mass/u.mass,.5,1.5)*(v.onto?.jaw===undefined?1:.45+.55*v.onto.jaw)
  const chance=clip(r[4+prey.sp]/100*p.attack*.01*ecoHit(a,prey,c)*armor*power*(1.15+.44*a.gene-.64*prey.gene)*(c.tree?.62:1))
  const hunt=m.collective?attack28(m,a,prey,occ,chance):{success:rnd(m)<chance}
  if(hunt.success){
   retire(m,prey,'predazione');prey.dead=true;m.death[prey.k]++;m.kills++
   let portion=6.4*u.mass/100
   if(hunt.helper){
    const b=hunt.helper,share=Math.min(portion*.36,Math.max(0,(b.k?48:22)-b.en))
    portion-=share;b.en+=share;hunt.log.share=share
    m.book[b.id].team.shared+=share;m.collective.daily.shared+=share
   }
   eat(4+prey.sp,1,portion)
   if(hunt.helper)m.bio.daily[a.sp+'/'+(4+prey.sp)].energy+=hunt.log.share
   fed=true
  }else target=i
 }
 occ[i]=null;occ[target]=a;a.i=target
 if(i%W!==target%W)a.face=Math.sign(target%W-i%W)
 const c=C[target],tree=m.forest.wood[target]
 if(!fed&&r[3]&&p.huntVoles&&m.voles[target]&&rnd(m)<r[3]/100*(c.pressure??1)*Math.min(.88,.14*m.voles[target])*(1.35-.7*a.diet)){
  m.voles[target]--;m.caught++;eat(3,1,1.55)
 }else if(!fed&&r[2]&&tree?.fruit&&rnd(m)<r[2]/100){
  tree.fruit--;m.forest.removed++;eat(2,1,v.head===2?2.45:1.9)
 }else if(!fed&&r[+c.tree]&&c.food>0){
  const f=Math.min(c.food,.69*r[+c.tree]/100)
  digest(m,c,a,f);c.food-=f
  eat(+c.tree,f,f*1.56*(.76+.48*(c.tree?1-a.diet:a.diet))*(v.head===1?1.1:1))
 }
 if(m.radio){const call=m.radio.events[m.book[a.id].voice.sent];if(call?.day===m.t)call.gain=reward25}
 if(school){school.reward=reward25;if(reward25>0)school.meal=target}
 if(mind){memory25(m,a,target,reward25,occ);care25(m,a,occ)}
 if((m.onto?v.onto.g>=1:a.age>=v.maturity)&&a.en>=(k?38:15)){
  const father=m.beh?court25(m,a,occ):m.dev&&mate23(m,a,occ)
  if(m.dev&&!father)return
  const trial=m.divergence&&trial40(m,a,father)
  if(trial&&trial.result!=='compatibili')return
  const sites=vicini[target].filter(j=>!C[j].water&&!C[j].rim&&!C[j].ash&&!occ[j])
  const cost=k?18:8
  const n=Math.min(v.litter,sites.length)
  let born=0
  for(let t=0;t<n;t++){
   const j=sites.splice(Math.floor(rnd(m)*sites.length),1)[0]
   if(add(m,k,j,a,father)){
    const child=m.animals.at(-1);child.en=(cost-1)/n
    occ[j]=child;m.birth[k]++;born++
   }
  }
  if(trial)trial.born=born
  if(born)a.en-=cost
 }
}
function ecoWorld(seed=6,map=1,scale=10,kind='ridge'){
 const m=radiationWorld(seed,map,scale,kind)
 m.eco={catalog:[{name:'Lepre',k:0},{name:'Volpe',k:1}],plan:[],journal:[],samples:[],frozen:false}
 for(const a of m.animals)setTraits(m,a,null)
 record(m)
 return m
}
function setTraits(m,a,parent){
 const seed=hash(m.seed^Math.imul(a.id,0x71b9e181))
 a.sp=parent?.sp??a.k
 for(const [j,key] of ['shape','diet'].entries()){
  const h=hash(seed+70*j),delta=(hash(h+42)/4294967296-.5)*.4
  a[key]=parent?clip(parent[key]+(!m.eco.frozen&&h%100<m.config.mutation?delta:0)):.12+.76*h/4294967296
 }
 Object.assign(m.book[a.id],{sp:a.sp,shape:a.shape,diet:a.diet})
}
function ecoHit(a,b,c){
 // La forma di caccia più efficace segue quella della preda. Gli estremi costano energia.
 const match=1+(.48-1.1*Math.abs(a.shape-b.shape))*(c.coupling??1)
 const cover=c.tree?1-b.shape:b.shape
 return match*(.64+.72*a.diet)*(1.27-.57*cover)*(c.pressure??1)
}
function feeding(a,left,right){
 a.left=(a.left||0)*.92+left
 a.right=(a.right||0)*.92+right
}
function ecoRecord(m,r){
 const e=m.eco,stats=e.catalog.map((s,sp)=>({sp,n:0,shape:0,diet:0,gene:0,forest:0,gen:0,young:0,left:0,mixed:0,right:0,openDiet:0,forestDiet:0,large:0,small:0,fruit:0}))
 for(const a of m.animals){
  const v=stats[a.sp];v.n++;v.shape+=a.shape;v.diet+=a.diet;v.gene+=a.gene;v.gen+=a.gen
  if(m.cells[a.i].tree)v.forest++
  if(a.age===0)v.young++
  const sum=a.left+a.right
  if(sum>=(a.k?3:1.5))v[a.left/sum>=.75?'left':a.right/sum>=.75?'right':'mixed']++
 }
 const prev=e.samples.at(-1)
 for(const v of stats){
  for(const key of ['shape','diet','gene','gen','forest'])v[key]=v.n?v[key]/v.n:null
  Object.assign(v,e.meals?.[v.sp]??(prev?.day===m.t?Object.fromEntries(['openDiet','forestDiet','large','small'].map(k=>[k,prev.stats[v.sp]?.[k]||0])):{}))
 }
 if(prev?.day===m.t)e.samples.pop()
 e.samples.push({day:m.t,stats})
 Object.assign(r,{hareShape:stats[0].shape,foxShape:stats[1].shape,hareDiet:stats[0].diet,foxDiet:stats[1].diet,alien:stats.slice(2).reduce((n,s)=>n+s.n,0)})
}
function eventArea(m,p,visit){
 const w=m.scale*40,h=m.scale*25,global=p.area==='all'
 const dx=global?w:p.rx,dy=global?h:p.area==='disk'?p.rx:p.ry
 let n=0
 for(let y=Math.max(0,p.y-dy);y<=Math.min(h-1,p.y+dy);y++)for(let x=Math.max(0,p.x-dx);x<=Math.min(w-1,p.x+dx);x++){
  if(p.area==='disk'&&(x-p.x)**2+(y-p.y)**2>dx*dx)continue
  const i=x+y*w,c=m.cells[i]
  if(c.rim||c.water||c.z<p.low||c.z>p.high||p.habitat==='wood'&&!c.tree||p.habitat==='grass'&&c.tree)continue
  if(hash(i^p.seed)%100>=p.coverage)continue
  n++;if(visit)visit(i,c)
 }
 return n
}
function validEvent(m,p){
 const integer=(n,min,max)=>Number.isInteger(n)&&n>=min&&n<=max
 if(!p||!Object.hasOwn(eventTypes,p.type))return false
 const [, ,lo,hi]=eventTypes[p.type]
 return integer(p.value,lo,hi)&&integer(p.x,0,m.scale*40-1)&&integer(p.y,0,m.scale*25-1)&&integer(p.rx,0,480)&&integer(p.ry,0,300)&&['all','disk','rect'].includes(p.area)&&['all','wood','grass'].includes(p.habitat)&&integer(p.low,0,6000)&&integer(p.high,p.low,6000)&&integer(p.seed,0,4294967295)&&integer(p.coverage,1,100)&&integer(p.day,1,10000000)&&integer(p.duration,1,1000)&&integer(p.repeat,1,100)&&integer(p.interval,p.duration,10000)&&integer(p.minAge,0,300)&&integer(p.maxAge,p.minAge,300)&&integer(p.target,-3,9999)&&integer(p.k,0,1)&&['shape','diet','gene'].every(key=>integer(p[key],0,100))&&typeof p.name==='string'&&/^[\p{L}][\p{L}\p{N} _-]{0,25}$/u.test(p.name)
}
function queueEvent(m,p){
 if(!validEvent(m,p)||p.day<=m.t||m.eco.plan.length>=300)throw Error('Parametri non validi o data passata')
 const e=m.eco
 if(p.target>=e.catalog.length)throw Error('Popolazione non presente')
 if(p.type==='release'&&p.target<0){
  if(e.plan.some(v=>v.type==='release'&&v.target<0&&v.name===p.name&&v.k!==p.k))throw Error('Ruolo incompatibile con un evento precedente')
  const s=e.catalog.find(v=>v.name===p.name)
  if(s&&s.k!==p.k)throw Error('Nome già usato per un altro ruolo')
  if(!s){
   e.catalog.push({name:p.name,k:p.k})
   if(e.samples)ecoRecord(m,m.history.at(-1))
  }
 }
 e.plan.push({...p});syncWeb(m)
}
function applyEvents(m){
 const e=m.eco
 if(e.field)for(const c of m.cells){delete c.heatDelta;delete c.rainFactor;delete c.regrowth;delete c.pressure;delete c.coupling}
 e.field=false
 for(const [idx,p] of e.plan.entries()){
  const elapsed=m.t-p.day,cycle=Math.floor(elapsed/p.interval),part=elapsed%p.interval
  if((p.stop!=null&&m.t>=p.stop)||elapsed<0||cycle>=p.repeat||part>=p.duration)continue
  const field=fieldTypes.includes(p.type),ids=[],v=p.value
  const cells=eventArea(m,p,(i,c)=>{
   if(field){
    if(p.type==='heat')c.heatDelta=clip((c.heatDelta||0)+v,-60,60)
    else{
     const key={rain:'rainFactor',growth:'regrowth',hunt:'pressure',coupling:'coupling'}[p.type]
     c[key]=clip((c[key]??1)*v/100,0,10)
    }
   }else if(p.type==='food')pasture(m,c,v/100)
   else if(p.type==='voles'){
    const d=v-m.voles[i];m.voles[i]=v
    if(d>0)m.introduced+=d;else m.removed-=d
   }else ids.push(i)
  })
  let affected=cells,sp=p.target
  if(field)e.field=true
  else if(p.type==='release'){
   if(sp<0){
    sp=e.catalog.findIndex(s=>s.name===p.name)
    if(sp<0)sp=e.catalog.push({name:p.name,k:p.k})-1
   }
   const occupied=new Set(m.animals.map(a=>a.i))
   affected=0
   const rng={s:hash(p.seed^m.t)}
   for(let j=ids.length-1;j>=0&&affected<v;j--){
    const k=Math.floor(rnd(rng)*(j+1)),i=ids[k];ids[k]=ids[j]
    if(occupied.has(i))continue
    if(m.morph)syncWeb(m)
    const release={sp,shape:p.shape/100,diet:p.diet/100,gene:p.gene/100}
    if(!add(m,e.catalog[sp].k,i,undefined,undefined,release))continue
    affected++
   }
  }else if(!['food','voles'].includes(p.type)){
   const zone=new Set(ids);affected=0
   m.animals=m.animals.filter(a=>{
    if(!zone.has(a.i)||a.age<p.minAge||a.age>p.maxAge||!(sp===-1||sp===a.sp||sp===-2-a.k))return true
    if(p.type==='remove'){
     if(hash(a.id^p.seed^Math.imul(m.t,7181))%100>=v)return true
     affected++;retire(m,a,'rimozione');return false
    }
    if(p.type==='energy')a.en=clip(a.en+v,0,a.k?48:22)
    else a[p.type]=v/100
    affected++;return true
   })
  }
  e.journal.push({day:m.t,idx,cells,affected,sp})
 }
 e.meals=e.catalog.map(()=>({large:0,small:0,fruit:0,openDiet:0,forestDiet:0}))
}
function newWorld(seed=1789,map=0,scale=1,geo=false){
 setGrid(scale)
 const m={scale,seed,map,s:seed>>>0,t:0,uid:0,book:{},config:{rain:100,attack:26,mutation:12,growth:100,berries:0,fecundity:100,huntVoles:1},cells:[],animals:[],events:[],history:[],birth:[0,0],death:[0,0],kills:0};
 for(let i=0;i<N;i++){
  const x=i%W,y=i/W|0,phase=(seed%43)/12,river=19+6*Math.sin(y*.255+phase)+3*Math.sin(y*.49+phase);
  let d=Math.abs(x-river)+rnd(m)*.9;
  if(map==1)d=Math.min(Math.hypot((x-11)*.8,y-7),Math.hypot((x-30)*.9,y-17))*.42+rnd(m)*.45;
  if(map==2)d=Math.abs(y-12+Math.sin(x*.31)*3)*.65+rnd(m);
  let water=d<2.1+Math.sin(y*.61)*.52;
  if(map==0)water=water||Math.hypot(x-7,(y-17)*1.3)<3+rnd(m);
  if(scale>1){
   const u=x/W,v=y/H,noise=rnd(m)*.9
   const channel=W*(.49+.12*Math.sin(6*v+phase)+.045*Math.sin(.31*y+phase))
   const delta=H*(.51+.16*Math.sin(u*7+phase)+.035*Math.cos(x*.35))
   const pools=Math.min(Math.hypot((u-.24)*W*.72,(v-.3)*H)-H*.138,Math.hypot((u-.76)*W*.86,(v-.69)*H)-H*.17)
   const islands=Math.sin(x*.29+phase)+Math.sin(y*.37)+.6*Math.sin(x*.7-y*.31)
   const edge=map===0?Math.min(Math.abs(x-channel)-scale,Math.abs(y-delta)-1.4-(u<.55?0:-H)):
    map===1?Math.min(pools,Math.abs(x-channel)-1.7):
    Math.min(Math.abs(y-delta)-scale*(1+u*2),Math.abs(y-H*.32-Math.sin(x*.11)*H*.12)-1.8)
   water=edge+islands*.85+noise<0
  }
  const canopy=scale>1?.1+.21*Math.sin(.21*x+phase)*Math.cos(.25*y)+.12*Math.sin((x+y)*.12):.15+.11*Math.cos(.53*x+y*.35)+.12*Math.sin(y*.55-x*.2)+.18*(x<3||x>36||y<3);
  m.cells.push({water,tree:!water&&rnd(m)<canopy,food:water?0:.3+.68*rnd(m),moist:water?1:.4+.46*rnd(m),ash:0,near:false});
 }
 if(geo)formRelief(m,['ridge','coast','inland'].includes(geo),geo==='arch',geo==='wild',['ridge','coast'].includes(geo)?geo:null)
 initMendel(m);initSoil(m);initFlight(m);initFlora(m);initVoles(m);shore(m);for(let i=0;i<50*scale*scale;i++)add(m,i%50>=44?1:0);record(m);return m
}
function shore(m){m.cells.forEach((c,i)=>c.near=vicini[i].some(j=>m.cells[j].water))}
function add(m,k,i,parent,father,release){
 if(m.animals.length>=N*.45)return false;
 if(i==null){for(let z=0;z<N;z++){let j=Math.floor(rnd(m)*N);if(!m.cells[j].water&&!m.cells[j].rim&&!m.cells[j].tree&&!m.animals.some(a=>a.i==j)){i=j;break}}}
 if(i==null||m.cells[i].water||m.cells[i].rim||m.cells[i].ash)return false;
 const gene=parent&&m.eco?.frozen?parent.gene:parent?clip(parent.gene+(rnd(m)<m.config.mutation/100?(rnd(m)-.5)*.36:0)):.15+rnd(m)*.7;
 m.animals.push({id:++m.uid,i,prev:i,k,gene,age:parent?0:Math.floor(rnd(m)*50),en:parent?(k?16:7):(k?20:8)+rnd(m)*5,gen:parent?parent.gen+1:0,face:rnd(m)<.5?-1:1});
 const a=m.animals.at(-1)
 a.root=parent?.root??a.id
 m.book[a.id]={id:a.id,k,gene,root:a.root,parent:parent?.id??null,gen:a.gen,day:m.t,end:null,cause:null}
 if(m.eco)setTraits(m,a,parent)
 if(release){
  Object.assign(a,release)
  Object.assign(m.book[a.id],release)
 }
 if(m.morph)inherit22(m,a,parent,father)
 if(m.range)born39(m,a,parent,father)
 if(m.divergence)markers40(m,a,parent,father)
 return true
}
function retire(m,a,cause){
 if(m.strata&&cause!=='rimozione')remains37(m,a,cause)
 if(m.soil.active){
  const n=a.reserve||0
  if(cause==='fame'||cause==='età'||cause==='predazione'||cause==='catastrofe'||cause==='sommersione'||cause==='eruzione'){
   m.cells[a.i].litter+=n;m.soil.carcasses+=n
  }else m.soil.exported+=n
  a.reserve=0
 }
 Object.assign(m.book[a.id],{end:m.t,cause})
}
function migrate(m){
 m.book={}
 for(const a of m.animals){
  a.root=a.id
  m.book[a.id]={id:a.id,k:a.k,gene:a.gene,root:a.id,parent:null,gen:a.gen,day:m.t,end:null,cause:null}
 }
 for(const r of m.history)Object.assign(r,{families:null,effective:null,spread:null})
 record(m)
}
function initVoles(m){
 m.voles=Array(N).fill(0)
 m.introduced=m.recruits=m.starved=m.caught=m.removed=0
}
function seedVoles(m,i){
 if(m.cells[i].water||m.cells[i].rim||m.cells[i].ash)return
 const n=Math.min(4,8-m.voles[i])
 m.introduced+=n;m.voles[i]+=n
}
function colonies(m){
 const V=m.voles
 for(let i=0;i<N;i++){
  const n=V[i];if(!n)continue
  const c=m.cells[i],h=hash(m.seed^Math.imul(i,123457)^Math.imul(m.t,0x53ab09d1))
  const need=.009*n,food=c.food
  c.food=Math.max(0,food-need)
  if(m.soil.active)c.litter+=food-c.food
  if(food<need){
   if((h&255)<80){V[i]--;m.starved++}
  }else if((h&255)<n*(m.config.fecundity/10)*(.45+c.moist)){
   let j=i
   if(n>=5||((h>>>8)&7)===0)j=vicini[i][(h>>>12)%vicini[i].length]
   if(!m.cells[j].ash&&!m.cells[j].rim&&!m.cells[j].water&&V[j]<8){V[j]++;m.recruits++}
  }
 }
}
function record(m){
 let h=m.animals.filter(a=>!a.k),v=m.animals.length-h.length;
 let r={day:m.t,hares:h.length,foxes:v,food:+m.cells.reduce((s,c)=>s+c.food,0).toFixed(2),vigilance:h.length?+(h.reduce((s,a)=>s+a.gene,0)/h.length).toFixed(4):null,kills:m.kills,haresBorn:m.birth[0],foxesBorn:m.birth[1],haresLost:m.death[0],foxesLost:m.death[1]};
 const counts=new Map()
 for(const a of h)counts.set(a.root,(counts.get(a.root)||0)+1)
 const avg=h.reduce((s,a)=>s+a.gene,0)/h.length
 r.families=counts.size
 r.effective=h.length?+Math.exp([...counts.values()].reduce((s,n)=>s-n/h.length*Math.log(n/h.length),0)).toFixed(4):0
 r.spread=h.length?+Math.sqrt(h.reduce((s,a)=>s+(a.gene-avg)**2,0)/h.length).toFixed(4):null
 Object.assign(r,{voles:m.voles.reduce((s,n)=>s+n,0),caught:m.caught,recruits:m.recruits,starved:m.starved,introduced:m.introduced,removed:m.removed})
 Object.assign(r,plantStats(m),flightStats(m),soilStats(m),genetics(m),splitStats(m),phenologyStats(m),nectarStats(m),nestingStats(m),forestStats(m),geoStats(m))
 if(m.eco)ecoRecord(m,r)
 if(m.history.at(-1)?.day==m.t)m.history.pop();m.history.push(r);census(m,r);return r
}
function advance(m){
 if(N!==m.cells.length)setGrid(m.scale)
 const C=m.cells,p=m.config;
 if(m.bio)restoreWeb(m)
 if(m.guide)m.guide.pending=[]
 if(m.herb)setBees(m,m.morph.rules.bees43)
 m.t++;const warmth=.76+.24*Math.sin((m.t+7)*Math.PI/60),rain=p.rain*.01*(.55+.9*hash(m.seed^Math.imul(m.t,0x88fa2271))/4294967296);
 if(m.beh)m.beh.daily={contacts:0,gifts:0,energy:0,offers:0,pairs:0}
 if(m.bio){syncWeb(m);m.bio.daily={}}
 if(m.eco)applyEvents(m)
 if(m.planet)planetDay38(m)
 if(m.geo)hydroDay(m,rain)
 if(m.niche)dawn32(m)
 for(let idx=0;idx<N;idx++){
  const c=C[idx]
  if(c.water)continue;
  if(!m.geo)c.moist=clip(c.moist*.89+rain*.081*(m.split&&!east(idx)?m.split.west/100:1)+(c.near?.047:0)-.022*warmth);
  if(c.ash){c.ash--;continue}
  const growth=m.geo?clip((c.temp+1)/17)*clip(1-c.snow*4)*clip(1-(c.ice38||0)*4):warmth
  if(m.soil.active)cycle(m,c,growth)
  pasture(m,c,clip(c.food+(.026+.11*c.food)*(1-c.food)*growth*(c.regrowth??1)*(.08+c.moist)*p.growth*.01*(c.tree?.52:1)-.012*Math.max(0,.35-c.moist)));
 }
 if(m.niche&&m.morph.rules.farm)for(const [i,id] of Object.entries(m.niche.plots)){
  const c=C[i],before=c.food
  const bonus=.085*(m.mosaic?factor34(m,id,c):1)*clip((c.temp+1)/17)*clip(1-4*c.snow)*c.moist*(1-before)*(c.regrowth??1)*p.growth*.01
  pasture(m,c,clip(before+bonus))
  m.niche.daily.gain+=c.food-before;m.niche.sites[id].farm.total+=c.food-before
 }
 if(m.crisis)dawn35(m)
 if(m.range)dawn39(m)
 if(m.strata)catastrophe37(m)
 botany(m,warmth)
 if(m.forest)forestDay(m)
 const active=m.introduced>0
 if(active)colonies(m)
 const occ=Array(N).fill(null),animals=m.animals;
 for(let a of animals){a.prev=a.i;occ[a.i]=a}
 if(m.radio)signalDay27(m,occ)
 if(m.collective)start28(m,occ)
 let order=animals.slice();
 for(let n=order.length-1;n>0;n--){let j=Math.floor(rnd(m)*(n+1));[order[n],order[j]]=[order[j],order[n]]}
 for(let a of order){
  if(a.dead)continue;
  if(m.bio){bioStep(m,a,occ);continue}
  a.age++;let k=a.k,i=a.i;
  if(m.eco&&k)feeding(a,0,0)
  a.en-=k?.37+.15*a.gene:.32+.15*a.gene;
  if(m.eco)a.en-=.06*Math.abs(a.shape-.5)+.03*Math.abs(a.diet-.5)
  if(a.en<=0||a.age>(k?220:115)){retire(m,a,a.en<=0?'fame':'età');a.dead=true;occ[i]=null;m.death[k]++;continue}
  let target=i,best=-Infinity;
  for(let j of [i,...vicini[i]]){
   let c=C[j],o=occ[j];if(c.water||c.rim||c.ash||(o&&o!==a&&(!k||o.k)))continue;
   let signal=0;
   for(let z of vicini[j])if(occ[z]&&occ[z].k!==k)signal++;
   let score=rnd(m)*.52+(k?(o&&!o.k?6:signal*(.4+a.gene)+p.huntVoles*m.voles[j]*.105+(p.berries&&c.tree?c.food*p.berries*.006:0)):(c.food*.95+(c.tree?.09:0)-signal*(.15+1.6*a.gene)));
   if(m.eco){
    if(k)score+=o&&!o.k?2*(a.diet-(c.coupling??1)*Math.abs(a.shape-o.shape)):(.5-a.diet)*m.voles[j]*.18
    else score+=(c.tree?-1:1)*(.38*(a.diet-.5)+.18*(a.shape-.5))
   }
   if(m.geo)score-=.25*clip(c.snow)+.12*clip((c.z-1700)/1000)+.16*clip((c.temp-28)/8)
   if(score>best){best=score;target=j}
  }
  let prey=occ[target];
  if(k&&prey&&!prey.k){
   let prob=clip(p.attack*.01*(1.16+.42*a.gene-.68*prey.gene)*(C[target].tree?.4:1)*(m.eco?ecoHit(a,prey,C[target]):1));
   if(rnd(m)<prob){if(m.eco){m.eco.meals[a.sp].large++;a.right+=6.4}retire(m,prey,'predazione');prey.dead=true;m.kills++;m.death[0]++;a.en=Math.min(48,a.en+6.4)}
   else target=i
  }
  occ[i]=null;occ[target]=a;a.i=target;
  if(target%W!=i%W)a.face=Math.sign(target%W-i%W);
  if(k&&p.huntVoles&&m.voles[target]&&!(prey&&!prey.k)&&hash(m.seed^Math.imul(a.id,0x317a5)^Math.imul(m.t,0x530ab))%1000<Math.min(800,120*m.voles[target])*(.75+.5*a.gene)*(m.eco?(1.65-1.3*a.diet)*(C[target].pressure??1):1)){
   if(m.eco){m.eco.meals[a.sp].small++;a.left+=1.55}
   m.voles[target]--;m.caught++;a.en=Math.min(48,a.en+1.55)
  }
  if(k&&p.berries&&C[target].tree&&a.en<24){
   const fruit=Math.min(C[target].food,.44*p.berries/100,(24-a.en)/1.6)
   if(m.eco)m.eco.meals[a.sp].fruit+=fruit*1.6
   digest(m,C[target],a,fruit);C[target].food-=fruit;a.en+=fruit*1.6
  }
  if(!k){let eaten=Math.min(C[target].food,.69);digest(m,C[target],a,eaten);C[target].food-=eaten;a.en=Math.min(22,a.en+eaten*1.56*(m.eco?.76+.48*(C[target].tree?1-a.diet:a.diet):1));if(m.eco){m.eco.meals[a.sp][C[target].tree?"forestDiet":"openDiet"]+=eaten;feeding(a,C[target].tree?eaten:0,C[target].tree?0:eaten)}}
  if(a.age>(k?34:14)&&a.en>(k?38:15)&&animals.length<N*.45){
   let sites=vicini[target].filter(j=>!C[j].water&&!C[j].rim&&!C[j].ash&&!occ[j]);
   if(sites.length){let j=sites[Math.floor(rnd(m)*sites.length)];if(add(m,k,j,a)){occ[j]=animals.at(-1);a.en-=k?18:8;m.birth[k]++}}
  }
 }
 m.animals=animals.filter(a=>!a.dead)
 if(m.collective)end28(m,occ)
 if(m.range)census39(m,occ)
 if(m.divergence&&m.t%6===0)sample40(m)
 if(m.strata)geology37(m)
 if(m.planet&&(m.t%6===0||m.planet.ash.length||m.t===m.morph.rules.pulse37))frame38(m)
 if(m.museum)museumDay41(m)
 if(m.tree)treeDay42(m)
 if(m.herb)tally43(m)
 if(m.guide)census44(m)
 if(m.culture)cultureDay(m,occ)
 if(m.beh)finish25(m,occ)
 if(m.bio){m.bio.history.push(m.bio.daily);delete m.bio.daily}
 if(m.rad&&m.t%m.rad.period===0)radStep(m)
 if(m.arch&&m.t%30===0)islandGeneration(m.arch,m.seed,m.t,m.geo.heat)
 return record(m)
}
function intervene(m,action,i,value){
 if(N!==m.cells.length)setGrid(m.scale)
 if(action in m.config)m.config[action]=value;
 else if(m.geo&&['wind','heat'].includes(action))m.geo[action]=value
 else if(m.forest&&['disperse','delay','threshold'].includes(action))m.forest[action==='disperse'?'carry':action]=value
 else if(m.hives&&['radius','winter','exclusive'].includes(action))m.hives[action]=value
 else if(m.nectar&&['supply','local','empty'].includes(action))m.nectar[action]=value
 else if(m.pheno?.variable&&['drift','preference'].includes(action))m.pheno[action]=value
 else if(m.pheno&&['sync','selection'].includes(action)){
  m.pheno[action]=value
  for(const a of m.flora.plants)if(a)a.bloom=inBloom(m,a)&&a.age>=12&&a.health>.45
 }
 else if(m.split&&['closed','filter','west'].includes(action))m.split[action]=value
 else if(action==='suolo')startSoil(m)
 else if(action==='genotipo'){
  if(!sowGenotype(m,i,value))return false
 }else if(action==='bombi')setBees(m,value)
 else if(action==='isole'){
  for(let y=1;y<H;y+=3)for(let x=1;x<W;x+=3){
   const j=y*W+x
   sow(m,j,hash(m.seed^j)%2 ? .8 : .2)
  }
 }else if(action=='fioritura'){
  for(let j=0;j<N;j++){
   const h=hash(m.seed^Math.imul(j+1,0x7613af93))
   if(h%5===0)sow(m,j,(h>>>31) ? .8 : .2)
  }
 }else if(action==='oro'||action==='viola'){
  if(!sow(m,i,action==='oro'?.8:.2))return false
 }else if(action==='estirpa'){clearFlora(m,i)}
 else if(action=='colonie'){
  for(let j=0;j<N;j++)if(hash(m.seed^Math.imul(j,65437))%20===0)seedVoles(m,j)
 }else if(action=='arvicole'){
  if(m.cells[i].water||m.cells[i].rim||m.cells[i].ash||m.voles[i]>=8)return false
  seedVoles(m,i)
 }else if(action=='lepre'||action=='volpe'){
  if(m.animals.some(a=>a.i===i)||!add(m,+(action=='volpe'),i))return false
 }else if(action=='imbuto'){
  const hares=m.animals.filter(a=>!a.k)
  const score=a=>hash(m.seed^Math.imul(m.t,31337)^Math.imul(a.id,0x85157af5))
  const removed=new Set(hares.sort((a,b)=>score(a)-score(b)).slice(0,Math.floor(hares.length*.75)))
  m.animals=m.animals.filter(a=>{
   if(!removed.has(a))return true
   retire(m,a,'collo di bottiglia');return false
  })
 }else if(action=='rimuovi'||action=='escludi'){
  m.animals=m.animals.filter(a=>{
   if(action=='escludi'?!a.k:a.i!==i)return true
   retire(m,a,'rimozione');return false
  })
 }
 else for(let j of [i,...vicini[i]]){
  let c=m.cells[j]
  if(c.rim)continue
  if(m.geo&&(c.sea||c.river)&&action==='prato')continue
  if(action==='compost'&&!c.water){
   startSoil(m);c.litter+=.8;m.soil.added+=.8
  }
  if(m.soil.active){
   if(action==='acqua'&&!m.animals.some(a=>a.i===j)){
    m.soil.exported+=c.food+c.litter+c.humus+c.mineral
    c.litter=c.humus=c.mineral=0
   }
   if(action==='prato'){
    m.soil.exported+=c.food;m.soil.added+=.85
   }
   if(action==='fuoco'&&!c.water){c.mineral+=c.food+c.litter;c.litter=0}
  }
  if(action=='acqua'&&!m.animals.some(a=>a.i===j))Object.assign(c,{water:true,moist:1,food:0,tree:false,ash:0});
  if(action=='prato')Object.assign(c,{water:false,tree:false,ash:0,food:.85});
  if(m.hives&&(c.water||action==='fuoco'))m.hives.sites.forEach((s,k)=>{
   if(s.i!==j)return
   s.ruined=true;s.spent+=s.store;s.store=0
   m.flight.bees=m.flight.bees.filter(b=>b.home!==k)
  })
  if(c.water||action=='fuoco'){clearFlora(m,j);m.removed+=m.voles[j];m.voles[j]=0}
  if(!c.water){
   if(action=='bosco'){c.tree=true;c.ash=0}
   if(action=='fuoco'){c.ash=18;c.food=0;c.tree=false}
   if(action=='pioggia')c.moist=1;
  }
  if(m.forest)editForest(m,j,action)
 }
 shore(m);m.events.push({day:m.t,action,i,value});if(m.herb)tally43(m);record(m);return true
}
// Un individuo radicato e un seme in attesa per cella. Nessuna estrazione dal generatore animale.
function initFlora(m){
 m.config.pollen=100
 m.flora={plants:Array(N).fill(null),bank:Array(N).fill(null),planted:0,born:0,lost:0,deposited:0,failed:0}
}
function sow(m,i,gene){
 const c=m.cells[i],f=m.flora
 if(c.water||c.rim||c.ash||f.plants[i])return false
 f.plants[i]={ancestry:m.split?east(i):undefined,...(m.diploid?{pair:gene>.5?[3,3]:[0,0]}:{}),gene,age:18,gen:0,health:.85,bloom:m.t%120<65}
 if(m.pheno){const a=f.plants[i];if(m.pheno.variable)Object.assign(a,founderTime(m,i));else a.onset=calendar(m,i);a.bloom=inBloom(m,a)}
 if(m.nectar)Object.assign(f.plants[i],{reward:rewardAt(m,i),stock:0})
 if(m.split)linkPlant(m,f.plants[i],i)
 f.planted++
 return true
}
function clearFlora(m,i){
 const f=m.flora
 if(f.plants[i]){if(m.nectar)m.nectar.lost+=f.plants[i].stock;f.plants[i]=null;f.lost++}
 if(f.bank[i]){f.bank[i]=null;f.failed++}
}
function initFlight(m){
 m.flight={bees:[],visits:0,deliveries:0,beeSeeds:0,farSeeds:0,hits:Array(N).fill(0)}
 m.config.carry=1
}
function flightStats(m){
 const {bees,visits,deliveries,beeSeeds,farSeeds}=m.flight
 return {bees:bees.length,visits,deliveries,beeSeeds,farSeeds}
}
function setBees(m,n){
 const bees=m.flight.bees
 const available=m.hives?.sites.map((s,i)=>i).filter(i=>!m.hives.sites[i].ruined)
 if(m.hives&&!available.length)return
 if(n<bees.length)bees.length=n
 while(bees.length<n){
  const id=m.nectar?++m.nectar.next:bees.length+1,i=hash(m.seed^Math.imul(id,73939133))%N
  let home=i;while(m.cells[home].rim)home=(home+1)%N
  bees.push({id,i:home,prev:home,load:null,trail:[home]})
  if(m.hives)nestWorker(m,bees.at(-1),available[(bees.length-1)%available.length])
  else if(m.nectar)bees.at(-1).energy=42
  if(m.pheno?.variable)Object.assign(bees.at(-1),{bias:hash(m.seed^Math.imul(id,38571))%5-2,visits:0})
 }
}
function distance(i,j){return Math.max(Math.abs(i%W-j%W),Math.abs((i/W|0)-(j/W|0)))}
function forage(m,key){
 const F=m.flight,P=m.flora.plants,deliveries=new Map()
 if(!m.nectar&&m.pheno?.variable&&m.t%120===0)beeGeneration(m,key)
 for(let n=0;n<F.bees.length;n++){
  const bee=F.bees[(n+m.t)%F.bees.length],i=bee.i
  bee.prev=i
  if(m.t%120>=65){bee.load=null;bee.trail=[i];continue}
  if(m.hives){
   const home=m.hives.sites[bee.home].i
   if(bee.cargo>=18||m.t%120>=53||distance(home,i)>m.hives.radius)bee.returning=true
   if(bee.returning){
    bee.i=i+Math.sign(home%W-i%W)+W*Math.sign((home/W|0)-(i/W|0))
    bee.trail.push(bee.i);if(bee.trail.length>7)bee.trail.shift()
    dock(m,bee);continue
   }
  }
  if(bee.load&&m.t-bee.load.day>5)bee.load=null
  const h=hash(key^Math.imul(bee.id,0x33a57b))
  let best=-Infinity,target=-1
  for(let y=Math.max(0,(i/W|0)-5);y<=Math.min(H-1,(i/W|0)+5);y++){
   for(let x=Math.max(0,i%W-5);x<=Math.min(W-1,i%W+5);x++){
    const j=y*W+x,a=P[j]
    if(!a?.bloom||deliveries.has(j)||(m.nectar?!m.nectar.empty&&!a.stock:a.refill>m.t)||bee.load?.i===j)continue
    if(m.hives&&!withinTerritory(m,bee.home,j))continue
    const affinity=m.herb&&m.morph.rules.match43&&+m.herb.records[a.bot].dna[2]===bee.id%5?2.8:0
    const score=affinity+(m.nectar?a.stock/5:0)+(m.pheno?.preference?bee.bias*(a.gene>=.5?1:-1):0)+7-distance(i,j)+a.health+(hash(h^j)%1000)/600
    if(score>best){best=score;target=j}
   }
  }
  if(target<0){
   const steps=m.hives?vicini[i].filter(j=>withinTerritory(m,bee.home,j)):vicini[i]
   bee.i=steps.length?steps[h%steps.length]:i
  }
  else bee.i=i+Math.sign(target%W-i%W)+W*Math.sign((target/W|0)-(i/W|0))
  if(m.cells[bee.i].rim)bee.i=i
  bee.trail.push(bee.i);if(bee.trail.length>7)bee.trail.shift()
  if(bee.i!==target)continue
  const a=P[target]
  if(m.pheno?.variable)bee.visits++
  if(m.nectar){
   const amount=Math.min(6,a.stock,m.hives?18-bee.cargo:168-bee.energy)
   if(!a.stock)m.nectar.emptyVisits++
   a.stock-=amount;m.nectar.taken+=amount
   if(m.hives){
    const s=m.hives.sites[bee.home]
    bee.cargo+=amount;s.visits++;s.rangeSum+=distance(s.i,target)
   }else bee.energy+=amount
  }else a.refill=m.t+2
  F.visits++;F.hits[target]++
  if(m.guide)link44(m,'bombi','V'+(1+m.herb.records[a.bot].branch),'visita')
  if(m.herb){m.herb.visits++;m.herb.nodes[m.herb.records[a.bot].branch].visits++}
  if(bee.load&&m.config.carry&&m.config.pollen&&(!m.split?.closed||east(target)===east(bee.load.i))){
   deliveries.set(target,bee.load);F.deliveries++
  }
  bee.load={bot:a.bot,reward:a.reward,duration:a.duration,onset:a.onset,node:a.node,i:target,ancestry:a.ancestry,day:m.t,gene:a.gene,gen:a.gen,pair:a.pair}
 }
 return deliveries
}
function botany(m,warmth){
 const f=m.flora,P=f.plants,B=f.bank,C=m.cells
 if(!f.planted&&!m.flight.bees.length)return
 const season=m.t%120,flowering=season<65
 const key=m.seed^Math.imul(m.t,0x793fa911)
 const proposals=new Map()
 for(let i=0;i<N;i++){
  const c=C[i],a=P[i],b=B[i]
  if(!a&&!b)continue
  if(a){
   const traits=m.herb&&m.morph.rules.selection43?m.herb.records[a.bot].dna:null
   const stress=Math.max(0,.39-.36*a.gene-c.moist+(traits ? .04*(1.5-Number(traits[5])):0))
   a.age++
   a.health=clip(a.health+.035*warmth*(1-.55*a.gene)*(c.tree?.48:1)-.17*stress-.008)
   if(a.health<=0||a.age>(m.pheno?165:105)){if(m.nectar)m.nectar.lost+=a.stock;P[i]=null;f.lost++}
   else{
    a.bloom=(!m.geo||c.temp>3)&&(m.pheno?inBloom(m,a):flowering)&&a.age>=12&&a.health>.45&&(!traits||season>=3*Number(traits[4])&&season<50+3*Number(traits[4]))
    if(m.nectar)secrete(m,a)
    // Le radici assorbono acqua, la parte aerea contribuisce al pascolo.
    c.moist=clip(c.moist-.006*a.health)
    pasture(m,c,clip(c.food+.013*a.health*(1-.65*a.gene)*warmth))
   }
  }
  if(b){
   b.wait++
   if(b.wait>70){B[i]=null;f.failed++}
   else if(!P[i]&&b.wait>=4&&season<90&&c.moist>.32-.27*b.gene){
    if(m.split&&b.hybrid)m.split.hybridBorn++
    P[i]={reward:b.reward,stock:m.nectar?0:undefined,duration:b.duration,onset:b.onset,node:b.node,ancestry:b.ancestry,gene:b.gene,pair:b.pair,age:0,gen:b.gen,health:.55,bloom:false}
    if(m.herb)root43(m,P[i],i,false,b.embryo)
    B[i]=null;f.born++
   }
  }
 }
 // Tutti i fiori scelgono su uno stesso stato. Conflitti risolti per sorteggio.
 const deliveries=m.flight.bees.length?forage(m,key):null
 if(m.hives)settleNests(m,key)
 else if(m.nectar)settleBees(m,key)
 if(!flowering||!m.config.pollen)return
 for(let i=0;i<N;i++){
  const a=P[i];if(!a?.bloom)continue
  const h=hash(key^Math.imul(i+1,0x73c1ac27))
  const offPeak=m.pheno?.selection&&(season>=32)!==Boolean(m.pheno.contrast&&east(i))
  const rate=m.pheno?(offPeak?.025:.42):.24
  if(h/4294967296>=rate*m.config.pollen/100*(1-.55*a.gene))continue
  const mates=vicini[i].filter(j=>P[j]?.bloom&&(!m.split?.closed||east(i)===east(j)))
  const donor=deliveries?.get(i)
  if(!donor&&(!mates.length||(m.nectar&&hash(h^13595)%100>=m.nectar.local)))continue
  const source=donor?.i??mates[hash(h^17)%mates.length]
  const mate=donor||P[source],s=m.split
  let hybrid=false,ancestry
  if(s){
   s.attempts++
   if(s.filter&&Math.abs(dosage(a)-dosage(mate))===2){s.blocked++;continue}
   hybrid=Math.abs(a.ancestry-mate.ancestry)===1
   ancestry=(a.ancestry+mate.ancestry)/2
  }
  const r=hash(h^91),x=i%W+r%5-2,y=(i/W|0)+(r>>>8)%5-2
  if(x<0||x>=W||y<0||y>=H)continue
  const j=x+y*W
  if(C[j].water||C[j].rim||C[j].ash||B[j]||(s?.closed&&east(i)!==east(j)))continue
  const rank=hash(h^621)
  if(proposals.has(j)&&proposals.get(j).rank<=rank)continue
  const delta=hash(h^36)/4294967296<m.config.mutation/100?(hash(h^58)/4294967296-.5)*.36:0
  const pair=m.diploid?[gamete(a.pair,m.config.cross,m.config.mutation,hash(h^743)),gamete(mate.pair,m.config.cross,m.config.mutation,hash(h^8931))]:undefined
  const gene=pair?express(pair):clip(((hash(h^32)&1)?a:mate).gene+delta)
  proposals.set(j,{...(m.herb?{embryo:embryo43(m,a.bot,mate.bot,donor?'bombo':'locale',h)}:{}),...inheritReward(m,a,mate,h),...inheritTime(m,a,mate,h),mother:a.node,father:mate.node,ancestry,hybrid,across:east(i)!==east(source),dispersed:east(j)!==east(i),pair,via:donor?distance(i,donor.i):0,rank,gene,gen:1+Math.max(a.gen,mate.gen),wait:0})
 }
 for(const [j,b] of proposals){B[j]=b;f.deposited++;
  if(m.herb&&b.via)m.herb.carried++
  if(m.split){
   linkPlant(m,b,j,b.mother,b.father)
   if(b.hybrid)m.split.hybridSeeds++
   if(b.across)m.split.crossed++
   if(b.dispersed)m.split.moved++
  }
  if(b.via)m.flight.beeSeeds++;if(b.via>1)m.flight.farSeeds++}
}
function plantStats(m){
 const f=m.flora
 let plants=0,seeds=0,blooms=0,sum=0
 if(f.planted)for(let i=0;i<N;i++){
  const a=f.plants[i]
  if(a){plants++;sum+=a.gene;if(a.bloom)blooms++}
  if(f.bank[i])seeds++
 }
 return {plants,seeds,blooms,tolerance:plants?+(sum/plants).toFixed(4):null,germinated:f.born,plantLoss:f.lost}
}

if(typeof module!='undefined')module.exports={sites47,scene47,campaign46,measures46,brief46,faculty46,report45,forecast45,init45,guideWorld,snapshot44,network44,changes44,herbWorld,treeWorld,branch42,title42,rename42,common42,newick42,museumWorld,divergenceWorld,gap40,trial40,rangeWorld,planetWorld,strataWorld,pulse37,archiveWorld,crisisWorld,shock35,mosaicWorld,herdWorld,nicheWorld,guildWorld,clanWorld,societyWorld,collectiveWorld,jobs28,voicesWorld,dialect27,interpret27,tones27,contexts27,cultureWorld,distance26,ways26,behaviorWorld,instincts25,ontoWorld,growth24,age24,developmentWorld,meiosis23,develop23,mate23,morphWorld,phenotype,tune22,dna22,keys22,bioWorld,webSnapshot,checkWeb,commitWeb,bioCost,ecoWorld,eventArea,validEvent,queueEvent,ecoHit,radiationWorld,radStep,lineages,archipelagoWorld,islandGeneration,observatoryWorld,continentWorld,region,forestWorld,nestWorld,nectarWorld,evolvingWorld,phenologyWorld,openValleys,splitWorld,geneticWorld,gamete,express,newWorld,advance,intervene,initVoles}
