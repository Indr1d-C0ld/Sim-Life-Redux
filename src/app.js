let splitGoal=0,censusDay=null
let seedTrace=null
let nestFocus=0
const $=id=>document.getElementById(id),copy=structuredClone
let plantRoot=null,plantNode=null
let tracked=null
let m=newWorld(),control=null,start=null,running=false,tool='osserva',mode=0,focus=-1,frame=0,last=0,anim=0,next=0,drag=false
const defs={cross:['Ricombinazione',50],decay:['Decomposizione',100],pollen:['Impollinazione',100],fecundity:['Natalità delle arvicole',200],rain:['Precipitazioni',200],growth:['Ricrescita',200],berries:['Frutti per le volpi',100],attack:['Caccia di base',100],mutation:['Mutazione',100]}
const defaults={...m.config}
function pause(){splitGoal=0;quickRun=0;running=false;$('go').textContent='▶ Avvia';$('one').disabled=false}
function day(){advance(m);if(control)advance(control);if(m.divergence)award40(m);anim=performance.now();refresh()}
$('go').onclick=()=>{if(running)return pause();running=true;next=0;$('go').textContent='Ⅱ Pausa';$('one').disabled=true}
$('one').onclick=day
for(const [id,n] of Object.entries({ten:10,month:30,year:120,years:600})){
 $(id).onclick=()=>{
  if(W>40)return fastForward(n)
  pause()
  for(let i=0;i<n;i++){advance(m);if(control)advance(control);if(m.divergence)award40(m)}
  anim=-1000;refresh();notice('Avanzamento di '+n+' giorni · Giorno '+m.t)
 }
}
function notice(t){$('note').textContent=t}
function update(k,val){intervene(m,k,null,+val);refresh();notice('Giorno '+m.t+' · '+defs[k][0]+' '+val+'%')}
for(let [k,[label,max]] of Object.entries(defs)){
 if(k!=='decay'&&k!=='cross')$('controls').insertAdjacentHTML('beforeend','<label class="row" for="'+k+'">'+label+'<output id="'+k+'Val"></output></label><input id="'+k+'" type="range" min="0" max="'+max+'">')
 $(k).oninput=()=>update(k,$(k).value)
}
$('normal').onclick=()=>{intervene(m,'huntVoles',null,1);intervene(m,'carry',null,1);for(let k in defs)update(k,defaults[k]);notice('Parametri iniziali ripristinati')}
$('fruit').onclick=()=>update('berries',100)
$('dry').onclick=()=>update('rain',35);$('wet').onclick=()=>update('rain',175)
$('exclude').onclick=()=>{intervene(m,'escludi');refresh();notice('Volpi rimosse al giorno '+m.t)}
$('fork').onclick=()=>{pause();control=copy(m);start=copy(m);refresh();notice('Controllo creato. Modifica un parametro e avvia.')}
$('rewind').onclick=()=>{pause();if(!start&&m.survey)return launchReserve(m.seed,m.map,m.scale,m.eco?ecoGeography(m):m.rad?.kind??(m.arch?(m.arch.spec?'arch':'classic'):m.geo.inland));control=copy(start);m=copy(start);if(start.contactTrial){delete m.contactTrial;delete control.contactTrial;m.arch.flow=25}if(start.eastWind){delete m.eastWind;delete control.eastWind;intervene(control,'wind',null,-1)}if(start.localSeed){delete m.localSeed;delete control.localSeed;intervene(control,'disperse',null,false)}if(start.shortRange){delete m.shortRange;delete control.shortRange;intervene(control,'radius',null,4)}if(start.noCarry){delete m.noCarry;delete control.noCarry;intervene(control,'carry',null,0)}if(start.syncControl){delete m.syncControl;delete control.syncControl;intervene(control,'sync',null,true)}reset()}
function reset(view){if(window.job46)stop46();if(typeof stopStudy45==="function"&&window.activeStudy45)stopStudy45();$('open40').hidden=!m.divergence;$('preLabel40').hidden=!m.divergence;resetCamera(view);if(m.bio)syncDraft();if(m.eco){watchEvent=-1;setupEco()};if(m.rad){station=0;radSelected=null;radCache=null}censusDay=null
 if(m.survey){$('countLabel39').hidden=!m.range;$('sizeWorld').value=m.scale;$('geography').value=m.eco?ecoGeography(m):m.rad?.kind??(m.arch?'arch':m.geo.inland?'inland':'island')}
 $('scale').value=m.scale||1;seedTrace=null;plantRoot=null;plantNode=null;if(tool==='genotipo')$('tools').firstElementChild.click();tracked=null;terrainCache=null;anim=-1000;focus=-1;notice('');refresh()}
$('new').onclick=()=>{pause();let seed=clip(Math.floor(+$('seed').value),0,4294967295);m=newWorld(seed,$('map').selectedIndex,+$('scale').value);start=control=null;reset()}
$('random').onclick=()=>{$('seed').value=crypto.getRandomValues(new Uint32Array(1))[0]}
function buttons(id,labels,choose){
 Object.entries(labels).forEach(([k,label],j)=>{let b=document.createElement('button');b.textContent=label;b.className=j?'':'on'
 b.onclick=()=>{for(let btn of $(id).children)btn.className='';b.className='on';choose(k)};$(id).append(b)})
}
buttons('views',['Paesaggio','Umidità','Pascolo','Colonie','Flora','Voli','Suolo','Origini'],k=>{mode=+k;$('layer').value='0'})
buttons('tools',{osserva:'Osserva',lepre:'+ Lepre',volpe:'+ Volpe',bosco:'Bosco',prato:'Prato',acqua:'Lago',pioggia:'Irriga',fuoco:'Fuoco',rimuovi:'Rimuovi',arvicole:'+ Arvicole',oro:'+ Oro',viola:'+ Viola',estirpa:'Estirpa',compost:'Compost'},k=>{tool=k;notice('Strumento · '+k)})
function inspect(){
 for(const [key,a] of [['grass43',m.flora?.plants[focus]],['trunk43',m.forest?.wood[focus]]]){
  const button=$(key),r=m.herb?.records[a?.bot]
  button.hidden=!r
  if(r){
   button.textContent='Erbario · '+m.herb.nodes[r.branch].common+' #'+r.id
   button.onclick=()=>{
    pause();branchId43=r.branch;specimen43=r.id;show43()
    $('scroll43').scrollTop=+$('tree43').dataset.pos*$('tree43').clientWidth/440-128
    $('lab43').scrollIntoView()
   }
  }
 }
 if(focus<0){$('read').textContent='Scegli una cella per osservare terreno, risorse e tratti ereditari.';return}
 let c=m.cells[focus],a=m.animals.find(a=>a.i===focus)
 $('read').textContent='['+focus%W+', '+Math.floor(focus/W)+'] '+(c.water?'Acqua':c.ash?'Bruciato · '+c.ash+' giorni':c.tree?'Bosco':'Prato')+'　Umidità '+Math.round(c.moist*100)+'%　Pascolo '+Math.round(c.food*100)+'% · Arvicole '+m.voles[focus]+(a?'　'+(m.eco?m.eco.catalog[a.sp].name:a.k?'Volpe':'Lepre')+' #'+a.id+' · gen. '+a.gen+' · età '+a.age+' · energia '+a.en.toFixed(1)+' · '+(a.k?'fiuto ':'vigilanza ')+a.gene.toFixed(2):'')
 if(m.eco&&a)$('read').textContent+=' · '+m.eco.catalog[a.sp].name+' · forma '+percent(a.shape)+' · dieta '+percent(a.diet)
 if(c.rim)$('read').textContent+=' · Margine naturale protetto'
 if(m.rad)for(const p of m.rad.patches){
  const k=p.sites.indexOf(focus)
  if(k>=0&&k<p.adults.length)$('read').textContent+=' · Aurea L'+p.adults[k]+' · '+radDescribe(m.rad.nodes[p.adults[k]])
 }
 if(m.arch)for(const [j,p] of m.arch.pops.entries()){
  const idx=p.sites.indexOf(focus)
  if(idx>=0)$('read').textContent+=' · Farfalla di '+islands[j]+' · '+['dd','Dd','DD'][wingCopies(p.genes[idx])]+(p.calls?' · Segnale '+callValue(p.calls[idx]):'')
 }
 if(m.soil.active){
  $('depth').textContent='SEZIONE · RIGA '+Math.floor(focus/W)
  $('read').textContent+=' · Minerali '+c.mineral.toFixed(2)+' · Lettiera '+c.litter.toFixed(2)+' · Humus '+c.humus.toFixed(2)
 }
 if(m.forest){
  const a=m.forest.wood[focus]
  if(a)$('read').textContent+=' · '+(a.age<90?'Giovane · crescita '+a.age+'/90':'Albero adulto · frutti '+a.fruit)
  if(m.forest.bank[focus]!=null)$('read').textContent+=' · Seme in attesa'
 }
 if(m.geo)$('read').textContent+=' · '+(m.geo.inland&&c.sea?'Lago':regions[region(c)])+' · '+c.z+' m · '+c.temp.toFixed(1)+' °C · flusso '+c.flow.toFixed(2)
 if(m.flight.hits[focus])$('read').textContent+=' · Visite '+m.flight.hits[focus]
 const plant=m.flora.plants[focus],seed=m.flora.bank[focus]
 if(plant)$('read').textContent+=' · '+(plant.bloom?'In fiore':'Pianta')+' · gen. '+plant.gen+' · età '+plant.age+' · vigore '+Math.round(plant.health*100)+'% · tolleranza '+plant.gene.toFixed(3)
 if(m.split&&plant)$('read').textContent+=' · Quota est '+percent(plant.ancestry)+timingLabel(plant)
 if(m.nectar&&plant)$('read').textContent+=' · Nettare '+plant.stock+'/12'
 if(plant?.pair)$('read').textContent+=' · '+pairName(plant.pair)
 if(seed?.pair)$('read').textContent+=' · Seme '+pairName(seed.pair)
 if(seed)$('read').textContent+=' · Seme da '+seed.wait+' giorni, tolleranza '+seed.gene.toFixed(3)
}
function point(e){
 const b=$('scene').getBoundingClientRect()
 const u=clip((e.clientX-b.left)/b.width,0,.999999),v=clip((e.clientY-b.top)/b.height,0,.999999)
 const i=Math.floor((camera.x+u*640/camera.zoom)/16)+W*Math.floor((camera.y+v*400/camera.zoom)/16)
 if(i===focus&&e.type=='pointermove')return
 if(e.type==='pointerdown'&&tool==='osserva'){
  if(m.hives){
   const j=m.hives.sites.findIndex(s=>s.i===i)
   if(j>=0)$('homes').children[j].click()
  }
  if(m.forest){
   seedTrace=m.forest.wood[i]?.node??m.forest.bank[i]
   describeSeed()
  }
  if(m.split)selectPlant(i)
  if(m.flora.plants[i]?.pair){
   $('mother').value=[...m.flora.plants[i].pair].sort((a,b)=>b-a).join('')
   predict()
  }
  tracked=m.animals.find(a=>a.i===i)?.id??null
  if(m.morph&&tracked)lookup22(tracked)
  diary()
 }
 focus=i
 if(m.bio)refreshStudio()
 if(m.eco&&tool==='osserva'){$('evx').value=i%W;$('evy').value=i/W|0;updateEvent()}
 if(drag&&tool!='osserva'){
  if(!intervene(m,tool,i,tool==='genotipo'?selectedPair('mother'):undefined))notice('Cella non disponibile o popolazione al limite.')
  else{if(['prato','acqua'].includes(tool))terrainCache=null;notice('Giorno '+m.t+' · '+tool);refresh()}
 }
 inspect()
}
bindAtlas()
window.onpointerup=window.onpointercancel=()=>drag=false
$('huntVoles').onchange=()=>{
 intervene(m,'huntVoles',null,+$('huntVoles').checked);refresh()
}
$('colonize').onclick=()=>{
 pause();const before=m.introduced;intervene(m,'colonie')
 $('metric').value='voles';refresh();notice('Aggiunte '+(m.introduced-before)+' arvicole al giorno '+m.t)
}
$('trait').onchange=histogram
function histogram(){
 const k=$('trait').selectedIndex,g=$('bins').getContext('2d')
 const data=[m,control].filter(Boolean).map(w=>{
  const bins=Array(16).fill(0)
  if(k===2){
   for(const a of w.flora.plants)if(a)bins[Math.min(15,Math.floor(a.gene*16))]++
  }else for(const a of w.animals)if(a.k===k)bins[Math.min(15,Math.floor(a.gene*16))]++
  return bins
 })
 const top=Math.max(1,...data.flat())
 g.clearRect(0,0,820,155);g.fillStyle='#aac0bb';g.font='17px monospace'
 g.fillText(top,4,19);g.fillText('0',4,120)
 for(let i=0;i<5;i++)g.fillText((i/4).toFixed(2),30+i*183,148)
 for(let y of [14,120])g.fillRect(50,y,732,1)
 data.forEach((bins,j)=>{
  g.fillStyle=j?'#ffa375':'#cbf58e'
  bins.forEach((n,i)=>g.fillRect(52+i*45.75+j*20,120-106*n/top,control?19:40,106*n/top))
 })
 $('sample').textContent='16 intervalli di uguale ampiezza · '+data.map((b,j)=>(j?'Arancio, controllo':'Verde, esperimento')+' · '+b.reduce((x,y)=>x+y,0)+' individui').join('　')
}
function series(){
 const g=$('graph').getContext('2d'),metric=$('metric').value,first=Math.max(0,m.t-179),sets=[m,control].filter(Boolean).map(w=>w.history.slice(-180)),max=Math.max(1,...sets.flat().map(a=>a[metric]??0))
 g.clearRect(0,0,820,130);g.font='16px monospace';g.fillStyle='#a1c5bd'
 for(let i=0;i<3;i++){g.fillRect(60,12+52*i,757,1);g.fillText((max*(2-i)/2).toFixed(max<=1?2:0),4,17+52*i)}
 let X=d=>60+755*(d-first)/Math.max(1,m.t-first)
 if(start&&start.t>=first){g.fillStyle='#feac60';g.fillRect(X(start.t),3,2,119)}
 sets.forEach((s,i)=>{g.beginPath();g.strokeStyle=i?'#ffa375':'#cbf58e';g.lineWidth=3;g.setLineDash(i?[6,5]:[]);let up=true;for(let r of s){if(r[metric]==null){up=true;continue}let x=X(r.day),y=116-104*r[metric]/max;if(up){g.moveTo(x,y);g.lineTo(x+2,y);up=false}else g.lineTo(x,y)}g.stroke()})
 $('range').textContent='Giorni '+first+' – '+m.t;$('key').textContent='Verde · esperimento'+(control?'　Arancio · controllo':'')
}
$('metric').onchange=series
function refresh(){
 let r=m.history.at(-1),q=control?.history.at(-1)
 $('views').lastElementChild.hidden=!m.split
 if(!m.split&&mode===7)$('views').firstElementChild.click()
 $('plantTree').hidden=$('contact').hidden=!m.split
 $('climateBox').hidden=!m.geo
 if(m.geo)refreshClimate(r,q)
 else if(mode>=8)$('views').firstElementChild.click()
 $('regionBuilder').hidden=!m.survey
 $('surveyPanel').hidden=!m.survey
 for(const [id,lab,original] of [['hares','ERBIVORI','LEPRI'],['foxes','PREDATORI','VOLPI'],['kills','ERBIVORI PRESI','LEPRI PRESE']])$(id).previousElementSibling.textContent=m.bio?({hares:'PICCOLI',foxes:'GRANDI',kills:'CATTURE'})[id]:m.eco?lab:original
 $('lab21').hidden=!m.bio
 $('lab22').hidden=!m.morph
 if(m.morph)refresh22()
 if(m.bio){syncWeb(m);refreshStudio()}
 $('help20').hidden=!!m.bio
 $('niche21').hidden=!m.bio
 $('ecoSide').hidden=$('ecoPanel').hidden=!m.eco
 if(m.eco)refreshEco()
 $('radSide').hidden=$('radPanel').hidden=!m.rad
 if(m.rad)refreshRad()
 $('archBox').hidden=!m.arch
 $('speciesPanel').hidden=$('signalOptions').hidden=!m.arch?.spec
 if(m.arch)refreshArch()
 if(m.survey)refreshSurvey()
 $('atlasBox').hidden=W===40;document.body.classList.toggle('wide',W>40)
 $('extent').textContent=W+' × '+H
 $('atlasDemo').hidden=W>40
 $('forestBox').hidden=!m.forest
 if(m.forest)refreshForest(r,q)
 $('forestRule').textContent=control?.forest&&!control.forest.carry?'Nel controllo ogni seme cade vicino alla madre. ':''
 $('nestBox').hidden=!m.hives
 $('soloBees').hidden=$('nRestart').hidden=!!m.hives
 if(m.hives)refreshNest(r,q)
 $('nectarBox').hidden=!m.nectar
 if(m.nectar)refreshNectar(r,q)
 $('pheno').hidden=!m.pheno
 if(m.pheno)refreshSeason(r,q)
 if(m.split)refreshValleys(r,q)
 $('morphs').hidden=$('mendel').hidden=!m.diploid
 if(m.diploid)['plainSensitive','markedSensitive','plainTolerant','markedTolerant'].forEach((key,i)=>$('num'+i).textContent=r[key])
 if(m.diploid){
  $('genReset').disabled=!start
  $('liveGenes').textContent='Piante vive '+r.plants+' · Eterozigoti Tt '+r.heterozygotes+' · Frequenza T '+percent(r.alleleT)+' · Tratti discordanti '+percent(r.mismatch)+(q?' · Controllo '+percent(q.mismatch):'')
  predict()
 }
 for(let k of ['hares','foxes','voles','food','vigilance','kills'])$(k).textContent=r[k]==null?'—':k=='food'?Math.round(r[k]):k=='vigilance'?r[k].toFixed(2):r[k]
 $('clock').textContent=['Primavera','Estate','Autunno','Inverno'][Math.floor(m.t/30)%4]+' · Giorno '+m.t
 $('seed').placeholder=m.seed;$('world').textContent='SEME '+m.seed+' · '+width+' × '+height
 for(let k in defs){$(k).value=m.config[k];$(k+'Val').value=m.config[k]+'%'}
 $('rewind').disabled=!start&&!m.survey;$('fork').textContent=start?'Nuovo controllo':'Crea controllo'
 $('compare').textContent=q?'Dal giorno '+start.t+' · Controllo '+q.hares+' lepri, '+q.foxes+' volpi. Δ lepri '+(r.hares-q.hares)+' · Δ volpi '+(r.foxes-q.foxes):''
 if(m.eco&&q)$('compare').textContent='Dal giorno '+start.t+' · Controllo '+q.hares+' erbivori, '+q.foxes+' predatori. Δ erbivori '+(r.hares-q.hares)+' · Δ predatori '+(r.foxes-q.foxes)
 if(m.bio&&q)$('compare').textContent='Controllo · '+q.hares+' piccoli e '+q.foxes+' grandi'
 $('seekFox').textContent=m.bio?'Trova grande':m.eco?'Trova predatore':'Trova volpe'
 $('huntVoles').checked=!!m.config.huntVoles
 const plantLabel=x=>x.plants+' vive · '+x.blooms+' in fiore · '+x.seeds+' semi · tolleranza '+(x.tolerance?.toFixed(3)??'—')
 $('carry').checked=!!m.config.carry
 $('swarm').textContent=r.bees+(m.t%120<65?' IN VOLO':' A RIPOSO')
 $('visits').textContent=r.visits+' visite · '+r.deliveries+' consegne · '+r.beeSeeds+' semi da bombi, di cui '+r.farSeeds+' da oltre una cella.'+(q?' Controllo · '+q.beeSeeds+' semi da bombi.':'')
 const active=m.soil.active
 $('sectionView').hidden=!active;$('activate').hidden=active
 for(const name of ['halt','resume','decay'])$(name).disabled=!active
 $('depth').textContent='SEZIONE · RIGA '+(focus<0?Math.floor((camera.y+200/camera.zoom)/16):Math.floor(focus/W))
 $('soilStats').textContent=active?'Minerali '+r.mineral.toFixed(1)+' · Lettiera '+r.litter.toFixed(1)+' · Humus '+r.humus.toFixed(1)+' · Riserva animale '+r.reserve.toFixed(1):'Attiva il ciclo per limitare il pascolo ai nutrienti disponibili. Resta attivo fino al cambio di mondo.'
 $('soilCompare').textContent=active?'Riciclati '+r.recycled.toFixed(1)+' · Apporto da carcasse '+r.carcasses.toFixed(1)+(q?.mineral!=null?' · Minerali di controllo '+q.mineral.toFixed(1):'')+'. In vista Suolo, più chiaro indica più minerali.':'Il pennello Compost attiva il ciclo e aggiunge lettiera.'
 $('floraStats').textContent=plantLabel(r)+(q?' | Controllo · '+plantLabel(q):'')
 $('balance').textContent='Arvicole · '+r.voles+' vive, '+r.recruits+' nascite, '+r.starved+' morti per fame, '+r.caught+' catture.'+(q?' Controllo · '+q.voles+' vive.':'')
 series();inspect();diary();histogram()
}
function file(name,text,type){let a=document.createElement('a');a.href=URL.createObjectURL(new Blob([text],{type}));a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000)}
$('csv').onclick=()=>{let lines=['group,seed,'+Object.keys(m.history[0]).join(',')];for(let w of [m,control])if(w)for(let r of w.history)lines.push([w===m?'esperimento':'controllo',w.seed,...Object.keys(m.history[0]).map(k=>r[k])].join(','));file('ecotono-'+m.seed+'.csv',lines.join('\n'),'text/csv')}
$('save').onclick=()=>file('ecotono-'+m.seed+'-'+m.t+'.json',JSON.stringify({awards:trophies40,version:m.guide?47:m.herb?43:m.tree?42:m.museum?41:m.divergence?40:m.range?39:m.planet?38:m.strata?37:m.archive?36:m.crisis?35:m.mosaic?34:m.herd?33:m.niche?32:m.guild?31:m.clans?30:m.society?29:m.collective?28:m.radio?27:m.culture?26:m.beh?25:m.onto?24:m.dev?23:m.morph?22:21,view:{...camera,marks},m,control,start,tracked}),'application/json')
$('open').onchange=async e=>{try{
 const obj=JSON.parse(await e.target.files[0].text())
 if(![1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47].includes(obj.version)||!obj.m||!!obj.control!==!!obj.start)throw Error()
 setGrid(obj.m.scale)
 for(let w of [obj.m,obj.start,obj.control])if(w){
  if((w.scale??1)!==(obj.m.scale??1))throw Error()
  w.config.berries??=0;w.config.huntVoles??=1
  if(obj.version<3){
   initVoles(w);w.config.fecundity=100
   for(const r of w.history)Object.assign(r,{voles:0,caught:0,recruits:0,starved:0,introduced:0,removed:0})
  }
  if(obj.version<4){
   initFlora(w)
   for(const r of w.history)Object.assign(r,plantStats(w))
  }
  if(obj.version<5){
   initFlight(w);for(const r of w.history)Object.assign(r,flightStats(w))
  }
  if(obj.version<6){
   initSoil(w);for(const r of w.history)Object.assign(r,soilStats(w))
  }
  if(obj.version<7){
   initMendel(w);for(const r of w.history)Object.assign(r,genetics(w))
  }
  if(obj.version<8)for(const r of w.history)Object.assign(r,splitStats(w))
  if(obj.version<9)for(const r of w.history)Object.assign(r,phenologyStats(w))
  if(obj.version<10)for(const r of w.history)Object.assign(r,{startW:null,startE:null,meanDuration:null,beeBias:null})
  if(obj.version<11)for(const r of w.history)Object.assign(r,nectarStats(w))
  if(obj.version<12)for(const r of w.history)Object.assign(r,nestingStats(w))
  if(obj.version<13)for(const r of w.history)Object.assign(r,forestStats(w))
  if(obj.version<15)for(const r of w.history)Object.assign(r,geoStats(w))
  if(!!w.eco!==!!obj.m.eco)throw Error()
  if(!!w.bio!==!!obj.m.bio||!!w.morph!==!!obj.m.morph)throw Error()
  if(!!w.dev!==!!obj.m.dev||!!w.onto!==!!obj.m.onto)throw Error()
  if(!!w.beh!==!!obj.m.beh||!!w.culture!==!!obj.m.culture)throw Error()
  if(!!w.collective!==!!obj.m.collective)throw Error()
  if(!!w.society!==!!obj.m.society)throw Error()
  if(!!w.clans!==!!obj.m.clans)throw Error()
  if(!!w.guild!==!!obj.m.guild)throw Error()
  if(!!w.niche!==!!obj.m.niche)throw Error()
  if(!!w.herd!==!!obj.m.herd)throw Error()
  if(!!w.mosaic!==!!obj.m.mosaic)throw Error()
  if(!!w.crisis!==!!obj.m.crisis)throw Error()
  if(!!w.archive!==!!obj.m.archive)throw Error()
  if(!!w.strata!==!!obj.m.strata)throw Error()
  if(!!w.planet!==(obj.version>=38)||!!w.range!==(obj.version>=39)||!!w.divergence!==(obj.version>=40)||!!w.museum!==(obj.version>=41)||!!w.tree!==(obj.version>=42)||!!w.herb!==(obj.version>=43)||!!w.guide!==(obj.version>=44))throw Error()
  if(w.guide){
   const g=w.guide
   if(obj.version===44)init45(w)
   if(obj.version===45)issue46(w)
   const lib=w.natural.academy
   if(!lib.issues.length||!lib.marks||!lib.issues.every(q=>q.day<=w.t&&q.plans.length===5&&q.stats.every(Number.isFinite))||!lib.campaigns.every(t=>t.brief&&t.studies.length&&t.studies.every(s=>faculty46[s.lead]&&s.runs.length===t.reps&&s.runs.every(r=>r.series.length===t.days+1))))throw Error()
   if(!w.natural?.papers?.length||!w.natural.papers.every(t=>t.report&&Array.isArray(t.report.lines)&&t.plan&&t.report.day<=w.t))throw Error()
   if(!Array.isArray(w.natural?.notes)||!Array.isArray(w.natural.trials)||!w.natural.trials.every(t=>t.report&&t.plan&&t.result?.runs?.length&&t.result.runs.every(r=>r.series?.length===t.days+1)))throw Error()
   if(g.links.length!==w.t+1||g.frames.length!==w.planet.frames.length||!g.frames.every((f,j)=>f.day===w.planet.frames[j].day&&Object.entries(f.cells).every(([k,cells])=>/^[RV][1-9]\d*$/.test(k)&&f.samples[k]&&cells.every(i=>Number.isInteger(i)&&i>=0&&i<N))))throw Error()
  }
  if(w.herb){
   const h=w.herb,valid=(id,i)=>!id||h.records[id]?.i===i
   if(![0,6,12,24].includes(w.morph.rules.bees43)||!Object.values(h.names).every(v=>typeof v==='string'&&/^[\p{L}][\p{L} .’'-]{0,37}$/u.test(v))||h.history.length!==w.t+1||!h.nodes.every((n,i)=>n.id===i&&(n.parent===null||Number.isInteger(n.parent)&&n.parent>=0&&n.parent<i)&&h.records[n.rep]?.branch===i)
    ||!h.records.every((r,i)=>i===0?r===null:r.id===i&&[r.mom,r.dad].every(k=>Number.isInteger(k)&&k>=0&&k<i)&&h.nodes[r.branch]&&/^[0-3]{2}[0-4]{3}[0-3]$/.test(r.dna))
    ||!w.flora.plants.every((a,i)=>!a||a.bot&&valid(a.bot,i))||!w.forest.wood.every((a,i)=>!a||a.bot&&valid(a.bot,i)))throw Error()
  }
  if(w.tree){
   const h=w.tree
   if(!h.nodes.length||!h.nodes.every((n,i)=>n.id===i&&(n.parent===null||Number.isInteger(n.parent)&&n.parent>=0&&n.parent<i)&&w.book[n.first.id]?.sp===n.sp&&w.book[n.last.id]?.sp===n.sp&&n.day<=w.t&&n.n>=0)||!Object.values(h.names).every(e=>typeof e.name==='string'&&e.name.length<=40))throw Error()
   if(h.nodes.reduce((sum,n)=>sum+n.n,0)!==w.animals.length||!w.animals.every(a=>h.nodes[branch42(w,a.sp,w.book[a.id].origin39)]?.sp===a.sp))throw Error()
  }
  if(w.museum){
   if(!Object.values(w.museum.labels||{}).every(s=>typeof s==='string'&&s.length<=90)||!Array.isArray(w.museum.events)||!Object.values(w.museum.records).every(t=>w.eco.catalog[t.sp]&&t.series.length&&[...t.series,t.last].every(s=>s.day<=w.t&&w.planet.frames[s.frame]?.day<=s.day&&w.book[s.id]?.sp===t.sp&&s.cells.includes(s.i)&&s.cells.every(i=>w.cells[i])&&s.v.onto)))throw Error()
  }
  if(w.divergence){
   const d=w.divergence
   if(!w.range||d.history.length!==Math.floor(w.t/6)+1||!d.trials.every(e=>w.book[e.mother]&&w.book[e.father]&&e.day<=w.t)||!Object.values(w.book).every(r=>r.mark40.length===2&&r.mark40.every(s=>/^[01]{15}$/.test(s))&&r.load40>=0&&r.load40<=1))throw Error()
  }
  if(w.planet){
   const p=w.planet
   if(!(p.notes||[]).every(n=>Number.isInteger(n.i)&&w.cells[n.i]&&Number.isInteger(n.day)&&typeof n.text==="string"&&n.text.length<=160))throw Error()
   if(w.range){
    const h=w.range
    if(h.history.length!==w.t||h.shelter.length!==N||(w.t&&h.gradient.length!==N)||!w.animals.every(a=>a.track39&&w.cells[a.track39.i])||!h.links.every(l=>l.path.length&&l.path.every(i=>w.cells[i]))||!w.planet.frames.every(f=>Array.isArray(f.havens)&&f.havens.every(i=>w.cells[i])))throw Error()
   }
   if(!w.strata||p.plates.length<(w.range?1:6)||p.plates.length>6||p.frames[0].day!==0||!p.frames.every((f,k)=>typeof f.data==='string'&&f.data.length===N&&f.plates.length===p.plates.length&&f.day<=w.t&&(!k||f.day>p.frames[k-1].day)))throw Error()
   if(!w.cells.every(c=>[c.bed38,c.lift38,c.ice38,c.lava38].every(Number.isFinite)))throw Error()
  }
  if(w.strata){
   const s=w.strata
   if(s.history.length!==w.t||!s.bones.every((f,k)=>k===f.n&&w.book[f.id]?.end===f.day&&s.layers[f.layer]?.items.includes(k)&&s.layers[f.layer].lost===f.lost))throw Error()
   if(!Object.values(s.columns).every(c=>c.stack.every(id=>s.layers[id]?.key===c.key&&!s.layers[id].lost)))throw Error()
  }
  if(w.archive){
   const a=w.archive
   if(!w.crisis||a.history.length!==w.t||!a.ruins.every((r,i)=>r.id===i+1&&w.collective.dens[r.home]&&w.cells[r.i]&&w.book[r.founder]))throw Error()
   if(!a.events.every(e=>a.ruins[e.ruin-1]?.reused===e.to&&w.book[e.artisan])||!a.seeds.every(p=>w.mosaic.crops[p.crop]&&w.cells[p.i]))throw Error()
   if(!a.wild.every(p=>w.cells[p.i]&&p.ids.every(i=>w.herd.stock[i]?.end===null))||!['reuse','relics','feral','volunteer'].every(k=>typeof w.morph.rules[k]==='boolean'))throw Error()
  }
  if(w.crisis){
   const c=w.crisis,g=w.morph.rules
   if(!w.mosaic||c.history.length!==w.t||!Object.values(c.sites).every(s=>w.collective.dens[s.id]&&s.history.length&&stages35[s.stage]))throw Error()
   if(![0,1,2,3].includes(g.shock35)||typeof g.buffer35!=='boolean'||!Number.isInteger(g.end35)||!(g.center35===-1||w.cells[g.center35]))throw Error()
  }
  if(w.mosaic){
   const q=w.mosaic
   if(!w.herd||q.history.length!==w.t||!q.crops.slice(1).every((v,i)=>v.id===i+1&&v.parents.every(k=>k>=1&&k<v.id)&&v.traits.length===3))throw Error()
   if(!q.routes.every(v=>q.sites[v.from]&&q.sites[v.to]&&v.leg>0)||!q.visits.every(v=>q.crops[v.plant]&&q.crops[v.pollen]))throw Error()
   if(![-1,0,1,2].includes(w.morph.rules.goal34)||!['apiary','pack34','seed34'].every(k=>typeof w.morph.rules[k]==='boolean'))throw Error()
  }
  if(w.herd){
   const h=w.herd
   if(!w.niche||h.history.length!==w.t||!h.stock.slice(1).every((z,i)=>z.id===i+1&&z.parents.every(j=>j>0&&j<z.id)&&z.traits.length===2))throw Error()
   if(!Object.entries(h.pens).every(([id,p])=>w.niche.sites[id].farm.event===p.field&&p.ids.every(j=>h.stock[j].home===+id)&&(!p.keeper||w.book[p.keeper])))throw Error()
   if(![-1,0,1].includes(w.morph.rules.goal33)||!['husbandry','breed','tutor','reward'].every(k=>typeof w.morph.rules[k]==='boolean'))throw Error()
  }
  if(w.niche){
   const n=w.niche
   if(!w.guild||n.history.length!==w.t||!n.events.every(e=>w.book[e.agent]&&w.collective.dens[e.home]&&w.cells[e.i]))throw Error()
   if(!Object.keys(works32).every(k=>typeof w.morph.rules[k]==='boolean')||!Object.entries(n.plots).every(([i,id])=>n.sites[id].farm.i===+i))throw Error()
   if(!Object.entries(n.sites).every(([id,s])=>w.collective.dens[id]&&(!s.ditch||s.farm)&&Object.values(s).every(v=>n.events[v.event]?.i===v.i)))throw Error()
  }
  if(w.guild){
   const c=w.guild
   if(!w.clans||c.history.length!==w.t||!c.events.every((e,i)=>w.book[e.a]&&(!e.b||w.book[e.b])&&w.collective.dens[e.home]&&e.parents.every(k=>k>=1&&k<=i)))throw Error()
   if(!Object.values(w.book).every(r=>r.art.xp.length===3&&Object.values(r.art.knows).every(i=>c.events[i-1])))throw Error()
   if(!Object.entries(c.stores).every(([i,s])=>w.collective.dens[i]&&s.food>=0&&s.fiber>=0)||!['invent','teach','skill','trade'].every(k=>typeof w.morph.rules[k]==='boolean'))throw Error()
  }
  if(w.clans){
   const c=w.clans
   if(!w.society||c.history.length!==w.t||!c.events.every(e=>e.ids.every(id=>w.book[id])&&w.collective.dens[e.home]))throw Error()
   if(!c.trips.every((v,i)=>v.id===i+1&&v.ids.length===2&&w.cells[v.goal]&&v.tracks.length===(v.end??w.t)-v.start+1))throw Error()
   if(!Object.values(c.routes).every(id=>c.trips[id-1])||!['kin','dynasty','split','village'].every(k=>typeof w.morph.rules[k]==='boolean'))throw Error()
  }
  if(w.society){
   const s=w.society
   if(!w.collective||s.history.length!==w.t||!s.events.every(e=>w.book[e.a]&&w.book[e.b]))throw Error()
   if(!Object.values(w.book).every(r=>Number.isFinite(r.civic.rep)&&r.civic.owed))throw Error()
   if(!Object.values(s.groups).every(h=>h.members.every(id=>w.book[id])&&(!h.leader||h.members.includes(h.leader))))throw Error()
   if(!['leaders','esteem','returns','pacts','strife'].every(k=>typeof w.morph.rules[k]==='boolean'))throw Error()
  }
  if(w.collective){
   const c=w.collective
   if(!w.radio||c.history.length!==w.t||![w.morph,...w.morph.log,...(w.morph.pending||[])].every(g=>['pack','build','border'].every(k=>typeof g.rules[k]==='boolean')))throw Error()
   if(!c.hunts.every(h=>w.book[h.leader]&&w.book[h.helper]&&w.book[h.prey]&&h.ages.length===3)||!c.dens.slice(1).every((h,i)=>h.id===i+1&&w.cells[h.i]&&w.book[h.founder]))throw Error()
   for(const a of Object.values(w.book))if(a.team.jobs.length!==4||!a.team.jobs.every(Number.isInteger))throw Error()
  }
  if(!!w.radio!==!!obj.m.radio)throw Error()
  if(w.radio){
   if(!w.culture||w.radio.history.length!==w.t||![w.morph,...w.morph.log,...(w.morph.pending||[])].every(g=>['sound','associate','deceit','aid','conform'].every(k=>typeof g.rules[k]==='boolean')))throw Error()
   for(const a of Object.values(w.book))if(a.voice.usage.length!==9||!a.voice.usage.every(Number.isFinite)||a.voice.lex.length!==9||!a.voice.lex.every(Number.isFinite)||!a.voice.trust)throw Error()
   if(!w.radio.events.every(e=>w.book[e.id]?.sp===e.sp&&[e.context,e.intent,e.tone].every(i=>[0,1,2].includes(i))&&e.listeners.every(l=>w.book[l[0]])))throw Error()
  }
  if(w.culture){
   const c=w.culture
   if(!w.beh||c.history.length!==w.t+1||c.zone.length!==w.cells.length||![w.morph,...w.morph.log,...(w.morph.pending||[])].every(g=>typeof g.rules.imitate==='boolean'&&typeof g.rules.hierarchy==='boolean'&&typeof g.rules.bridge==='boolean'))throw Error()
   if(!c.nodes.every((n,i)=>w.book[n.id]&&[0,1,2].includes(n.way)&&[n.source,n.previous].every(v=>Number.isInteger(v)&&v>=-1&&v<i)))throw Error()
   for(const a of Object.values(w.book))if(!Number.isFinite(a.school.rank)||a.school.node!==-1&&c.nodes[a.school.node]?.id!==a.id)throw Error()
  }
  if(w.beh){
   if(!w.onto||w.beh.initial.length!==5||w.beh.history.length!==w.t||![w.morph,...w.morph.log,...(w.morph.pending||[])].every(g=>['learn','care','group','court'].every(k=>typeof g.rules[k]==='boolean')))throw Error()
   for(const a of Object.values(w.book)){
    const h=a.mind
    if(h.pair.length!==2||!h.pair.every(z=>z.length===5&&z.every(n=>Number.isInteger(n)&&n>=0&&n<=100))||h.traits.length!==5||!h.traits.every((x,i)=>x===(h.pair[0][i]+h.pair[1][i])/200)||h.quality.length!==2||!h.quality.every(Number.isFinite)||!h.path.length||h.path.length>12||!h.path.every(i=>Number.isInteger(i)&&i>=0&&i<w.cells.length)||!Array.isArray(h.events))throw Error()
   }
  }
  if(w.onto){
   if(!w.dev||w.animals.some(a=>a.age!==w.book[a.id].age))throw Error()
   for(const a of Object.values(w.book)){
    if(![a.entry,a.age,a.mat,a.life,a.progress].every(Number.isInteger)||a.entry<0||a.age<a.entry||a.age>a.life+1||a.life>500||a.mat<5||a.mat>=a.life||!/^[5-9a]*$/.test(a.steps)||a.steps.length>a.age-a.entry||a.progress!==Math.min(10*a.mat,10*a.entry+[...a.steps].reduce((n,c)=>n+parseInt(c,16),0)))throw Error()
   }
  }
  if(w.dev){
   if(!w.morph||![w.morph,...w.morph.log,...(w.morph.pending||[])].every(g=>[0,25,50,75,100].includes(g.cross)))throw Error()
   for(const a of Object.values(w.book)){
    if(!['F','M'].includes(a.sex)||a.pair.length!==2||!a.pair.every(s=>/^[0-9a-f]{15}$/.test(s)&&limits23.every((n,i)=>parseInt(s[i],16)<n))||develop23(a.pair)!==a.dna)throw Error()
    if(a.parent&&(!a.origin||a.origin.length!==2||!a.origin.every(s=>/^[01]{15}$/.test(s))||w.book[a.parent]?.sex!=='F'||w.book[a.father]?.sex!=='M'))throw Error()
   }
  }
  if(w.morph){
   if(!w.bio||![w.morph,...w.morph.log,...(w.morph.pending||[])].every(g=>[0,5,12,36,65,100].includes(g.rate)&&typeof g.neutral==='boolean'))throw Error()
   for(const a of Object.values(w.book))if(!w.book[a.root]||!w.bio.bodies[a.sp]||!/^([0-9a-f]{12})$/.test(a.dna)||keys22.some((k,i)=>parseInt(a.dna[i],16)>=loci22[k].length-1))throw Error()
  }
  if(w.bio){
   if(!w.eco||!Array.isArray(w.bio.changes)||w.bio.history.length!==w.t)throw Error()
   checkWeb(w,{...w.bio,catalog:w.eco.catalog})
   for(const d of [...w.bio.changes,...(w.bio.pending||[])])checkWeb({eco:{catalog:w.eco.catalog.slice(0,d.catalog.length)}},d)
  }
  if(w.eco){
   const e=w.eco
   if(!w.rad||!Array.isArray(e.plan)||e.plan.length>300||!e.plan.every(p=>validEvent(w,p))||!Array.isArray(e.journal)||!e.journal.every(r=>e.plan[r.idx]))throw Error()
   if(!e.catalog.every(s=>/^[\p{L}][\p{L}\p{N} _-]{0,25}$/u.test(s.name)&&[0,1].includes(s.k))||!w.animals.every(a=>e.catalog[a.sp]?.k===a.k&&[a.diet,a.shape].every(v=>v>=0&&v<=1)))throw Error()
   if(e.samples.length!==w.t+1||e.samples.at(-1).stats.length!==e.catalog.length||!e.samples.every(h=>h.stats.every(v=>e.catalog[v.sp]&&Number.isFinite(v.n))))throw Error()
  }
  if(w.rad){
   const r=w.rad,valid=(x,n)=>Number.isInteger(x)&&x>=0&&x<n
   if(!w.survey||!['ridge','coast','isles'].includes(r.kind)||r.period!==5||r.g!==Math.floor(w.t/5)||r.history.length!==r.g+1||!r.nodes.length||!r.patches.length||r.patches.length>12)throw Error()
   if(!r.nodes.every((a,i)=>(i?valid(a.parent,i):a.parent===-1)&&valid(a.site,r.patches.length)&&valid(a.tone,7)&&valid(a.wing,3)&&valid(a.pattern,4)&&valid(a.gen,r.g+1)))throw Error()
   if(!r.patches.every(p=>Number.isFinite(p.temp)&&p.sites.length&&p.sites.every(i=>valid(i,N)&&!w.cells[i].rim)&&p.adults.length<=p.sites.length&&p.adults.every(i=>valid(i,r.nodes.length))))throw Error()
   if(!r.history.every(h=>h.patches.length===r.patches.length&&h.patches.every(p=>p.dominant===null||valid(p.dominant,r.nodes.length)))||!Array.isArray(r.events))throw Error()
  }
  if(w.arch){
   const a=w.arch
   if(a.spec){
    const range=(x,max)=>Number.isInteger(x)&&x>=0&&x<=max
    if(!range(a.spec.choice,100)||!range(a.spec.mutation,100)||!a.pops.every(p=>p.calls.length===64&&p.calls.every(g=>range(g,792)&&(g&31)<=24)))throw Error()
    if(!a.log.every(r=>r.rows.every(v=>Number.isFinite(v.signal)&&Number.isFinite(v.within))&&r.pairs.length===a.pops.length*(a.pops.length-1)/2&&r.pairs.every(v=>range(v.j,a.pops.length-1)&&range(v.k,a.pops.length-1)&&v.j<v.k&&Number.isFinite(v.value)&&range(v.streak,a.log.length))))throw Error()
   }
   if(!w.survey||!Array.isArray(a.pops)||(a.spec?a.pops.length<3||a.pops.length>8:a.pops.length!==4)||!a.pops.every(p=>Number.isFinite(p.temp)&&p.sites.length===64&&p.genes.length===64&&p.sites.every(i=>Number.isInteger(i)&&i>=0&&i<N)&&p.genes.every(g=>Number.isInteger(g)&&g>=0&&g<=65535)))throw Error()
   if(!Number.isInteger(a.flow)||a.flow<0||a.flow>100||!Number.isInteger(a.selection)||a.selection<0||a.selection>95||a.log.length!==1+Math.floor(w.t/30)||!a.log.every((r,i)=>r.day===30*i&&(r.fst===null||Number.isFinite(r.fst))&&r.rows.length===a.pops.length&&r.rows.every(v=>Number.isFinite(v.het)&&v.freq.length===8&&v.freq.every(Number.isFinite))))throw Error()
  }
  if(w.survey){
   const snaps=w.survey.snapshots
   if(!w.geo||!Array.isArray(snaps)||snaps.length<1||snaps.length>41||snaps[0].day!==0||!snaps.every(a=>typeof a.data==='string'&&a.data.length===N&&Number.isInteger(a.day)&&a.day<=w.t))throw Error()
  }
  if(w.geo){
   const g=w.geo
   if(!w.forest||g.order.length!==N||new Set(g.order).size!==N||![-1,1].includes(g.wind)||!Number.isFinite(g.heat))throw Error()
   const seen=new Set()
   for(const i of g.order){
    const c=w.cells[i]
    if(!Number.isInteger(i)||!c||![c.z,c.temp,c.snow,c.flow,c.westRain,c.eastRain].every(Number.isFinite)||(!c.sea&&(!vicini[i].includes(c.down)||seen.has(c.down))))throw Error()
    seen.add(i)
   }
  }
  if(w.forest){
   const f=w.forest,cell=i=>Number.isInteger(i)&&i>=0&&i<N
   if(f.wood.length!==N||f.bank.length!==N||f.birds.length!==14*(w.scale||1)||!f.birds.every(b=>cell(b.i)&&cell(b.prev)&&Array.isArray(b.trail)))throw Error()
   if(!f.log.every((e,n)=>e.node===n&&cell(e.i)&&cell(e.from)&&(e.parent===null||Number.isInteger(e.parent)&&e.parent>=0&&e.parent<n)))throw Error()
   if(!f.wood.every((a,i)=>(a?.age>=90)===w.cells[i].tree&&(a?.node==null||f.log[a.node]?.i===i)&&(f.bank[i]==null||!a&&f.log[f.bank[i]]?.i===i)))throw Error()
  }
  if(w.hives){
   const h=w.hives
   if(!w.nectar||!Number.isInteger(h.radius)||h.radius<1||h.radius>12||!Number.isInteger(h.winter)||h.winter<0||h.winter>6||h.sites.length!==3||!h.sites.every(s=>Number.isInteger(s.i)&&s.i>=0&&s.i<N&&s.store>=0&&s.store===180+s.income-s.spent))throw Error()
  }
  if(w.nectar){
   const z=w.nectar,valid=a=>!a||Number.isInteger(a.reward)&&a.reward>=1&&a.reward<=4
   if(!w.pheno?.variable||![...w.split.tree,...w.flora.plants,...w.flora.bank,...w.flight.bees.map(b=>b.load)].every(valid))throw Error()
   if(!w.flight.bees.every(b=>w.hives?Number.isInteger(b.home)&&b.home>=0&&b.home<3&&Number.isInteger(b.cargo)&&b.cargo>=0&&b.cargo<=18:Number.isInteger(b.energy)&&b.energy>0&&b.energy<=168)||!w.flora.plants.every(a=>!a||Number.isInteger(a.stock)&&a.stock>=0&&a.stock<=12))throw Error()
   if(z.produced!==z.lost+z.taken+nectarStats(w).nectar)throw Error()
  }
  if(w.pheno){
   const valid=a=>w.pheno.variable?Number.isInteger(a.onset)&&a.onset>=0&&a.onset<=36&&Number.isInteger(a.duration)&&a.duration>=14&&a.duration<=28:[0,32].includes(a.onset)
   if(!w.split||!w.split.tree.every(valid)||![...w.flora.plants,...w.flora.bank,...w.flight.bees.map(b=>b.load)].every(a=>!a||valid(a)))throw Error()
   if(w.pheno.variable&&!w.flight.bees.every(b=>Number.isInteger(b.bias)&&Math.abs(b.bias)<=2&&Number.isInteger(b.visits)&&b.visits>=0))throw Error()
  }
  if(w.split&&(!w.diploid||!Array.isArray(w.split.tree)||!w.split.tree.every((a,i)=>a.id===i&&a.ancestry>=0&&a.ancestry<=1&&Array.isArray(a.pair)&&(a.mother===null||(a.mother>=0&&a.mother<i&&a.father>=0&&a.father<i)))))throw Error()
  if(w.diploid){
   for(const a of [...w.flora.plants,...w.flora.bank,...w.flight.bees.map(b=>b.load)])if(a){
    if(!Array.isArray(a.pair)||a.pair.length!==2||!a.pair.every(h=>Number.isInteger(h)&&h>=0&&h<4)||express(a.pair)!==a.gene)throw Error()
   }
  }
  if(!w.soil||w.soil.active&&(!w.cells.every(c=>[c.mineral,c.humus,c.litter].every(n=>Number.isFinite(n)&&n>=0))||!(Math.abs(soilStats(w).balance)<1e-6)))throw Error()
  if(w.flight.hits.length!==N||w.flight.bees.length>24||!w.flight.bees.every(b=>b.i>=0&&b.i<N&&Array.isArray(b.trail)&&b.trail.length<=7))throw Error()
  if(!w.flora||![w.flora.plants,w.flora.bank].every(xs=>Array.isArray(xs)&&xs.length===N&&xs.every(a=>a===null||(Number.isFinite(a.gene)&&a.gene>=0&&a.gene<=1))))throw Error()
  if(w.voles.length!==N||!w.voles.every(n=>Number.isInteger(n)&&n>=0&&n<=8))throw Error()
  if(w.cells.length!==N||w.animals.length>N*.45||!w.animals.every(a=>Number.isInteger(a.i)&&a.i>=0&&a.i<N)||w.history.at(-1).day!==w.t||!Array.isArray(w.events)||!Object.keys(defs).every(k=>Number.isFinite(w.config[k])))throw Error()
  if(obj.version===1)migrate(w)
  else if(!w.book||!w.animals.every(a=>w.book[a.id]?.root===a.root&&w.book[a.root]))throw Error()
 }
 if(obj.view&&(!Number.isFinite(obj.view.x)||!Number.isFinite(obj.view.y)||!Array.isArray(obj.view.marks)||obj.view.marks.some(p=>!p)))throw Error()
 pause();({m,control,start}=obj);merge40(obj.awards);store40();tally40();$('seed').value=m.seed;$('map').selectedIndex=m.map;reset(obj.view);tracked=obj.tracked??null;diary();notice(obj.version===1?'Genealogie disponibili dal caricamento':'Prova caricata')
 }catch{setGrid(m.scale);notice('File di prova non valido')}e.target.value=''}
$('bottle').onclick=()=>{
 pause();intervene(m,'imbuto');$('metric').value='families';refresh();notice('Giorno '+m.t+' · Collo di bottiglia applicato')
}
$('pedigree').onclick=()=>file('genealogie-'+m.seed+'.csv',csvText([m,control].filter(Boolean).flatMap(w=>Object.values(w.book).map(a=>({ramo:w===m?'esperimento':'controllo',...a})))),'text/csv')
$('clearTrack').onclick=()=>{tracked=null;diary()}
$('leading').onclick=()=>{
 const counts=new Map()
 for(const a of m.animals)if(!a.k)counts.set(a.root,(counts.get(a.root)||0)+1)
 const root=[...counts].sort((a,b)=>b[1]-a[1])[0]?.[0]
 tracked=m.animals.find(a=>a.root===root)?.id??null;diary()
}
function diary(){
 const r=m.history.at(-1),q=control?.history.at(-1)
 $('families').textContent=r.families+(m.dev?' LINEE MATERNE':' FAMIGLIE')
 $('diversity').textContent=(m.eco?'Erbivori · ':'Lepri · ')+r.effective.toFixed(2)+' famiglie effettive'+(q?' · Controllo '+q.families+' famiglie, '+q.effective.toFixed(2)+' effettive':'')
 const b=m.book[tracked],chain=$('ancestry')
 chain.replaceChildren();$('kin').textContent='';$('clearTrack').disabled=!b
 $('leading').disabled=!r.hares
 if(!b){$('bio').textContent='Con Osserva, tocca un animale per seguirlo. Le parentesi dorate indicano il soggetto e i rombi azzurri i familiari vivi.';return}
 const a=m.animals.find(a=>a.id===tracked),kin=m.animals.filter(a=>a.root===b.root)
 $('bio').textContent=(m.eco?m.eco.catalog[b.sp].name:b.k?'Volpe':'Lepre')+' #'+b.id+' · Gen. '+b.gen+' · '+(b.k?'Fiuto ':'Vigilanza ')+b.gene.toFixed(3)+' · '+(a?'Età '+a.age+' · Energia '+a.en.toFixed(1):'Fine al giorno '+b.end+' per '+b.cause)
 function link(v,label){
  const btn=document.createElement('button')
  btn.textContent=label+' #'+v.id+' · '+v.gene.toFixed(2)
  if(v.id===tracked)btn.className='on'
  btn.onclick=()=>{tracked=v.id;diary();if(m.dev)lookup22(v.id)}
  chain.append(btn)
 }
 const path=[]
 for(let v=b;v&&path.length<5;v=m.book[v.parent])path.unshift(v)
 for(const v of path)link(v,v.parent?'G'+v.gen:'Capostipite')
 if(b.father)link(m.book[b.father],'Padre')
 const nextKin=kin.find(v=>v.id!==tracked&&v.id>tracked)||kin.find(v=>v.id!==tracked)
 if(nextKin)link(nextKin,'Altro vivo')
 $('kin').textContent=(m.dev?'Linea materna #':'Famiglia #')+b.root+' · '+kin.length+' in vita · '+Object.values(m.book).filter(v=>v.parent===tracked||v.father===tracked).length+' figli diretti. Seleziona un antenato per risalire la linea.'
}
const badge=$('badge').getContext('2d')
animal({face:1,k:1},11,17,5,false)
for(let y=0;y<23;y++)for(let x=0;x<23;x++){let v=screen8[x+y*640];if(!v)continue;let c=palette[v];badge.fillStyle='rgb('+(c&255)+','+(c>>8&255)+','+(c>>16&255)+')';badge.fillRect(x,y,1,1)}
function loop(t){
 let interval=1000/+$('speed').value
 if(quickRun){
  const limit=performance.now()+55
  do{advance(m);if(control)advance(control);if(m.divergence)award40(m);quickRun--;if(splitGoal&&m.t%30===0&&lineages(m.arch.log.at(-1)).length>splitGoal)quickRun=0}while(quickRun&&performance.now()<limit)
  if(!quickRun)pause()
  anim=-1000;refresh();notice(quickRun?'Avanzamento · '+quickRun+' giorni rimasti':'Giorno '+m.t)
 }else if(running&&t>=next){day();next=t+interval}
 if(t-last>55){if(m.guide)animate47(frame);if(m.bio)tickPreview();if(m.morph)animate22();if(m.beh&&!$('eth25').hidden)animate25(frame);if(m.herb&&!$('lab43').hidden&&$('wind43').checked)animate43(frame);if(m.tree&&!$('lab42').hidden)animate42(frame);if(m.museum&&!$('lab41').hidden&&walk41)animate41(frame);if(m.strata&&!$('lab37').hidden)animate37(frame);if(m.archive&&!$('lab36').hidden)animate36(frame);if(m.mosaic&&!$('lab34').hidden)animate34(frame);if(m.herd&&!$('lab33').hidden)animate33(frame);if(m.niche&&!$('lab32').hidden)animate32(frame);if(m.guild&&!$('lab31').hidden)animate31(frame);if(m.clans&&!$('lab30').hidden)animate30(frame);if(m.society&&!$('lab29').hidden)animate29(frame);if(m.collective&&!$('lab28').hidden)animate28(frame);paint(m,$('scene'),frame++,clip((t-anim)/Math.min(600,interval)),mode,focus);if(W>40)drawAtlas();if(m.geo)drawRidge();if(m.hives)nestSection(m,$("cutaway"),frame);if(m.soil.active)profile(m,$("profile"),frame,focus);if(m.diploid)for(let i=0;i<4;i++)flowerPortrait($('morph'+i),i,frame);last=t}
 requestAnimationFrame(loop)
}
refresh();requestAnimationFrame(loop)
let batchResults=[]
$('runBatch').onclick=async()=>{
 const name=$('protocol').value,label=$('protocol').selectedOptions[0].textContent,map=$('map').selectedIndex,place=$('map').selectedOptions[0].textContent
 $('runBatch').disabled=$('downloadBatch').disabled=$('protocol').disabled=true
 batchResults=[]
 try{
  for(let i=1;i<=30;i++){
   $('outcome').textContent=place+' · Replica '+i+' di 30'
   await new Promise(resolve=>setTimeout(resolve,10))
   try{const base=prepare(i,map);batchResults.push(trial(base,'controllo'),trial(base,name))}finally{setGrid(m.scale)}
  }
  const a=summarize(batchResults,'controllo'),b=summarize(batchResults,name)
  $('outcome').textContent=place+' · '+label+'. Lepri medie nei giorni 31–150: '+b.lepriMedie+' contro '+a.lepriMedie+' nel controllo. Differenza media '+b.deltaLepri+' (deviazione standard '+b.sdDelta+'). Senza lepri al giorno 150: '+b.zeroLepri+'/30 contro '+a.zeroLepri+'/30. Famiglie di lepri al giorno 150 in media '+b.famiglieFinali+' contro '+a.famiglieFinali+'. Lepri finali '+b.lepriFinali+' contro '+a.lepriFinali+'.'
  $('downloadBatch').disabled=false
 }finally{$('runBatch').disabled=$('protocol').disabled=false}
}
$('downloadBatch').onclick=()=>file('repliche-'+batchResults[1].trial+'.csv',csvText(batchResults),'text/csv')
function riverExperiment(){
 pause()
 $('seed').value=3;$('map').selectedIndex=0
 m=prepare(3,0);control=copy(m);start=copy(m)
 intervene(m,'colonie');intervene(m,'fecundity',null,140)
 $('metric').value='foxes';$('trait').selectedIndex=1
 reset()
 notice('Meandri · Giorno 30. Premi +600 giorni per confrontare i due mondi.')
}
$('river').onclick=riverExperiment
if(document.body.dataset.demo==='river')riverExperiment()

$('sow').onclick=()=>{
 pause();intervene(m,'fioritura');$('metric').value='plants';$('trait').selectedIndex=2;refresh()
}
$('lowRain').onclick=()=>update('rain',55)
$('noPollen').onclick=()=>update('pollen',0)
function meadowExperiment(){
 pause();$('seed').value=1789;$('map').selectedIndex=0
 m=newWorld(1789,0);intervene(m,'fioritura')
 control=copy(m);start=copy(m);intervene(m,'rain',null,55)
 $('metric').value='tolerance';$('trait').selectedIndex=2
 $('views').firstElementChild.click();$('tools').firstElementChild.click()
 reset();notice('Pioggia al 55% contro 100%. Prova +30 giorni e confronta le fioriture.')
}
$('meadow').onclick=meadowExperiment
if(document.body.dataset.demo==='meadow')meadowExperiment()

for(const [id,n] of [['six',6],['many',24],['none',0]])$(id).onclick=()=>{
 intervene(m,'bombi',null,n);refresh()
}
$('carry').onchange=()=>{intervene(m,'carry',null,+$('carry').checked);refresh()}
function islandsExperiment(){
 pause();$('seed').value=1789;$('map').selectedIndex=0
 m=newWorld(1789,0);intervene(m,'isole');intervene(m,'bombi',null,24)
 intervene(m,'carry',null,0);control=copy(m);start=copy(m);intervene(m,'carry',null,1)
 $('metric').value='plants';$('trait').selectedIndex=2
 $('views').firstElementChild.click();$('tools').firstElementChild.click()
 reset();notice('Stessi bombi, solo il ramo verde trasporta polline. Avvia e osserva Voli.')
}
$('islands').onclick=islandsExperiment
if(document.body.dataset.demo==='islands')islandsExperiment()

$('activate').onclick=()=>{intervene(m,'suolo');refresh()}
$('halt').onclick=()=>update('decay',0)
$('resume').onclick=()=>update('decay',100)
function soilExperiment(){
 pause();$('seed').value=1789;$('map').selectedIndex=0
 m=newWorld(1789,0);intervene(m,'suolo');intervene(m,'decay',null,0)
 control=copy(m);start=copy(m);intervene(m,'decay',null,100)
 $('metric').value='hares';$('trait').selectedIndex=0
 $('views').firstElementChild.click();$('tools').firstElementChild.click()
 reset();notice('Riciclo attivo in verde e fermo in arancio. Avanza di 30 giorni.')
}
$('soilDemo').onclick=soilExperiment
if(document.body.dataset.demo==='soil')soilExperiment()
function percent(x){return x==null?'—':(100*x).toFixed(1)+'%'}
function pairName(pair){return pair.map(i=>hapNames[i]).join('/')}
function selectedPair(id){return $(id).value.split('').map(Number)}
function probabilities(pair){
 const p=[0,0,0,0],c=m.config.cross/100,u=m.config.mutation/100
 for(const i of [0,1])for(const swap of [0,1]){
  const h=(pair[i]&2)|(pair[i^swap]&1)
  for(const changes of [0,1,2,3]){
   p[h^changes]+=.5*(swap?c:1-c)*(changes&1?u:1-u)*(changes&2?u:1-u)
  }
 }
 return p
}
function predict(){
 const a=probabilities(selectedPair('mother')),b=probabilities(selectedPair('father'))
 let discord=0,html='<tr><th>×</th>'+hapNames.map(h=>'<th>'+h+'</th>').join('')+'</tr>'
 for(let i=0;i<4;i++){
  html+='<tr><th>'+hapNames[i]+'</th>'
  for(let j=0;j<4;j++){
   const p=a[i]*b[j],mask=i|j
   if(mask===1||mask===2)discord+=p
   html+=p?'<td class="'+(mask&2?'gold':'violet')+'">'+(mask&1?'●':'○')+'<br><small>'+(p<.0001?'&lt;0.01%':(100*p).toFixed(2)+'%')+'</small></td>':'<td class="absent">–</td>'
  }
  html+='</tr>'
 }
 $('punnett').innerHTML=html
 $('prediction').textContent='Tratti discordanti attesi '+percent(discord)+' · Mutazione per allele '+m.config.mutation+'%'
}
for(const id of ['mother','father']){
 for(let a=3;a>=0;a--)for(let b=a;b>=0;b--)$(id).add(new Option(pairName([a,b]),''+a+b))
 $(id).value='30';$(id).onchange=predict
}
$('brushGene').onclick=()=>{
 pause();tool='genotipo'
 for(const b of $('tools').children)b.className=''
 notice('Tocca una cella libera per piantare '+pairName(selectedPair('mother'))+'.')
}
$('exportGenes').onclick=()=>{
 const rows=['ramo,giorno,x,y,stato,aplotipo1,aplotipo2,tolleranza,macchie,generazione,idPianta,quotaEst']
 for(const w of [m,control].filter(Boolean))for(const [state,pop] of [['pianta',w.flora.plants],['seme',w.flora.bank]]){
  pop.forEach((a,i)=>{if(a)rows.push([w===m?'esperimento':'controllo',w.t,i%W,i/W|0,state,...a.pair.map(h=>hapNames[h]),a.gene,(a.pair[0]|a.pair[1])&1,a.gen,a.node,a.ancestry].join(','))})
 }
 file('genotipi-'+m.seed+'.csv',rows.join('\n'),'text/csv')
}
for(const [id,target] of [['genMonth','month'],['genYear','year'],['genReset','rewind']])$(id).onclick=()=>$(target).click()
function mendelExperiment(){
 pause()
 m=geneticWorld(clip(Math.trunc(+$('seed').value),0,4294967295),$('map').selectedIndex)
 intervene(m,'cross',null,0);control=copy(m);start=copy(m);intervene(m,'cross',null,50)
 $('metric').value='mismatch';$('trait').selectedIndex=2
 $('mother').value=$('father').value='30'
 $('views').firstElementChild.click();$('tools').firstElementChild.click()
 reset();notice('Ricombinazione al 50% contro 0%. Avanza e osserva Flora.')
}
$('genDemo').onclick=mendelExperiment
if(document.body.dataset.demo==='mendel')mendelExperiment()
function selectPlant(i){
 const a=m.flora.plants[i]||m.flora.bank[i]
 plantNode=plantRoot=a?.node??null
 m.selectedCell=a?i:null
 showParents()
}
function showParents(){
 const tree=m.split.tree,a=tree[plantNode]
 $('nodes').replaceChildren();$('returnPlant').disabled=plantRoot===plantNode
 if(!a){$('nodeInfo').textContent='Seleziona una pianta o un seme sulla mappa.';return}
 const name=v=>'#'+v.id+timingLabel(v)+' · '+pairName(v.pair)+' · Est '+percent(v.ancestry)
 for(const [role,id] of [['Soggetto',a.id],['Ricevente',a.mother],['Polline',a.father]]){
  if(id===null)continue
  const b=document.createElement('button')
  b.textContent=role+' '+name(tree[id])
  if(id===a.id)b.className='on'
  b.onclick=()=>{plantNode=id;m.selectedCell=tree[id].cell;showParents()}
  $('nodes').append(b)
 }
 const state=m.flora.plants[a.cell]?.node===a.id?'viva':m.flora.bank[a.cell]?.node===a.id?'seme':'archiviata'
 $('nodeInfo').textContent=(a.mother===null?'Fondatrice':'Seme deposto')+' al giorno '+a.day+' · Gen. '+a.gen+' · Cella '+a.cell%40+', '+Math.floor(a.cell/40)+' · '+state+'. Il bordo dorato indica la cella di origine.'
}
function refreshValleys(r,q){
 const s=m.split
 $('west').value=s.west;$('westVal').value=s.west+'%'
 $('barrier').textContent=s.closed?'Apri barriera':'Chiudi barriera'
 $('filterCross').checked=s.filter
 $('contactReset').disabled=!start
 $('valleys').textContent='Allele T · Ovest '+percent(r.westT)+' ('+r.westPlants+' piante) · Est '+percent(r.eastT)+' ('+r.eastPlants+'). Divario '+(r.gap==null?'—':(100*r.gap).toFixed(1)+' punti')
 $('plantFlow').textContent='Piante miste vive '+r.mixed+(q?' · Controllo '+q.mixed:'')+'. Incroci diretti fra origini pure · '+r.hybridSeeds+' semi, '+r.hybridBorn+' germinazioni. Tentativi esclusi dal filtro '+r.blocked+'.'
 $('findMix').disabled=!r.mixed
 if(plantNode==null)m.selectedCell=null
 showParents()
}
$('west').oninput=()=>{intervene(m,'west',null,+$('west').value);refresh()}
$('barrier').onclick=()=>{intervene(m,'closed',null,!m.split.closed);refresh()}
$('filterCross').onchange=()=>{intervene(m,'filter',null,$('filterCross').checked);refresh()}
$('contactYear').onclick=()=>$('year').click()
$('contactReset').onclick=()=>$('rewind').click()
$('returnPlant').onclick=()=>{plantNode=plantRoot;m.selectedCell=m.split.tree[plantRoot].cell;showParents()}
$('findMix').onclick=()=>{
 pause()
 const mixed=m.flora.plants.flatMap((a,i)=>a&&a.ancestry>0&&a.ancestry<1?[i]:[])
 const prev=m.split.tree[plantRoot]?.cell
 const i=mixed[(mixed.indexOf(prev)+1)%mixed.length]
 $('views').lastElementChild.click();$('tools').firstElementChild.click()
 focus=i;selectPlant(i);inspect()
}
$('treeCSV').onclick=()=>{
 const rows=['ramo,id,ricevente,polline,cella,giorno,quotaEst,generazione,aplotipo1,aplotipo2,inizioEreditato,durataEreditata,offertaNettare']
 for(const w of [m,control].filter(Boolean))for(const a of w.split.tree)rows.push([w===m?'esperimento':'controllo',a.id,a.mother,a.father,a.cell,a.day,a.ancestry,a.gen,...a.pair.map(h=>hapNames[h]),a.onset,a.duration,a.reward].join(','))
 file('genealogia-piante-'+m.seed+'.csv',rows.join('\n'),'text/csv')
}
function valleyExperiment(){
 pause()
 m=splitWorld(clip(Math.trunc(+$('seed').value),0,4294967295),$('map').selectedIndex)
 for(let i=0;i<240;i++)advance(m)
 start=copy(m);control=copy(m);intervene(m,'closed',null,false)
 $('metric').value='mixed';$('trait').selectedIndex=2
 $('views').firstElementChild.click();$('tools').firstElementChild.click()
 reset();notice('Dopo 240 giorni di isolamento la barriera è aperta solo nel ramo verde. Avanza di 120 giorni.')
}
$('contactDemo').onclick=valleyExperiment
if(document.body.dataset.demo==='valleys'){
 $('map').selectedIndex=1;$('seed').value=3;valleyExperiment()
}

function refreshSeason(r,q){
 $('regime').textContent='Isolamento · '+(m.pheno.contrast?'ovest precoce, est tardivo':'entrambe precoci')+'. Ora '+(m.split.closed?'barriera chiusa':'passaggio libero')+' e nessun vantaggio stagionale.'
 $('restartIsolation').hidden=!!m.nectar
 if(m.nectar)$('regime').textContent='Stagione uniforme · '+(m.split.closed?'barriera chiusa':'passaggio libero')
 $('precoci').textContent='Precoci per valle · Ovest '+percent(r.earlyW)+' · Est '+percent(r.earlyE)
 const ctx=$('calendar').getContext('2d'),rows=m.history.slice(-120)
 const peak=Math.max(1,...rows.map(v=>Math.max(v.bloomW,v.bloomE)))
 ctx.fillStyle='#0c191d';ctx.fillRect(0,0,360,84)
 rows.forEach((v,i)=>{
  if(v.day%30===0){ctx.fillStyle='#39494a';ctx.fillRect(i*3,0,1,84)}
  ctx.fillStyle='#ffcb78';ctx.fillRect(i*3,41,3,-Math.ceil(39*v.bloomW/peak))
  ctx.fillStyle='#83dafa';ctx.fillRect(i*3,43,3,Math.ceil(39*v.bloomE/peak))
 })
 $('period').textContent='Giorni '+rows[0].day+'–'+m.t+' · Picco '+peak+' fiori · '+rows.filter(v=>v.bloomW&&v.bloomE).length+' giorni in comune · '+rows.reduce((n,v)=>n+v.localPairs,0)+' coppie-giorno in celle vicine'
 const result=v=>v.hybridSeeds+' semi, '+v.hybridBorn+' germinati'
 $('comparison').textContent='Incroci tra origini pure · '+result(r)+'. '+(q?'Controllo '+(control.pheno.sync?'sincronizzato':'ereditario')+' · '+result(q)+'.':'')
 $('sync').checked=m.pheno.sync
 $('evoControls').hidden=!m.pheno.variable;$('fixedSeason').hidden=!!m.pheno.variable
 $('seasonTitle').textContent=m.pheno.variable?'Calendari in evoluzione':'Due primavere'
 if(m.pheno.variable)plotTiming(r)
}
function seasonExperiment(contrast,variable=false){
 pause()
 m=(variable?evolvingWorld:phenologyWorld)(clip(Math.trunc(+$('seed').value),0,4294967295),$('map').selectedIndex,contrast)
 while(m.t<359)advance(m)
 control=openValleys(m);start=copy(m);start.syncControl=true
 $('metric').value='hybridSeeds';$('trait').selectedIndex=2
 $('views').firstElementChild.click();$('tools').firstElementChild.click()
 reset();notice('Valli riaperte. Avanza di 120 giorni e confronta gli incroci.')
}
$('seasonDemo').onclick=()=>seasonExperiment(true)
$('opposite').onclick=()=>seasonExperiment(true,m.pheno.variable)
$('equal').onclick=()=>seasonExperiment(false,m.pheno.variable)
$('sync').onchange=()=>{intervene(m,'sync',null,$('sync').checked);refresh()}
$('seasonYear').onclick=()=>$('year').click()
$('seasonReset').onclick=()=>$('rewind').click()
if(document.body.dataset.demo==='pheno'){
 $('map').selectedIndex=1;$('seed').value=3;seasonExperiment(true)
}

function timingLabel(a){
 if(!m.pheno)return ''
 if(!m.pheno.variable)return a.onset?' · Tardiva':' · Precoce'
 return ' · Dal g. '+a.onset+' per '+a.duration+' giorni'+(m.nectar?' · Offerta '+a.reward:'')
}
function plotTiming(r){
 const fmt=v=>v==null?'—':v.toFixed(1)
 $('precoci').textContent='Apertura media ereditaria · Ovest '+fmt(r.startW)+' · Est '+fmt(r.startE)+' · Durata '+fmt(r.meanDuration)+' giorni'
 const ctx=$('evoPlot').getContext('2d'),counts=new Uint16Array(37*15*2)
 m.flora.plants.forEach((a,i)=>{if(a)counts[2*(a.onset+37*(28-a.duration))+east(i)]++})
 ctx.fillStyle='#0c191d';ctx.fillRect(0,0,370,90)
 for(let x=0;x<37;x+=6){ctx.fillStyle='#283c40';ctx.fillRect(x*10,0,1,90)}
 const peak=Math.max(1,...counts)
 counts.forEach((n,j)=>{
  if(!n)return
  ctx.globalAlpha=.4+.6*Math.sqrt(n/peak)
  ctx.fillStyle=j%2?'#83dafa':'#ffcb78'
  ctx.fillRect((j%74)*5,Math.floor(j/74)*6,4,5)
 })
 ctx.globalAlpha=1
 const bees=m.flight.bees,count=sign=>bees.filter(b=>Math.sign(b.bias)===sign).length
 $('beeTrend').textContent='Bombi · '+count(-1)+' viola · '+count(0)+' neutri · '+count(1)+' oro'
 $('preference').checked=m.pheno.preference
 $('drift').value=m.pheno.drift;$('driftVal').value=m.pheno.drift+'%'
}
$('drift').oninput=()=>{intervene(m,'drift',null,+$('drift').value);refresh()}
$('preference').onchange=()=>{intervene(m,'preference',null,$('preference').checked);refresh()}
$('evoDemo').onclick=()=>seasonExperiment(true,true)
if(document.body.dataset.demo==='evolution'){
 $('map').selectedIndex=1;$('seed').value=3;seasonExperiment(true,true)
}

function refreshNectar(r,q){
 const z=m.nectar,g=$('honey').getContext('2d')
 g.fillStyle='#101e21';g.fillRect(0,0,176,43)
 if(!m.hives)for(let i=0;i<24;i++){
  const b=m.flight.bees[i],x=6+14*(i%12)+7*(i>=12),y=i<12?11:30
  for(let dy=-9;dy<=9;dy++){
   const width=Math.min(6,10-Math.abs(dy))
   g.fillStyle=!b?'#293b3a':b.bias>0?'#ffc459':b.bias<0?'#c19ae7':'#9db9af'
   g.fillRect(x-width,y+dy,width*2+1,1)
   if(Math.abs(dy)<9){
    g.fillStyle=!b||dy<9-Math.ceil(17*b.energy/168)?'#192929':dy>6?'#bc7026':'#f6b637'
    g.fillRect(x-width+1,y+dy,width*2-1,1)
   }
  }
  if(b)for(let k=0;k<Math.floor(b.energy/42);k++){g.fillStyle='#fff5bf';g.fillRect(x-4+k*2,y+4,1,2)}
 }
 $('nectarDay').textContent='GIORNO '+m.t%120+' / 119'
 const summary=v=>v.bees+' bombi · '+v.plants+' piante · '+v.germinated+' germinazioni'
 $('nCompare').textContent=summary(r)+(q?'. Controllo '+(control.config.carry?'con':'senza')+' trasporto · '+summary(q):'')
 $('nLedger').textContent='Nettare prodotto '+r.production+' · raccolto '+r.harvest+' · perso '+r.spoiled+' · nei fiori '+r.nectar+'. Visite a vuoto '+r.emptyVisits+'. Semi da bombi '+r.beeSeeds+'.'
 for(const k of ['supply','local']){$(k).value=z[k];$(k+'Val').value=z[k]+'%'}
 $('nCarry').checked=!!m.config.carry;$('empty').checked=z.empty
}
function nectarExperiment(supply){
 pause()
 m=nectarWorld(clip(Math.trunc(+$('seed').value),0,4294967295),$('map').selectedIndex)
 intervene(m,'supply',null,supply)
 control=copy(m);intervene(control,'carry',null,0)
 start=copy(m);start.noCarry=true
 $('metric').value='bees'
 $('views').firstElementChild.click();$('tools').firstElementChild.click()
 reset();notice('Avanza di 30 giorni per osservare la raccolta. Fine anno mostra la generazione successiva.')
}
$('nDemo').onclick=$('rich').onclick=()=>nectarExperiment(100)
$('poor').onclick=()=>nectarExperiment(25)
$('nCarry').onchange=()=>{intervene(m,'carry',null,+$('nCarry').checked);refresh()}
$('empty').onchange=()=>{intervene(m,'empty',null,$('empty').checked);refresh()}
for(const k of ['local','supply'])$(k).oninput=()=>{intervene(m,k,null,+$(k).value);refresh()}
$('nReset').onclick=()=>$('rewind').click()
$('nMonth').onclick=()=>$('month').click()
$('nYear').onclick=()=>{
 pause()
 const steps=120-(m.t+1)%120
 for(let i=0;i<steps;i++){advance(m);if(control)advance(control);if(m.divergence)award40(m)}
 anim=-1000;refresh();notice('Fine anno · Giorno '+m.t)
}
if(document.body.dataset.demo==='nectar'){
 $('map').selectedIndex=1;$('seed').value=3;nectarExperiment(100)
}

function refreshNest(r,q){
 const h=m.hives,s=h.sites[nestFocus],team=m.flight.bees.filter(b=>b.home===nestFocus)
 $('nestDay').textContent='GIORNO '+m.t%120+' / 119'
 $('nestInfo').textContent=s.ruined?'Nido distrutto':team.length+' operaie · '+team.filter(b=>b.i===s.i).length+' nel nido · '+team.reduce((v,b)=>v+b.cargo,0)+' unità in viaggio'
 $('nestBudget').textContent='Scorte '+s.store+' = 180 iniziali + '+s.income+' consegnate − '+s.spent+' spese o perse. '+s.trips+' rientri con carico. Distanza media visite '+(s.visits?(s.rangeSum/s.visits).toFixed(1):'—')+' celle.'
 const summary=v=>v.activeNests+' nidi, '+v.bees+' bombi'
 $('nestCompare').textContent='Esperimento · '+summary(r)+(q?'. Controllo a '+control.hives.radius+' celle · '+summary(q):'')
 for(const k of ['radius','winter']){$(k).value=h[k];$(k+'Val').value=h[k]+(k==='radius'?' celle':' al giorno')}
 $('exclusive').checked=h.exclusive
}
buttons('homes',['A · Ambra','B · Lago','C · Rosa'],k=>{nestFocus=+k;if(m.hives)refreshNest(m.history.at(-1),control?.history.at(-1))})
for(const k of ['radius','winter'])$(k).oninput=()=>{intervene(m,k,null,+$(k).value);refresh()}
$('exclusive').onchange=()=>{intervene(m,'exclusive',null,$('exclusive').checked);refresh()}
$('hView').onclick=()=>$('views').children[5].click()
for(const [a,b] of [['hYear','nYear'],['hMonth','month'],['hReset','rewind']])$(a).onclick=()=>$(b).click()
function nestExperiment(){
 pause()
 m=nestWorld(clip(Math.trunc(+$('seed').value),0,4294967295),$('map').selectedIndex)
 start=copy(m);start.shortRange=true;control=copy(m);intervene(control,'radius',null,4)
 $('homes').firstElementChild.click();$('metric').value='activeNests'
 $('views').firstElementChild.click();$('tools').firstElementChild.click()
 reset();notice('Nove celle contro quattro. Avanza di 30 giorni per osservare la raccolta.')
}
$('hDemo').onclick=nestExperiment
if(document.body.dataset.demo==='nests'){
 $('map').selectedIndex=1;$('seed').value=3;nestExperiment()
}

function describeSeed(){
 const e=m.forest.log[seedTrace]
 $('routeInfo').textContent=e?'Seme #'+e.node+' · '+(e.bird==null?'Caduta spontanea':'Uccello '+(e.bird+1))+' · '+e.distance+' celle · deposito al giorno '+e.day+' · '+e.status+(e.mature?' dal giorno '+e.mature:'')+'. La linea collega le origini delle generazioni.':'Seleziona un discendente o un seme in Flora per risalire alla madre.'
}
function refreshForest(r,q){
 const f=m.forest,ctx=$('succession').getContext('2d')
 $('forestDay').textContent='GIORNO '+m.t
 $('forestCounts').textContent=r.canopy+' adulti · '+r.youngTrees+' giovani · '+r.treeSeeds+' semi a terra. Frutti mangiati '+r.fruitEaten+' · in viaggio '+f.birds.filter(b=>b.load).length+'.'
 ctx.fillStyle='#0c191d';ctx.fillRect(0,0,360,90)
 const peak=Math.max(1,r.colonists,q?.colonists||0,...m.history.slice(-600).map(h=>h.colonists),...(control?.history.slice(-600).map(h=>h.colonists)||[]))
 const first=Math.max(0,m.t-599),span=Math.max(120,m.t-first)
 for(const [w,color] of [[control,'#ffa375'],[m,'#cbf58e']])if(w){
  ctx.strokeStyle=color;ctx.beginPath();ctx.lineWidth=2
  for(const h of w.history.slice(-600))ctx.lineTo(359*(h.day-first)/span,87-83*h.colonists/peak)
  ctx.stroke()
 }
 $('forestPair').textContent='Nuovi adulti · Verde '+r.colonists+(q?' · Arancio '+q.colonists:'')+' · Giorni '+first+'–'+m.t
 $('groveCount').textContent=r.remoteTrees+' adulti lontani · '+r.groves+' nuovi boschi isolati di almeno tre adulti'+(q?' contro '+q.groves+' nel controllo.':'.')
 $('disperse').checked=f.carry
 for(const k of ['delay','threshold']){$(k).value=f[k];$(k+'Val').value=f[k]+(k==='delay'?' giorni':'%')}
 $('traceSeed').disabled=!r.remoteTrees
 describeSeed()
}
$('traceSeed').onclick=()=>{
 pause()
 const f=m.forest,list=f.wood.filter(a=>a?.age>=90&&a.node!=null&&f.log[a.node].distance>=4).map(a=>a.node)
 seedTrace=list[(list.indexOf(seedTrace)+1)%list.length]
 $('views').children[4].click();$('tools').firstElementChild.click()
 focus=f.log[seedTrace].i;if(W>40)centerOn(focus);inspect();describeSeed()
}
$('forestCSV').onclick=()=>{
 const rows=['ramo,seme,madre,origine,cella,raccolta,deposito,uccello,trasporto,distanza,stato,germinazione,maturita']
 for(const w of [m,control].filter(Boolean))for(const e of w.forest.log)rows.push([w===m?'esperimento':'controllo',e.node,e.parent,e.from,e.i,e.picked,e.day,e.bird==null?'':e.bird+1,+e.carried,e.distance,e.status,e.sprout,e.mature].join(','))
 file('disseminazione-'+m.seed+'.csv',rows.join('\n'),'text/csv')
}
for(const k of ['delay','threshold'])$(k).oninput=()=>{intervene(m,k,null,+$(k).value);refresh()}
$('disperse').onchange=()=>{intervene(m,'disperse',null,$('disperse').checked);refresh()}
for(const [a,b] of [['forestYear','year'],['forestFive','years'],['forestReset','rewind']])$(a).onclick=()=>$(b).click()
$('ripe').onclick=()=>{
 pause()
 const steps=120-(m.t+56)%120
 if(W>40)return fastForward(steps)
 for(let n=0;n<steps;n++){advance(m);if(control)advance(control);if(m.divergence)award40(m)}
 anim=-1000;refresh()
}
function forestExperiment(){
 pause()
 m=forestWorld(clip(Math.trunc(+$('seed').value),0,4294967295),$('map').selectedIndex)
 start=copy(m);start.localSeed=true;control=copy(m);intervene(control,'disperse',null,false)
 $('metric').value='colonists';$('views').firstElementChild.click();$('tools').firstElementChild.click()
 reset();notice('Frutti maturi porta al giorno 64 del ciclo. Avanza di due anni per vedere i nuovi boschi.')
}
$('forestDemo').onclick=forestExperiment
if(document.body.dataset.demo==='forest'){
 $('map').selectedIndex=1;$('seed').value=3;forestExperiment()
}

$('atlasDemo').onclick=()=>atlasExperiment()
$('wideDemo').onclick=()=>atlasExperiment(Math.max(2,+$('scale').value))
if(document.body.dataset.demo==='atlas'){
 $('seed').value=3;$('map').selectedIndex=1;atlasExperiment()
}

function refreshClimate(r,q){
 $('wind').value=m.geo.wind;$('heat').value=m.geo.heat;$('heatVal').value=m.geo.heat+' °C'
 const side=v=>'Ovest '+percent(v.westMoist)+' · Est '+percent(v.eastMoist)
 $('climatePair').textContent='Umidità · '+side(r)+(q?'. Controllo con vento da '+(control.geo.wind===1?'ovest':'est')+' · '+side(q):'')
 $('waterBudget').textContent='Ultimo giorno · Precipitazioni '+m.geo.rain.toFixed(1)+' · fusione '+r.melt.toFixed(1)+' · evaporazione '+m.geo.evap.toFixed(1)+(m.geo.inland?' · ai laghi ':' · al mare ')+r.seaOut.toFixed(1)+' unità. Neve accumulata '+r.snowPack.toFixed(1)+'.'
}
function ridgeIndex(){
 return focus>=0?focus:Math.floor((camera.x+320/camera.zoom)/16)+W*Math.floor((camera.y+200/camera.zoom)/16)
}
function drawRidge(){
 const i=ridgeIndex(),row=i/W|0,g=$('ridge').getContext('2d'),c=m.cells[i]
 g.fillStyle='#101e29';g.fillRect(0,0,320,68)
 for(let x=0;x<W;x++){
  const a=m.cells[row*W+x],h=Math.min(65,3+Math.round(a.z/64))
  g.fillStyle=a.water?'#28759e':a.snow>.02?'#cfebee':a.z>1700?'#978b84':'#668d52'
  g.fillRect(x*320/W,68-h,320/W,h)
  if(!a.water){g.fillStyle='#73daf0';g.fillRect(x*320/W,64-55*a.moist,320/W,2)}
 }
 g.fillStyle='#ffcb6a';g.fillRect(i%W*320/W,0,2,68)
 $('ridgeLabel').textContent='Riga '+row+' · '+(m.geo.inland&&c.sea?'Lago':regions[region(c)])+' · '+c.z+' m · '+c.temp.toFixed(1)+' °C · Umidità '+percent(c.moist)
 $('climateKey').textContent=({8:'Verde → ocra → grigio → bianco sopra 3.000 m',9:'Viola sotto −4 °C · verde temperato · rosso da 32 °C',10:'Azzurro crescente con il flusso · verde per il suolo'})[mode]||'Profilo ovest–est · umidità in azzurro'
 $('stepDown').disabled=c.sea
}
function goLand(i){
 if(i<0)return
 focus=i;centerOn(i);inspect()
}
$('ridge').onclick=e=>{
 const b=$('ridge').getBoundingClientRect()
 goLand(Math.floor(ridgeIndex()/W)*W+clip(Math.floor((e.clientX-b.left)*W/b.width),0,W-1))
}
$('layer').onchange=()=>{
 const next=+$('layer').value
 if(!next)$('views').firstElementChild.click()
 else{for(const b of $('views').children)b.className='';mode=next}
}
$('wind').onchange=()=>{intervene(m,'wind',null,+$('wind').value);refresh()}
$('heat').oninput=()=>{intervene(m,'heat',null,+$('heat').value);refresh()}
$('stepDown').onclick=()=>goLand(m.cells[ridgeIndex()].down)
function findLand(score){
 let best=-Infinity,at=-1
 m.cells.forEach((c,i)=>{const v=score(c);if(v>best){best=v;at=i}})
 goLand(at)
}
$('summit').onclick=()=>findLand(c=>c.z)
$('outlet').onclick=()=>findLand(c=>c.river&&m.cells[c.down].sea?c.area:-Infinity)
$('dryZone').onclick=()=>findLand(c=>c.water||c.temp<=0?-Infinity:-c.moist+c.temp*.001)
$('climateMonth').onclick=()=>$('month').click()
$('climateReset').onclick=()=>$('rewind').click()
function geoExperiment(){
 pause()
 m=continentWorld(clip(Math.trunc(+$('seed').value),0,4294967295),$('map').selectedIndex)
 start=copy(m);start.eastWind=true;control=copy(m);intervene(control,'wind',null,-1)
 $('metric').value='westMoist';$('views').firstElementChild.click();$('tools').firstElementChild.click()
 reset();notice('Stesso continente, venti opposti. Avanza di 30 giorni e confronta i versanti.')
}
$('geoDemo').onclick=geoExperiment
if(document.body.dataset.demo==='continent'){
 $('seed').value=3;$('map').selectedIndex=1;geoExperiment()
}

function launchReserve(seed,map,scale,inland){
 pause()
 m=String(inland).startsWith('guide')?guideWorld(seed,map,scale,inland.slice(5).toLowerCase(),+$('count39').value,+$('epochs40').value):String(inland).startsWith('herb')?herbWorld(seed,map,scale,inland.slice(4).toLowerCase(),+$('count39').value,+$('epochs40').value):String(inland).startsWith('tree')?treeWorld(seed,map,scale,inland.slice(4).toLowerCase(),+$('count39').value,+$('epochs40').value):String(inland).startsWith('museum')?museumWorld(seed,map,scale,inland.slice(6).toLowerCase(),+$('count39').value,+$('epochs40').value):String(inland).startsWith('div')?divergenceWorld(seed,map,scale,inland.slice(3).toLowerCase(),+$('count39').value,+$('epochs40').value):String(inland).startsWith('range')?rangeWorld(seed,map,scale,inland.slice(5).toLowerCase(),+$('count39').value):String(inland).startsWith('planet')?planetWorld(seed,map,scale,inland.slice(6).toLowerCase()):String(inland).startsWith('strata')?strataWorld(seed,map,scale,inland.slice(6).toLowerCase()):String(inland).startsWith('archive')?archiveWorld(seed,map,scale,inland.slice(7).toLowerCase()):String(inland).startsWith('crisis')?crisisWorld(seed,map,scale,inland.slice(6).toLowerCase()):String(inland).startsWith('mosaic')?mosaicWorld(seed,map,scale,inland.slice(6).toLowerCase()):String(inland).startsWith('herd')?herdWorld(seed,map,scale,inland.slice(4).toLowerCase()):String(inland).startsWith('niche')?nicheWorld(seed,map,scale,inland.slice(5).toLowerCase()):String(inland).startsWith('guild')?guildWorld(seed,map,scale,inland.slice(5).toLowerCase()):String(inland).startsWith('clan')?clanWorld(seed,map,scale,inland.slice(4).toLowerCase()):String(inland).startsWith('civic')?societyWorld(seed,map,scale,inland.slice(5).toLowerCase()):String(inland).startsWith('team')?collectiveWorld(seed,map,scale,inland.slice(4).toLowerCase()):String(inland).startsWith('talk')?voicesWorld(seed,map,scale,inland.slice(4).toLowerCase()):String(inland).startsWith('cult')?cultureWorld(seed,map,scale,inland.slice(4).toLowerCase()):String(inland).startsWith('beh')?behaviorWorld(seed,map,scale,inland.slice(3).toLowerCase()):String(inland).startsWith('onto')?ontoWorld(seed,map,scale,inland.slice(4).toLowerCase()):String(inland).startsWith('dev')?developmentWorld(seed,map,scale,inland.slice(3).toLowerCase()):String(inland).startsWith('morph')?morphWorld(seed,map,scale,inland.slice(5).toLowerCase()):String(inland).startsWith('bio')?bioWorld(seed,map,scale,inland.slice(3).toLowerCase()):String(inland).startsWith('eco')?ecoWorld(seed,map,scale,inland.slice(3).toLowerCase()):['ridge','coast','isles'].includes(inland)?radiationWorld(seed,map,scale,inland):inland==='arch'||inland==='classic'?archipelagoWorld(seed,map,scale,inland==='classic'):observatoryWorld(seed,map,scale,inland)
 start=control=null
 $('metric').value='families';$('tools').firstElementChild.click();$('views').firstElementChild.click()
 $('changes').checked=false
 reset()
 if(m.rad)visitRad(0)
 else if(m.arch)visitIsland(0)
 else if(inland)centerOn(Math.floor(.407*W)+W*Math.floor(.725*H))
 notice('Osservatorio · Confini chiusi agli organismi. Il primo censimento è disponibile.')
}
function refreshSurvey(){
 const snaps=m.survey.snapshots
 $('surface').textContent=N.toLocaleString('it-IT')+' CELLE · '+N/1000+'× AREA CLASSICA'
 $('habitat').textContent=m.rad?({ridge:'MONTAGNE',coast:'MARE',isles:'ISOLE'})[m.rad.kind]:m.arch?m.arch.pops.length+' ISOLE':m.geo.inland?'LAGHI INTERNI':'ISOLA'
 $('snap').max=snaps.length-1
 const idx=censusDay===null?snaps.length-1:Math.max(0,snaps.findIndex(a=>a.day===censusDay))
 $('snap').value=idx
 const s=snaps[idx],base=snaps[0],change=$('changes').checked
 const ctx=$('archive').getContext('2d')
 const temp=refreshSurvey.canvas??=document.createElement('canvas')
 temp.width=W;temp.height=H
 const t=temp.getContext('2d'),img=t.createImageData(W,H),pix=new Uint32Array(img.data.buffer)
 let gains=0,losses=0,young=0
 for(let i=0;i<N;i++){
  const a=s.data.charCodeAt(i)-65,b=base.data.charCodeAt(i)-65,type=a&7
  const newWood=(a&8)&&!(b&8),gone=!(a&8)&&(b&8)
  if(newWood)gains++
  if(gone)losses++
  if(a&16)young++
  const color=change?(newWood?15:gone?67:a&16?54:type<2?25:32):[25,29,63,92,37,21,10,84][type]
  pix[i]=palette[color]
 }
 t.putImageData(img,0,0);ctx.imageSmoothingEnabled=false;ctx.drawImage(temp,0,0,320,200)
 $('snapDay').textContent='Giorno '+s.day
 $('snapKey').textContent=change?'Dal giorno 0 · verde nuovi adulti, rosso perdite, ambra giovani.':'Carta degli ambienti · una rilevazione ogni 30 giorni.'
 $('snapInfo').textContent=change?gains+' celle con nuovi alberi · '+losses+' perdute · '+young+' giovani.':s.trees+' alberi adulti · '+s.arid+' celle aride · '+s.families+' famiglie di lepri.'
 $('previousSnap').disabled=idx===0
 $('latestSnap').disabled=censusDay===null
}
$('archive').onclick=e=>{
 const b=$('archive').getBoundingClientRect()
 const x=clip(Math.floor((e.clientX-b.left)*W/b.width),0,W-1),y=clip(Math.floor((e.clientY-b.top)*H/b.height),0,H-1)
 goLand(y*W+x)
}
$('snap').oninput=()=>{censusDay=m.survey.snapshots[+$('snap').value].day;refreshSurvey()}
$('previousSnap').onclick=()=>{$('snap').value=Math.max(0,+$('snap').value-1);$('snap').oninput()}
$('latestSnap').onclick=()=>{censusDay=null;refreshSurvey()}
$('changes').onchange=refreshSurvey
$('surveyMonth').onclick=()=>$('month').click()
$('surveyYear').onclick=()=>$('year').click()
$('surveyReset').onclick=()=>$('rewind').click()
$('surveyCsv').onclick=()=>{
 const rows=['giorno,terra,alberiAdulti,celleAride,famiglieLepri']
 for(const s of m.survey.snapshots)rows.push([s.day,s.land,s.trees,s.arid,s.families].join(','))
 file('censimenti-'+m.seed+'.csv',rows.join('\n'),'text/csv')
}
$('generateReserve').onclick=()=>launchReserve(clip(Math.trunc(+$('seed').value),0,4294967295),$('map').selectedIndex,+$('sizeWorld').value,({island:false,inland:true})[$('geography').value]??$('geography').value)
$('surveyDemo').onclick=()=>launchReserve(clip(Math.trunc(+$('seed').value),0,4294967295),$('map').selectedIndex,6,true)
if(document.body.dataset.demo==='survey'){
 $('seed').value=3;$('map').selectedIndex=1;launchReserve(3,1,6,true)
}
const isleColors=['#87d9ff','#c6a5ff','#ffb467','#bce68a','#ff91a9','#ffe481','#77eddf','#d4c6a9']
function visitIsland(j){
 const i=m.arch.pops[j].sites[0]
 centerOn(i)
}
function refreshArch(){
 const a=m.arch,r=a.log.at(-1),n=a.log.length-1
 if(a.spec){
  for(const key of ['mutation','choice']){
   $('spec'+key).value=a.spec[key];$('spec'+key+'Val').value=a.spec[key]+'%'
  }
  refreshSpecies()
 }
 $('generation').textContent='GEN. '+n
 for(const key of ['flow','selection']){
  $(key).value=a[key];$(key+'Val').value=a[key]+'%'
 }
 const fmt=x=>x==null?'—':x.toFixed(3).replace('.',',')
 const pct=x=>Math.round(x*100)+'%'
 const list=$('isleRows')
 if(list.children.length!==a.pops.length){
  list.replaceChildren()
  for(let j=0;j<a.pops.length;j++){
   const b=document.createElement('button')
   b.style.cssText='display:flex;justify-content:space-between;width:100%;margin:4px 0;font:13px monospace'
   const name=document.createElement('b');name.style.color=isleColors[j];name.textContent=islands[j]
   b.append(name,document.createElement('span'));b.onclick=()=>visitIsland(j);list.append(b)
  }
 }
 r.rows.forEach((v,j)=>list.children[j].lastChild.textContent=(a.pops[j].temp+m.geo.heat).toFixed(1)+'°  D '+pct(v.freq[0])+'  H '+pct(v.het))
 const ctx=$('isleGraph').getContext('2d')
 ctx.fillStyle='#102123';ctx.fillRect(0,0,560,148)
 ctx.font='20px monospace'
 for(let i=0;i<3;i++){
  ctx.fillStyle='#324745';ctx.fillRect(64,14+i*60,482,2)
  ctx.fillStyle='#a5bdb4';ctx.fillText(100-i*50+'%',4,21+i*60)
 }
 for(let j=0;j<a.pops.length;j++){
  ctx.strokeStyle=ctx.fillStyle=isleColors[j];ctx.lineWidth=4;ctx.beginPath()
  a.log.forEach((v,i)=>ctx.lineTo(66+478*i/Math.max(1,n),134-120*v.rows[j].freq[0]))
  ctx.stroke();ctx.fillRect((n?544:66)-5,129-120*r.rows[j].freq[0],10,10)
 }
 const ref=control?.arch?.log.at(-1)
 $('neutral').textContent='D dal giorno 0 · FST neutro '+fmt(r.fst)+(ref?' · controllo '+fmt(ref.fst):'')+' · '+r.crosses+' incroci esterni nell’ultima generazione.'
}
$('nextGen').onclick=()=>fastForward(30-m.t%30)
$('tenGen').onclick=()=>fastForward(300-m.t%30)
$('isleReset').onclick=()=>$('rewind').click()
for(const key of ['flow','selection'])$(key).oninput=()=>{m.arch[key]=+$(key).value;refreshArch()}
$('rejoin').onclick=()=>{
 pause();m.arch.flow=0;start=structuredClone(m);start.contactTrial=true;control=structuredClone(m)
 m.arch.flow=25;refresh();notice('Controllo isolato · Esperimento con il 25% di incontri esterni')
}
$('isleCSV').onclick=()=>{
 const lines=['ramo,seme,giorno,isola,temperatura,selezione,scambiPercento,incrociTotali,FstNeutro,Hosservata,D,M1,M2,M3,M4,M5,M6,M7']
 for(const w of [m,control])if(w?.arch)for(const r of w.arch.log)
  r.rows.forEach((v,j)=>lines.push([w===m?'prova':'controllo',w.seed,r.day,islands[j],v.temp,r.selection,r.flow,r.crosses,r.fst,v.het,...v.freq].join(',')))
 file('arcipelago-'+m.seed+'.csv',lines.join('\n'),'text/csv')
}
$('archDemo').onclick=()=>launchReserve(clip(Math.trunc(+$('seed').value),0,4294967295),$('map').selectedIndex,4,'arch')
let chosenPair=[0,1]
function refreshSpecies(){
 const a=m.arch,r=a.log.at(-1),n=a.pops.length,groups=lineages(r)
 const grid=$('compatGrid')
 if(chosenPair.some(v=>v>=n))chosenPair=[0,1]
 if(grid.childElementCount!==(n+1)**2){
  grid.replaceChildren()
  grid.style.gridTemplateColumns='repeat('+(n+1)+',1fr)'
  for(let j=-1;j<n;j++)for(let k=-1;k<n;k++){
   const h=document.createElement(j<0||k<0?'b':'button')
   if(j<0||k<0){
    const idx=Math.max(j,k)
    if(idx>=0){h.textContent=islands[idx].slice(0,2);h.style.color=isleColors[idx]}
   }else h.onclick=()=>{chosenPair=[j,k];refreshSpecies()}
   grid.append(h)
  }
 }
 const pct=v=>(100*v).toFixed(1)+'%'
 for(let j=0;j<n;j++)for(let k=0;k<n;k++){
  const p=j===k?null:r.pairs.find(x=>x.j===Math.min(j,k)&&x.k===Math.max(j,k))
  const v=p?p.value:r.rows[j].within
  const el=grid.children[(j+1)*(n+1)+k+1]
  el.style.background=p?.streak>=5?'#873e39':'hsl('+(29+v*130)+' 36% '+(20+v*12)+'%)'
  el.style.borderColor=chosenPair[0]===j&&chosenPair[1]===k?'#fff5b4':'transparent'
  el.textContent=v<.005?'<1':Math.round(100*v)
  el.title=islands[j]+' × '+islands[k]+' · '+pct(v)
  el.setAttribute('aria-label',el.title)
 }
 const [j,k]=chosenPair,p=r.pairs.find(x=>x.j===Math.min(j,k)&&x.k===Math.max(j,k))
 $('pairInfo').textContent=islands[j]+' × '+islands[k]+' · '+pct(p?p.value:r.rows[j].within)+(p?' · '+p.streak+' generazioni sotto soglia':' · interna')+' · Segnali medi '+r.rows[j].signal.toFixed(1)+' e '+r.rows[k].signal.toFixed(1)+'.'
 $('cladeCount').textContent=(groups.length===1?'UN SOLO GRUPPO':groups.length+' SPECIE CANDIDATE')+(control?.arch?.spec?' · CONTROLLO '+lineages(control.arch.log.at(-1)).length:'')
 const names=$('cladeList');names.replaceChildren()
 groups.forEach((g,i)=>{
  const div=document.createElement('div')
  div.textContent=String.fromCharCode(65+i)+'  ·  '+g.map(j=>islands[j]).join(', ')
  names.append(div)
 })
 const events=[]
 let old=1
 a.log.forEach((row,i)=>{
  const count=lineages(row).length
  if(count!==old)events.push('G'+i+' · '+old+' → '+count)
  old=count
 })
 $('splitHistory').textContent=events.length?'Variazioni dei gruppi · '+events.slice(-5).join(' / '):'Nessuna separazione finora. Ricerca fino a 60 generazioni.'
 $('courtReport').textContent='Ultima generazione · '+r.mutations+' mutazioni del segnale · '+r.crosses+' su '+r.attempts+' incontri esterni accettati.'
}
$('untilSplit').onclick=()=>{
 fastForward(1800-m.t%30)
 splitGoal=lineages(m.arch.log.at(-1)).length
}
$('pairCSV').onclick=()=>{
 const lines=['ramo,seme,giorno,gruppi,isola1,isola2,segnale1,segnale2,interna1,interna2,compatibilita,generazioniSottoSoglia,barriera,mutazione,selettivita,tentativiEsterni,incrociEsterni,mutazioni']
 for(const w of [m,control])if(w?.arch?.spec)for(const r of w.arch.log){
  const count=lineages(r).length
  for(const p of r.pairs){
   const x=r.rows[p.j],y=r.rows[p.k]
   lines.push([w===m?'prova':'controllo',w.seed,r.day,count,islands[p.j],islands[p.k],x.signal,y.signal,x.within,y.within,p.value,p.streak,+(p.streak>=5),r.mutation,r.choice,r.attempts,r.crosses,r.mutations].join(','))
  }
 }
 file('barriere-'+m.seed+'.csv',lines.join('\n'),'text/csv')
}
for(const key of ['mutation','choice'])$('spec'+key).oninput=()=>{
 m.arch.spec[key]=+$('spec'+key).value
 $('spec'+key+'Val').value=m.arch.spec[key]+'%'
}
$('shuffleIsles').onclick=()=>{
 $('random').click()
 launchReserve(+$('seed').value,$('map').selectedIndex, +$('sizeWorld').value,m.guide?'guideIsles':m.herb?'herbIsles':m.tree?'treeIsles':m.museum?'museumIsles':m.divergence?'divIsles':m.range?'rangeIsles':m.planet?'planetIsles':m.strata?'strataIsles':m.archive?'archiveIsles':m.crisis?'crisisIsles':m.mosaic?'mosaicIsles':m.herd?'herdIsles':m.niche?'nicheIsles':m.guild?'guildIsles':m.clans?'clanIsles':m.society?'civicIsles':m.collective?'teamIsles':m.radio?'talkIsles':m.culture?'cultIsles':m.beh?'behIsles':m.onto?'ontoIsles':m.dev?'devIsles':m.morph?'morphIsles':m.bio?'bioIsles':m.eco?'ecoIsles':m.rad?'isles':'arch')
}
if(document.body.dataset.demo==='arch'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,4,'arch')
}
let station=0,radTips=[],radSelected=null,radCache=null
const radKeys={dispersal:'Dispersione',mutation:'Mutazioni',stress:'Disturbi locali',selection:'Selezione termica'}
for(const [key,label] of Object.entries(radKeys)){
 $('radInputs').insertAdjacentHTML('beforeend','<label class="row" for="rad'+key+'">'+label+'<output id="rad'+key+'Val"></output></label><input id="rad'+key+'" type="range" min="0" max="100">')
 $('rad'+key).oninput=()=>{m.rad[key]=+$('rad'+key).value;$('rad'+key+'Val').value=m.rad[key]+'%'}
}
function radName(r,j){return (r.kind==='isles'?islands:radNames)[j]}
function visitRad(j){
 station=j
 const p=m.rad.patches[j]
 centerOn(p.sites[0]);refreshRad();if(m.bio)refreshStudio()
}
function radDescribe(a){
 return ['rubino','rame','arancio','oro','turchese','viola','rosa'][a.tone]+' · ali '+['tonde','ovali','affusolate'][a.wing]+' · '+['uniformi','fascia','strisce','macchie'][a.pattern]
}
function radPortrait(ctx,a){
 const img=ctx.createImageData(24,22),v=new Uint32Array(img.data.buffer)
 if(a)aurea(a,12,12,0,(x,y,c)=>v[y*24+x]=palette[c])
 ctx.putImageData(img,0,0)
}
function radTree(r){
 const counts=new Map()
 for(const p of r.patches)for(const id of p.adults)counts.set(id,(counts.get(id)||0)+1)
 const ids=[...counts].sort((a,b)=>b[1]-a[1]).slice(0,10).map(p=>p[0])
 const dead=new Map()
 for(let n=r.history.length-2;n>=0&&dead.size<3;n--)for(const p of r.history[n].patches){
  const id=p.dominant
  if(id!=null&&!counts.has(id)&&!dead.has(id)&&dead.size<3)dead.set(id,r.nodes[id].end??n)
 }
 ids.push(...dead.keys())
 if(radSelected!=null&&!ids.includes(radSelected)){
  if(counts.has(radSelected))ids.push(radSelected)
  else radSelected=null
 }
 const graph=new Map()
 for(const tip of ids)for(let id=tip;id>=0&&!graph.has(id);){
  graph.set(id,[]);id=r.nodes[id].parent
 }
 for(const [id] of graph)if(id)graph.get(r.nodes[id].parent).push(id)
 const canvas=$('radTree'),ctx=canvas.getContext('2d')
 canvas.height=56+35*Math.max(2,ids.length)
 ctx.fillStyle='#102123';ctx.fillRect(0,0,840,canvas.height)
 ctx.font='15px monospace'
 const X=g=>20+570*g/Math.max(1,r.g)
 const steps=Math.min(6,r.g)
 for(let i=0;i<=steps;i++){
  const g=Math.round(r.g*i/Math.max(1,steps)),x=X(g)
  ctx.fillStyle='#294340';ctx.fillRect(x,25,1,canvas.height-32)
  ctx.fillStyle='#a7cbb2';ctx.fillText('G'+g,x-9,18)
 }
 radTips=[]
 const icon=document.createElement('canvas');icon.width=24;icon.height=22
 function branch(id){
  const a=r.nodes[id],x=X(a.gen),child=graph.get(id)
  const ys=child.map(k=>[k,branch(k)])
  if(ids.includes(id)){
   const y=45+35*radTips.length,extinct=!counts.has(id)
   radTips.push({id,y})
   const color=id===radSelected?'#ffe87b':extinct?'#f89978':'#addd9a'
   ctx.fillStyle=color
   const end=extinct?X(dead.get(id)):X(r.g)
   ctx.fillRect(x,y,end-x+1,2)
   if(extinct)ctx.fillText('×',end-4,y+5)
   radPortrait(icon.getContext('2d'),a);ctx.imageSmoothingEnabled=false;ctx.drawImage(icon,600,y-17,38,35)
   ctx.fillText('L'+id+'  '+(extinct?'scomparsa':counts.get(id)+' vive'),645,y+5)
   ys.push([null,y])
  }
  const y=(ys[0][1]+ys.at(-1)[1])/2
  ctx.fillStyle='#76b5a7'
  for(const [k,v] of ys)if(k!=null)ctx.fillRect(x,v,X(r.nodes[k].gen)-x+1,2)
  ctx.fillRect(x,ys[0][1],2,ys.at(-1)[1]-ys[0][1]+1)
  ctx.fillStyle='#ffcb73';ctx.fillRect(x-2,y-2,5,5)
  return y
 }
 if(ids.length)branch(0)
 $('radBranch').textContent=radSelected==null?'Seleziona una punta per leggere la sua storia.':'L'+radSelected+' · '+radDescribe(r.nodes[radSelected])+' · '+(radSelected===0?'fondatrice':'discende da L'+r.nodes[radSelected].parent+' · G'+r.nodes[radSelected].gen+' · '+radName(r,r.nodes[radSelected].site))
}
$('radTree').onclick=e=>{
 const b=$('radTree').getBoundingClientRect(),y=(e.clientY-b.top)*$('radTree').height/b.height
 const tip=radTips.find(t=>Math.abs(t.y-y)<17)
 if(tip){radSelected=tip.id;radTree(m.rad)}
}
function refreshRad(){
 const r=m.rad,h=r.history.at(-1)
 for(const key in radKeys){$('rad'+key).value=r[key];$('rad'+key+'Val').value=r[key]+'%'}
 if(radCache!==h){
  radCache=h
  $('radTotals').textContent='G'+r.g+' · '+h.patches.reduce((v,p)=>v+p.n,0)+' ADULTI · '+h.types+' LINEE'
  $('radCount').textContent=h.patches.filter(p=>p.n).length+' / '+r.patches.length
  $('radStatus').textContent=h.mutations+' MUTAZIONI'+(control?.rad?' · CONTROLLO '+control.rad.history.at(-1).types+' LINEE':'')
  $('radEvents').textContent=r.events.slice(-5).reverse().map(e=>'G'+e.gen+' · '+(e.type==='arrivo'?radName(r,e.from)+' → '+radName(r,e.site)+' (L'+e.id+')':'estinzione locale a '+radName(r,e.site))).join('   /   ')||'Nessuna colonizzazione finora.'
  const bar=$('radSites');bar.replaceChildren()
  h.patches.forEach((p,j)=>{
   const b=document.createElement('button'),c=document.createElement('canvas')
   c.width=24;c.height=22;c.style='width:32px;image-rendering:pixelated'
   radPortrait(c.getContext('2d'),r.nodes[p.dominant])
   b.style='display:flex;align-items:center;padding:2px;gap:3px;font-size:12px'
   b.append(c,(j+1)+' '+radName(r,j)+' · '+p.n);b.onclick=()=>{radSelected=p.dominant;visitRad(j);radTree(r)}
   bar.append(b)
  })
  radTree(r)
 }
 Array.from($('radSites').children).forEach((b,j)=>b.className=j===station?'on':'')
 const p=r.patches[station],v=h.patches[station]
 $('radLocal').textContent=radName(r,station)+' · '+(p.temp+m.geo.heat).toFixed(1)+' °C · '+(v.n?'L'+v.dominant+' · '+radDescribe(r.nodes[v.dominant]):'nessuna Aurea')
}
$('radOne').onclick=()=>fastForward(m.rad.period-m.t%m.rad.period)
$('radTen').onclick=()=>fastForward(10*m.rad.period-m.t%m.rad.period)
$('radReset').onclick=()=>$('rewind').click()
$('radCSV').onclick=()=>{
 const lines=['ramo,seme,giorno,generazione,evento,origine,destinazione,linea']
 for(const w of [m,control])if(w?.rad)for(const e of w.rad.events)lines.push([w===m?'prova':'controllo',w.seed,e.day,e.gen,e.type,e.from==null?'':radName(w.rad,e.from),radName(w.rad,e.site),e.id].join(','))
 file('eventi-'+m.seed+'.csv',lines.join('\n'),'text/csv')
}
$('radTreeCSV').onclick=()=>{
 const lines=['ramo,seme,linea,genitore,giorno,generazione,stazione,tinta,ala,disegno,vive,generazioneEstinzione']
 for(const w of [m,control])if(w?.rad){
  const totals=Array(w.rad.nodes.length).fill(0)
  for(const p of w.rad.patches)for(const id of p.adults)totals[id]++
  w.rad.nodes.forEach((a,i)=>lines.push([w===m?'prova':'controllo',w.seed,i,a.parent,a.day,a.gen,radName(w.rad,a.site),a.tone,a.wing,a.pattern,totals[i],a.end??null].join(',')))
 }
 file('filogenesi-'+m.seed+'.csv',lines.join('\n'),'text/csv')
}
$('radDemo').onclick=()=>launchReserve(clip(Math.trunc(+$('seed').value),0,4294967295),$('map').selectedIndex,10,'ridge')
if(document.body.dataset.demo==='radiation'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,10,'ridge')
}
let ecoMask=null,watchEvent=-1
const ecoColors=['#cbef98','#ffad69','#c5a1ff','#66def4','#ff829e','#6fe9bb']
function ecoGeography(w){return (w.guide?'guide':w.herb?'herb':w.tree?'tree':w.museum?'museum':w.divergence?'div':w.range?'range':w.planet?'planet':w.strata?'strata':w.archive?'archive':w.crisis?'crisis':w.mosaic?'mosaic':w.herd?'herd':w.niche?'niche':w.guild?'guild':w.clans?'clan':w.society?'civic':w.collective?'team':w.radio?'talk':w.culture?'cult':w.beh?'beh':w.onto?'onto':w.dev?'dev':w.morph?'morph':w.bio?'bio':'eco')+w.rad.kind[0].toUpperCase()+w.rad.kind.slice(1)}
function setupEco(){
 const i=m.rad.patches[0].sites[0]
 $('evx').max=W-1;$('evy').max=H-1
 $('evx').value=i%W;$('evy').value=i/W|0
 $('evNotice').textContent=''
 $('evtarget').replaceChildren()
 $('evrx').value=12
 updateEvent(true)
}
for(const [id,d] of Object.entries(eventTypes))$('evtype').add(new Option(d[0],id))
$('evtype').value='release'
function readEvent(){
 const p={day:m.t+Number($('evdelay').value)}
 for(const k of ['type','name','area','habitat'])p[k]=$('ev'+k).value.trim()
 for(const k of ['x','y','value','rx','ry','low','high','coverage','minAge','maxAge','seed','target','k','shape','diet','gene','repeat','duration','interval'])p[k]=+$('ev'+k).value
 if(p.repeat===1)p.interval=Math.max(p.duration,p.interval)
 if(p.type!=='release'||p.target>=0)p.name='Locale'
 return p
}
function updateEvent(change=false){
 if(!m.eco)return
 const type=$('evtype').value,release=type==='release',species=!fieldTypes.includes(type)&&!['food','voles'].includes(type)
 const [label,unit,low,high,initial]=eventTypes[type]
 $('evunit').textContent=unit
 if(change){
  $('evrepeat').value=1
  Object.assign($('evvalue'),{min:low,max:high,value:initial})
  $('evduration').value=fieldTypes.includes(type)?10:1
 }
 const target=$('evtarget')
 if(change||target.dataset.count!=m.eco.catalog.length){
  const keep=target.value
  target.replaceChildren()
  if(release)target.add(new Option('Nuova specie',-1))
  else for(const [j,label] of ['Tutti','Erbivori','Predatori'].entries())target.add(new Option(label,-1-j))
  m.eco.catalog.forEach((s,j)=>target.add(new Option(s.name,j)))
  if(!change&&keep!=='')target.value=keep
  target.dataset.count=m.eco.catalog.length
 }
 if(m.bio&&!release){target.options[1].textContent='Piccoli';target.options[2].textContent='Grandi'}
 $('evk').options[0].textContent=m.bio?'Grande':'Predatore'
 $('evk').options[1].textContent=m.bio?'Piccola':'Erbivoro'
 $('evAnimals').hidden=!species
 $('evAges').hidden=!species||release
 $('evRelease').hidden=!release
 $('evNew').hidden=+target.value>=0
 $('evCenter').hidden=$('evarea').value==='all'
 $('evHeight').hidden=$('evarea').value!=='rect'
 $('evradius').textContent=$('evarea').value==='rect'?'Semilarghezza':'Raggio'
 const p=readEvent(),valid=validEvent(m,p)&&Array.from($('eventForm').querySelectorAll('input[type=number]')).every(el=>el.value!=='')
 ecoMask=valid&&$('evMask').checked?new Uint8Array(N):null
 const count=valid?eventArea(m,p,ecoMask&&watchEvent<0?i=>ecoMask[i]=1:null):0
 if(watchEvent>=0&&ecoMask)eventArea(m,m.eco.plan[watchEvent],i=>ecoMask[i]=1)
 $('evPreview').textContent=valid?count+' celle per il nuovo evento · Giorno '+p.day+(watchEvent>=0&&ecoMask?' · Mappa #'+(watchEvent+1):''):'Verifica valori, nome e intervallo ≥ durata.'
 $('evAdd').disabled=!valid
}
$('eventForm').oninput=e=>{watchEvent=-1;updateEvent(e.target.id==='evtype')}
function prepareControl(){
 if(!control&&$('autoControl').checked){start=copy(m);control=copy(m)}
}
$('evAdd').onclick=()=>{
 pause()
 const p=readEvent()
 try{
  if(!eventArea(m,p))throw Error('Nessuna cella idonea. Cambia area o filtro.')
  prepareControl();queueEvent(m,p);watchEvent=m.eco.plan.length-1
  $('evNotice').textContent='Evento '+m.eco.plan.length+' programmato per il giorno '+p.day+'.'
  refresh()
 }catch(err){$('evNotice').textContent=err.message}
}
$('evRun').onclick=()=>{pause();day()}
$('ecoNext').onclick=()=>fastForward(10)
$('ecoMonth').onclick=()=>fastForward(30)
$('ecoFork').onclick=()=>$('fork').click()
$('ecoReplay').onclick=()=>{
 if(!start?.eco)return
 const updates=m.morph?copy([...m.morph.log.slice(start.morph.log.length),...(m.morph.pending||[])]):[]
 const plan=copy(m.eco.plan),catalog=copy(m.eco.catalog),changes=m.bio?copy([...m.bio.changes.slice(start.bio.changes.length),...(m.bio.pending||[])]):[]
 const notes=m.planet?.notes,labels=m.museum?.labels,names=m.tree?.names,plants=m.herb?.names,studies=m.natural?.trials,lib=m.natural?.academy
 pause();m=copy(start);if(notes)m.planet.notes=notes;if(labels)m.museum.labels=labels;if(names)m.tree.names=names;if(plants)m.herb.names=plants;if(studies)m.natural.trials=studies;if(lib){m.natural.academy.campaigns=lib.campaigns;m.natural.academy.marks=Object.fromEntries(Object.entries(lib.marks).filter(([id])=>/^[CTD]/.test(id)||Number(id.slice(1))<(id[0]==='I'?m.natural.academy.issues:m.natural.papers).length))};control=copy(start);m.eco.plan=plan;m.eco.catalog=catalog;if(m.morph)m.morph.pending=updates;if(m.bio){syncWeb(m);m.bio.pending=changes;restoreWeb(m)}ecoRecord(m,m.history.at(-1));reset();visitRad(0)
 $('evNotice').textContent='Calendario ripristinato dal giorno '+m.t+'.'
}
function ecoPlot(){
 const g=$('ecoPlot').getContext('2d'),key=$('ecoMeasure').value,first=Math.max(0,m.t-179)
 const sets=[m,control].filter(Boolean).map(w=>w.eco.samples.slice(-180))
 let max=1
 if(key==='n')for(const s of sets)for(const h of s)for(const v of h.stats)max=Math.max(max,v.n)
 const x=d=>55+727*(d-first)/Math.max(1,m.t-first)
 g.fillStyle='#102123';g.fillRect(0,0,800,160);g.font='14px monospace';g.setLineDash([])
 for(let j=0;j<=4;j++){
  g.fillStyle='#354949';g.fillRect(54,12+30*j,729,1);g.fillStyle='#aac6b9'
  g.fillText(key==='n'?Math.round(max*(1-j/4)):100-j*25+'%',4,17+30*j)
 }
 g.fillText('G'+first,55,152);g.fillText('G'+m.t,724,152)
 for(const p of m.eco.plan)if(!p.stop||p.stop>p.day)for(let k=0;k<p.repeat;k++){
  const t=p.day+p.interval*k
  if(t>m.t||t+p.duration<=first||t>=p.stop)continue
  g.fillStyle='#f7bd7038';g.fillRect(x(Math.max(first,t)),12,Math.max(2,x(Math.min(m.t,t+p.duration,p.stop??Infinity))-x(Math.max(first,t))),120)
 }
 sets.forEach((samples,j)=>{
  g.setLineDash(j?[6,6]:[]);g.lineWidth=j?2:3
  m.eco.catalog.forEach((s,i)=>{
   g.beginPath();g.strokeStyle=ecoColors[i%ecoColors.length];let up=true
   for(const h of samples){
    const value=h.stats[i]?.[key]
    if(value==null){up=true;continue}
    const y=132-value*120/max
    if(up){g.moveTo(x(h.day),y);g.lineTo(x(h.day)+1,y);up=false}else g.lineTo(x(h.day),y)
   }
   g.stroke()
  })
 })
}
$('ecoMeasure').onchange=ecoPlot
function refreshEco(){
 const e=m.eco,h=e.samples.at(-1),q=control?.eco?.samples.at(-1)
 $('ecoStatus').textContent=q?'CONTROLLO DAL GIORNO '+start.t:'RAMO SINGOLO'
 $('ecoFork').textContent=q?'Sostituisci controllo':'Crea controllo'
 $('ecoReplay').disabled=!q
 const rows=$('ecoRows');rows.replaceChildren()
 const percent=v=>v==null?'—':Math.round(100*v)+'%'
 e.catalog.forEach((s,j)=>{
  const v=h.stats[j],tr=document.createElement('tr')
  let left=0,right=0,fruit=0
  for(const sample of e.samples.slice(-10)){
   const t=sample.stats[j];if(!t)continue
   left+=s.k?t.small*1.55:t.forestDiet;right+=s.k?t.large*6.4:t.openDiet;fruit+=t.fruit||0
  }
  const total=left+right+fruit,peak=Math.max(left,right,fruit)
  let menu=!total?'—':(peak/total<.6?'Mista':peak===fruit?'Frutti':s.k?(right>left?'Erbivori':'Arvicole'):(right>left?'Prato':'Sottobosco'))+' · '+percent(peak/total)
  if(m.bio){
   const weights=[...sources21,...e.catalog.map(z=>z.name)].map((name,col)=>[name,m.bio.history.slice(-10).reduce((sum,day)=>sum+(day[j+'/'+col]?.energy||0),0)])
   const all=weights.reduce((sum,z)=>sum+z[1],0),top=weights.sort((a,b)=>b[1]-a[1])[0]
   menu=all?top[0]+' · '+percent(top[1]/all):'—'
  }
  for(const text of [s.name,v.n,q?v.n-(q.stats[j]?.n||0):'—',percent(v.shape),percent(v.diet),v.gen?.toFixed(1)??'—',menu,[v.left,v.mixed,v.right].join(' / ')]){
   const td=document.createElement('td');td.textContent=text;tr.append(td)
  }
  tr.firstChild.style.color=ecoColors[j%ecoColors.length]
  rows.append(tr)
 })
 $('ecoLegend').textContent=q?'Tratteggio · controllo   /   Ambra · interventi':'Ambra · interventi'
 $('ecoDelta').textContent=q?'Δ rispetto al controllo · '+(m.kills-control.kills)+(m.bio?' catture · ':' erbivori catturati · ')+(m.caught-control.caught)+' arvicole catturate · '+Math.round(m.history.at(-1).food-control.history.at(-1).food)+' foraggio.':'Programma un intervento per confrontare due popolazioni dalla stessa origine.'
 ecoPlot();updateEvent()
 const idx=watchEvent<0?e.plan.length-1:watchEvent
 const local=$('ecoLocal')
 local.textContent=''
 if(idx>=0&&e.plan[idx]){
  const mask=new Uint8Array(N),n=eventArea(m,e.plan[idx],i=>mask[i]=1)
  const measure=w=>{
   let prey=0,hunters=0,food=0
   for(const a of w.animals)if(mask[a.i])a.k?hunters++:prey++
   for(let i=0;i<N;i++)if(mask[i])food+=w.cells[i].food
   return prey+(w.bio?' piccoli, ':' erbivori, ')+hunters+(w.bio?' grandi, ':' predatori, ')+Math.round(food)+' foraggio'
  }
  local.textContent='Area #'+(idx+1)+' · '+n+' celle attuali · '+measure(m)+(q?' · Controllo sulle stesse celle, '+measure(control):'')
 }
 $('eventCount').textContent=e.plan.length+' PROGRAMMATI'
 const list=$('evList');list.replaceChildren()
 e.plan.forEach((p,idx)=>{
  const row=document.createElement('div'),last=e.journal.findLast(r=>r.idx===idx),end=p.day+p.interval*(p.repeat-1)+p.duration-1
  row.textContent='#'+(idx+1)+' · G'+p.day+'–'+end+' · '+eventTypes[p.type][0]+' '+p.value+' '+(p.type==='release'&&p.target<0?p.name:'')+(p.stop?' · fermato':last?' · G'+last.day+' interessati '+last.affected:'')
  row.title=JSON.stringify(p)
  const show=document.createElement('button');show.textContent='Misura'
  show.onclick=()=>{watchEvent=idx;$('evMask').checked=true;if(p.area!=='all')centerOn(p.x+p.y*W);refreshEco()}
  row.append(' ',show)
  if(!p.stop&&m.t<end){
   const b=document.createElement('button');b.textContent='Ferma'
   b.onclick=()=>{pause();p.stop=m.t+1;refreshEco()}
   row.append(' ',b)
  }
  list.append(row)
 })
}
$('evSave').onclick=()=>file('protocollo-'+m.seed+'.json',JSON.stringify({format:'ecotono20',scale:m.scale,seed:m.seed,map:m.map,kind:m.rad.kind,plan:m.eco.plan},null,2),'application/json')
$('evOpen').onchange=async e=>{
 pause()
 try{
  const w=m,protocol=JSON.parse(await e.target.files[0].text())
  if(w!==m||protocol.format!=='ecotono20'||protocol.scale!==m.scale||protocol.kind!==m.rad.kind||!Array.isArray(protocol.plan)||!protocol.plan.length)throw Error('Verifica formato, geografia e dimensioni.')
  const test={scale:m.scale,t:m.t,eco:{catalog:copy(m.eco.catalog),plan:m.eco.plan.slice()}}
  for(const p of protocol.plan)queueEvent(test,p)
  prepareControl();m.eco.plan=test.eco.plan;watchEvent=0;m.eco.catalog=test.eco.catalog;ecoRecord(m,m.history.at(-1));refresh()
  $('evNotice').textContent='Protocollo aggiunto · seme originale '+protocol.seed+'.'
 }catch(err){$('evNotice').textContent='Importazione fallita. '+err.message}
 e.target.value=''
}
$('evLog').onclick=()=>{
 const lines=['giorno,evento,tipo,valore,celle,interessati,bersaglio']
 for(const r of m.eco.journal){const p=m.eco.plan[r.idx];lines.push([r.day,r.idx+1,p.type,p.value,r.cells,r.affected,r.sp].join(','))}
 file('eventi-esterni-'+m.seed+'.csv',lines.join('\n'),'text/csv')
}
$('ecoExport').onclick=()=>{
 const lines=['ramo,seme,giorno,specie,ruolo,vivi,forma,dieta,fiutoVigilanza,quotaBosco,generazione,etaZero,pascolo,sottobosco,erbivoriCatturati,arvicoleCatturate,energiaFrutti,specialistiBoscoArvicole,misti,specialistiPratoErbivori']
 for(const w of [m,control])if(w)for(const h of w.eco.samples)for(const s of h.stats){
  const a=w.eco.catalog[s.sp]
  lines.push([w===m?'prova':'controllo',w.seed,h.day,a.name,a.k?'predatore':'erbivoro',s.n,s.shape,s.diet,s.gene,s.forest,s.gen,s.young,s.openDiet,s.forestDiet,s.large,s.small,s.fruit||0,s.left,s.mixed,s.right].join(','))
 }
 file('coevoluzione-'+m.seed+'.csv',lines.join('\n'),'text/csv')
}
$('ecoDemo').onclick=()=>launchReserve(clip(Math.trunc(+$('seed').value),0,4294967295),$('map').selectedIndex,10,'ecoRidge')
$('evPreset').onclick=()=>{
 pause()
 const i=m.rad.patches[0].sites[0]
 const p={name:'Lince',k:1,shape:28,diet:78,gene:70,target:-1,day:m.t+1,x:i%W,y:i/W|0,low:0,high:6000,coverage:100,seed:73,habitat:'all',minAge:0,maxAge:300,interval:120,duration:1,repeat:1,rx:15,ry:8,area:'disk'}
 const events=[{...p,type:'release',value:32},{...p,type:'rain',value:5,area:'rect',rx:36,ry:24,day:m.t+5,duration:14,interval:30,repeat:2},{...p,type:'hunt',value:0,area:'all',day:m.t+20,duration:8,habitat:'wood'}]
 try{
  const tmp={scale:m.scale,t:m.t,eco:{catalog:copy(m.eco.catalog),plan:m.eco.plan.slice()}}
  for(const event of events)queueEvent(tmp,event)
  prepareControl();watchEvent=m.eco.plan.length
  for(const event of events)queueEvent(m,event)
  $('evNotice').textContent='Aggiunti introduzione, due siccità e sospensione della caccia nel bosco.'
  refresh()
 }catch(err){$('evNotice').textContent=err.message}
}
if(document.body.dataset.demo==='eco'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,10,'ecoRidge')
}
let draft21=null,pick21=0,walk21=true,observed21=false,baseCount21=0
const newAnimal21={...blueprint(),body:1,head:2,feet:2,ears:3,tail:3,back:1,coat:1,pigment:14,accent:12,mass:116,burn:86,woods:68,pace:84,sight:70,social:28,shape:46,diet:55}
function bioMessage(t){$('note21').textContent=t}
function syncDraft(){
 draft21=webSnapshot(m);baseCount21=m.eco.catalog.length;pick21=0;observed21=false
 $('work21').hidden=!!m.morph
 if(m.morph){if(m.guide){galleryState47={room:0,page:0,x:104,face:1,walk:0,which:0,from:0,to:-1};$('lost47').checked=false;state46={lead:0};for(const id of ['search46','type46','name46','note46'])$(id).value='';$('note46').dataset.key='';$('status46').textContent='';state45={code:'R1',key:'',trial:-1};$('progress45').textContent='';state44={code:'R1',other:'R2',start:0,end:-1};$('layer44').selectedIndex=0;$('early44').checked=false;$('grain44').value=5}if(m.herb){branchId43=-1;specimen43=0;$('name43').dataset.key='';$('msg43').textContent=''}if(m.tree){catalogPick43='';for(const id of ['query43','group43','state43'])$(id).value='';museumBranch42=-1;selected42=-1;other42=0;birth42=false;$('name42').dataset.key='';$('message42').textContent=''}if(m.museum){$('tag41').dataset.key='';taxon41=0;day41=-1;stone41=false;$('filter41').selectedIndex=0}if(m.divergence){$('epochs40').value=m.divergence.epochs;pairKey40='';attempt40=-1}if(m.range){$('count39').value=m.range.choice;event39=epoch39=-1}if(m.planet){$('note38').value='';$('notes38').replaceChildren();from38=0;to38=cell38=entry38=-1}if(m.strata){index37=eventIndex37=site37=layer37=-1;life37=false}if(m.archive){index36=-1;phase36=1}if(m.crisis){site35=0;tripId35=0};if(m.mosaic){index34=-1;variety34=0}if(m.herd){pen33=null;specimen33=0}if(m.niche){pick32=null;cell32=null}if(m.guild){event31=person31=0}if(m.clans){index30=-1;person30=0}if(m.society){home29=0;index29=-1}if(m.collective){denId28=0;huntIndex28=-1;tab28=null}if(m.radio)eventIndex27=null;if(m.onto){mode24='age';at24=null}chosen22=null;paternal23=compare23=false;$('sp22').replaceChildren()}
 bioMessage('Modifica la bozza e premi Applica per aggiornare il mondo.')
 renderDraft()
}
function appendDraft(clone=false){
 const d=draft21,j=d.catalog.length
 let name='Silvano'
 if(j>2||d.catalog.some(s=>s.name===name))name='Specie '+(j+1)
 while(d.catalog.some(s=>s.name===name))name+='a'
 d.catalog.push({name,k:clone?d.catalog[pick21].k:0})
 d.bodies.push(copy(clone?d.bodies[pick21]:newAnimal21))
 for(const [k,row] of d.links.entries())row.push(clone?row[4+pick21]:k===1?70:0)
 d.links.push(clone?d.links[pick21].slice():[45,85,100,35,...Array(j+1).fill(0)])
 pick21=j;observed21=false;renderDraft()
 bioMessage('Nuova specie in bozza. Puoi cambiare anche i suoi predatori nella colonna dedicata.')
}
function webTotals(w,last){
 const totals={}
 for(const day of w.bio.history.slice(-last))for(const [key,value] of Object.entries(day))totals[key]=(totals[key]||0)+value.energy
 return totals
}
function showNetwork(){
 if(!draft21)return
 const d=draft21,table=$('network21'),totals=observed21?webTotals(m,10):null
 table.replaceChildren()
 const head=table.insertRow()
 for(const name of ['Mangia →',...sources21,...d.catalog.map(s=>s.name)]){
  const cell=document.createElement('th');cell.textContent=name;head.append(cell)
 }
 d.links.forEach((row,i)=>{
  const tr=table.insertRow(),th=document.createElement('th')
  th.textContent=d.catalog[i].name;th.className=i===pick21?'current21':'';tr.append(th)
  row.forEach((n,j)=>{
   const td=tr.insertCell()
   if(totals){
    const value=totals[i+'/'+j]||0
    td.textContent=value?value.toFixed(1):'—'
    td.style.background=value?'#285849':'#102123';td.style.padding='9px'
   }else{
    const input=document.createElement('input')
    input.type='number';input.min=0;input.max=100;input.value=n
    input.setAttribute('aria-label',th.textContent+' mangia '+head.cells[j+1].textContent)
    const paint=()=>td.style.background=input.value&&Number.isInteger(+input.value)&&+input.value>=0&&+input.value<=100?(+input.value?'hsl(160 40% '+(18+.16*input.value)+'%)':'#102123'):'#812f36'
    input.oninput=()=>{row[j]=input.value===''?NaN:+input.value;paint()}
    td.append(input);paint()
   }
  })
 })
 $('links21').className=observed21?'':'on';$('meals21').className=observed21?'on':''
 $('help21').textContent=observed21?'Energia potenziale consumata nella prova negli ultimi dieci giorni. Il trattino indica zero.':'Ogni riga è un consumatore. Imposta da 0 (escluso) a 100 (preferenza massima). La diagonale fra specie consente il cannibalismo.'
}
function renderDraft(){
 const d=draft21,v=d.bodies[pick21],s=d.catalog[pick21],chosen=$('species21')
 chosen.replaceChildren(...d.catalog.map((c,j)=>new Option(c.name+(j>=baseCount21?' *':''),j)))
 chosen.value=pick21
 $('name21').value=s.name;$('class21').value=s.k
 $('name21').disabled=$('class21').disabled=pick21<baseCount21
 for(const key in parts21)$('part'+key).value=v[key]
 for(const key in vital21)if($('part'+key))$('part'+key).value=v[key]
 for(const key of ['pigment','accent'])Array.from($('tone'+key).querySelectorAll('button')).forEach((el,j)=>el.className=v[key]===j?'on':'')
 showNetwork()
}
function add21Inputs(){
 for(const [key,[label,...values]] of Object.entries(parts21)){
  const l=document.createElement('label'),s=document.createElement('select')
  s.id='part'+key;values.forEach((name,j)=>s.add(new Option(name,j)))
  s.onchange=()=>draft21.bodies[pick21][key]=+s.value
  l.append(label,s);$('parts21').append(l)
 }
 for(const [key,[label,min,max]] of Object.entries(vital21)){
  const l=document.createElement('label')
  if(['pigment','accent'].includes(key)){
   const box=document.createElement('div'),text=document.createElement('span')
   box.id='tone'+key;text.textContent=label;box.append(text)
   ramps.forEach((r,j)=>{
    const b=document.createElement('button');b.style.background='#'+r.split(' ')[4]
    b.title=label+' '+(j+1);b.onclick=()=>{draft21.bodies[pick21][key]=j;renderDraft()};box.append(b)
   })
   $('swatches21').append(box);continue
  }
  const input=document.createElement('input')
  input.type='number';input.min=min;input.max=max;input.id='part'+key
  input.oninput=()=>draft21.bodies[pick21][key]=input.value===''?NaN:+input.value
  l.append(label,input);$('vitals21').append(l)
 }
}
function refreshStudio(){
 if(!m.bio||!draft21)return
 if(baseCount21!==m.eco.catalog.length){syncDraft();bioMessage('Catalogo aggiornato dal calendario.')}
 const i=focus>=0?focus:ridgeIndex()
 $('point21').textContent='X '+i%W+' · Y '+Math.floor(i/W)
 $('live21').textContent=m.eco.catalog.length+' SPECIE REGISTRATE · '+m.animals.length+' ANIMALI'
 if(observed21)showNetwork()
}
function tickPreview(){
 if(!m.bio||!draft21||$('work21').hidden)return
 const v=draft21.bodies[pick21]
 if(validBlueprint(v)){
  organismPreview($('preview21'),v,frame,walk21)
  $('cost21').textContent='COSTO BASE '+bioCost(v).toFixed(2)+' / GIORNO'
 }else $('cost21').textContent='VERIFICA I PARAMETRI'
}
function applyDraft(release){
 pause()
 try{
  checkWeb(m,draft21)
  const v=draft21.bodies[pick21],s=draft21.catalog[pick21],i=focus>=0?focus:ridgeIndex()
  const p={type:'release',day:m.t+1,target:pick21,k:s.k,name:s.name,value:+$('count21').value,x:i%W,y:i/W|0,area:'disk',rx:$('range21').value===''?-1:+$('range21').value,ry:0,habitat:'all',low:0,high:6000,minAge:0,maxAge:300,seed:73,coverage:100,duration:1,repeat:1,interval:1,shape:v.shape,diet:v.diet,gene:v.gene}
  if(release){
   queueEvent({scale:m.scale,t:m.t,eco:{catalog:draft21.catalog,plan:m.eco.plan.slice()}},p)
   if(!eventArea(m,p))throw Error('Scegli un’area con terreno disponibile.')
  }
  if(!control&&$('paired21').checked){start=copy(m);control=copy(m)}
  commitWeb(m,draft21)
  if(release){queueEvent(m,p);watchEvent=m.eco.plan.length-1}
  baseCount21=m.eco.catalog.length
  renderDraft();refresh()
  bioMessage('Catalogo applicato.'+(release?' '+s.name+' · fino a '+p.value+' fondatori al giorno '+p.day+'. Avanza di un giorno.':''))
 }catch(err){bioMessage(err.message)}
}
add21Inputs()
$('species21').onchange=e=>{pick21=+e.target.value;renderDraft()}
$('name21').oninput=e=>{const s=draft21.catalog[pick21];s.name=e.target.value.trim();$('species21').selectedOptions[0].textContent=s.name+' *';showNetwork()}
$('class21').onchange=e=>draft21.catalog[pick21].k=+e.target.value
$('gait21').onclick=()=>{walk21=!walk21;$('gait21').textContent=walk21?'Fermo':'Cammina'}
$('new21').onclick=()=>appendDraft()
$('clone21').onclick=()=>appendDraft(true)
$('random21').onclick=()=>{
 const v=draft21.bodies[pick21]
 for(const [key,values] of Object.entries(parts21))v[key]=Math.floor(Math.random()*(values.length-1))
 v.pigment=Math.floor(Math.random()*16);v.accent=Math.floor(Math.random()*16);renderDraft()
}
$('form21').onclick=()=>{$('anatomy21').hidden=false;$('vitals21').hidden=true;$('form21').className='on';$('life21').className=''}
$('life21').onclick=()=>{$('anatomy21').hidden=true;$('vitals21').hidden=false;$('form21').className='';$('life21').className='on'}
$('undo21').onclick=syncDraft
$('apply21').onclick=()=>applyDraft(false)
$('release21').onclick=()=>applyDraft(true)
$('step21').onclick=()=>{pause();day();const h=m.eco.journal.findLast(r=>r.day===m.t&&m.eco.plan[r.idx].type==='release');if(h)bioMessage(m.eco.catalog[h.sp].name+' · '+h.affected+' inseriti al giorno '+m.t)}
$('ten21').onclick=()=>fastForward(10)
$('links21').onclick=()=>{observed21=false;showNetwork()}
$('meals21').onclick=()=>{observed21=true;showNetwork()}
$('open21').onclick=()=>{$('work21').hidden=!$('work21').hidden}
$('show21').onclick=()=>{$('work21').hidden=true;$('scene').scrollIntoView({block:'center'})}
$('find21').onclick=()=>{
 const a=m.animals.find(a=>a.sp===pick21)
 if(!a)return bioMessage('Nessun esemplare vivo. Applica e libera, poi avanza di un giorno.')
 tracked=a.id;focus=a.i;centerOn(a.i);$('views').firstElementChild.click();refresh();$('show21').click()
}
$('csv21').onclick=()=>{
 const rows=['ramo,giorno,consumatore,risorsa,quantita,energiaPotenziale']
 for(const w of [m,control])if(w?.bio)w.bio.history.forEach((h,t)=>{
  for(const [pair,v] of Object.entries(h)){
   const [i,j]=pair.split('/').map(Number)
   rows.push([w===m?'prova':'controllo',t+1,w.eco.catalog[i].name,sources21[j]??w.eco.catalog[j-4].name,v.amount,v.energy].join(','))
  }
 })
 file('flussi-'+m.seed+'.csv',rows.join('\n'),'text/csv')
}
$('export21').onclick=()=>{
 try{checkWeb(m,draft21);file('catalogo-'+m.seed+'.json',JSON.stringify({format:'ecotono21',...draft21},null,2),'application/json')}catch(err){bioMessage(err.message)}
}
$('import21').onchange=async e=>{
 try{
  const w=m,d=JSON.parse(await e.target.files[0].text())
  if(w!==m||d.format!=='ecotono21')throw Error('Formato catalogo non valido.')
  checkWeb(m,d);draft21=d;pick21=d.catalog.length-1;renderDraft();bioMessage('Catalogo caricato in bozza. Premi Applica per confermare.')
 }catch(err){bioMessage(err.message)}finally{e.target.value=''}
}
$('bioDemo21').onclick=()=>launchReserve(clip(Math.trunc(+$('seed').value),0,4294967295),$('map').selectedIndex,10,'bioRidge')
if(document.body.dataset.demo==='editor'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,10,'bioRidge');appendDraft()
}

let chosen22=null,plates22=[],paternal23=false,pose23=null,compare23=false
function animate22(){
 for(const [id,v] of plates22)portrait23($(id),v,pose23??frame)
}
function lookup22(id){
 const a=m.book[id]
 if(!a){$('info22').textContent='Individuo assente dal registro.';return}
 $('sp22').value=a.sp;inspect22(id)
}
$('look22').onclick=()=>lookup22(+$('id22').value)
$('id22').onkeydown=e=>{if(e.key==='Enter')$('look22').click()}
function inspect22(id){if(m.onto)at24=null;chosen22=id;refresh22()}
function refresh22(){
 const sp=$('sp22'),sel=$('pick22'),g=m.morph
 while(sp.length<m.eco.catalog.length)sp.add(new Option(m.eco.catalog[sp.length].name,sp.length))
 $('rate22').value=g.rate;$('mode22').selectedIndex=+g.neutral
 const j=+sp.value,records=Object.values(m.book).filter(r=>r.sp===j),live=records.filter(r=>r.end==null)
 $('gallery47').hidden=!m.guide
 if(m.guide)show47()
 $('academy46').hidden=!m.guide
 $('field45').hidden=!m.guide
 $('guide44').hidden=$('open44').hidden=!m.guide
 $('catalog43').hidden=!m.tree
 if(m.tree)catalog43View()
 $('lab43').hidden=!m.herb
 if(m.herb)show43()
 $('lab42').hidden=!m.tree
 if(m.tree)show42()
 $('lab41').hidden=!m.museum
 if(m.museum)show41()
 $('lab40').hidden=!m.divergence
 if(m.divergence)show40()
 $('lab39').hidden=!m.range
 if(m.range)show39()
 $('lab38').hidden=!m.planet
 if(m.planet)show38()
 $('lab37').hidden=!m.strata||!records.length
 $('lab36').hidden=!m.archive||!records.length
 $('lab35').hidden=!m.crisis||!records.length
 $('lab34').hidden=!m.mosaic||!records.length
 $('lab33').hidden=!m.herd||!records.length
 $('lab32').hidden=!m.niche||!records.length
 $('lab31').hidden=!m.guild||!records.length
 $('lab30').hidden=!m.clans||!records.length
 $('lab29').hidden=!m.society||!records.length
 $('lab28').hidden=!m.collective||!records.length
 $('lab27').hidden=!m.radio||!records.length
 $('lab26').hidden=!m.culture||!records.length
 $('eth25').hidden=!m.beh||!records.length
 $('life24').hidden=!m.onto||!records.length
 $('dev23').hidden=!m.dev;$('panel23').hidden=!m.dev||!records.length;$('help22').hidden=!!m.dev
 const mutants=records.filter(r=>r.locus!=null).reverse()
 const candidates=m.dev?records.filter(a=>a.parent).reverse():mutants
 if(m.dev){
  $('cross23').value=g.cross
  const females=live.filter(a=>a.sex==='F').length
  $('population23').textContent=females+' ♀ · '+(live.length-females)+' ♂ · '+candidates.length+' NATI'
 }
 const list=candidates.filter(r=>r.end==null).concat(candidates.filter(r=>r.end!=null))
 const r=records.find(a=>a.id===chosen22)??list[0]??live[0]??records[0]
 $('stats22').textContent=live.length+' VIVI · '+new Set(live.map(a=>a.dna)).size+(m.dev?' FORME · ':' GENOMI · ')+mutants.length+' MUTAZIONI'
 sel.replaceChildren();$('line22').replaceChildren();$('genes22').replaceChildren()
 for(const id of ['prev22','more22','follow22'])$(id).disabled=true
 if(!r){
  plates22=[]
  for(const id of ['adult22','young22'])$(id).getContext('2d').clearRect(0,0,176,112)
  for(const id of ['labelA22','labelB22','codeA22','codeB22','info22'])$(id).textContent=''
  $('delta22').textContent='Libera i fondatori dall’editor per avviare questa linea.'
  return
 }
 const before=m.dev&&compare23&&r.before
 const p=before?{...r,dna:r.before}:m.book[m.dev&&paternal23?r.father:r.parent]??r
 if(!m.dev?r.locus==null:!r.parent)list.unshift(r)
 const offset=Math.max(0,list.indexOf(r)-50)
 for(const a of list.slice(offset,offset+100))sel.add(new Option('#'+a.id+' · '+(a.locus==null?(a.parent?'Incrocio':'Origine'):loci22[keys22[a.locus]]?.[0]??reg23[a.locus-12])+(a.end==null?'':' †'),a.id))
 sel.value=r.id
 for(const [id,d] of [['prev22',-1],['more22',1]]){
  $(id).disabled=list.length<2
  $(id).onclick=()=>inspect22(list[(list.indexOf(r)+d+list.length)%list.length].id)
 }
 $('follow22').disabled=r.end!=null
 $('follow22').onclick=()=>{
  const a=m.animals.find(a=>a.id===r.id)
  if(a){pause();tracked=a.id;focus=a.i;centerOn(a.i);$('views').firstElementChild.click();refresh();$('show21').click()}
 }
 const portrait=a=>({...phenotype(m,a,true,a.dna),shape:a.shape*100,diet:a.diet*100})
 plates22=[['adult22',portrait(p)],['young22',portrait(r)]]
 if(!m.onto)animate22()
 for(const [key,a,label] of [['A',p,before?'RICOSTRUZIONE':p===r?'FONDATORE':m.dev?(paternal23?'PADRE':'MADRE'):'GENITORE'],['B',r,before?'OSSERVATO':p===r?'ORIGINE':r.sex==='F'?'FIGLIA':'FIGLIO']]){
  $('label'+key+'22').textContent=label+' #'+a.id+(m.dev?(a.sex==='F'?' ♀':' ♂'):'')+' · GEN '+a.gen
  const code=$('code'+key+'22');code.replaceChildren()
  for(const [i,c] of [...a.dna].entries()){
   const el=document.createElement(r.dna[i]===p.dna[i]?'span':'mark')
   el.textContent=c;code.append(el)
  }
 }
 keys22.forEach((k,i)=>{
  const v=loci22[k],value=a=>v[1+parseInt(a.dna[i],16)],row=document.createElement('div')
  const share=live.length?100*live.filter(a=>a.dna[i]===r.dna[i]).length/live.length:0
  const pct=share>0&&share<.1?'<0,1':share<100&&share>99.9?'>99,9':share.toLocaleString('it-IT',{maximumFractionDigits:1})
  row.style.background='linear-gradient(90deg,#30564b '+share+'%,#152c30 '+share+'%)'
  for(const t of [v[0],value(r),live.length?pct+'%':'—']){
   const span=document.createElement('span');span.textContent=t;row.append(span)
  }
  if(m.dev?r.dna[i]!==p.dna[i]:r.locus===i){
   row.className='diff22'
   $('delta22').textContent=v[0]+' · '+value(p)+' → '+value(r)
  }
  $('genes22').append(row)
 })
 if(r.locus==null)$('delta22').textContent=r.parent?'Copia del genitore':'Avanza per osservare la prima mutazione'
 if(m.dev)show23(r,p)
 if(m.onto)show24(r)
 if(m.beh)show25(r,records)
 if(m.culture)show26(r,live)
 if(m.radio)show27(r,live)
 if(m.strata)show37()
 if(m.archive)show36()
 if(m.crisis)show35()
 if(m.mosaic)show34()
 if(m.herd)show33()
 if(m.niche)show32()
 if(m.guild)show31(r)
 if(m.clans)show30(r)
 if(m.society)show29(r)
 if(m.collective)show28(r)
 const kids=records.filter(a=>a.parent===r.id||a.father===r.id)
 function link(a,label){
  const btn=document.createElement('button');btn.textContent=label+' #'+a.id;btn.onclick=()=>inspect22(a.id);$('line22').append(btn)
 }
 if(m.dev&&r.parent){link(m.book[r.parent],'Madre');link(m.book[r.father],'Padre')}
 else if(p!==r){link(m.book[r.root],'Radice');if(p.id!==r.root)link(p,'Genitore')}
 for(const a of kids)link(a,'Figlio')
 if(chosen22!=null){const b=document.createElement('button');b.textContent=m.dev?'Ultimo nato vivo':'Ultima mutazione viva';b.onclick=()=>inspect22(null);$('line22').append(b)}
 $('info22').textContent='Giorno '+r.day+' · '+(r.end==null?'vivo':'morto al giorno '+r.end+' per '+r.cause)+' · '+kids.length+' figli diretti · '+live.filter(a=>a.dna===r.dna).length+(m.dev?' vivi con la stessa forma · ':' vivi con lo stesso genoma · ')+(g.neutral?'Effetti anatomici del fondatore':'Costo base '+bioCost(phenotype(m,r)).toFixed(3)+' al giorno')
}
$('pick22').onchange=e=>inspect22(+e.target.value)
$('sp22').onchange=()=>inspect22(null)
$('next22').onclick=()=>fastForward(10)
$('month22').onclick=()=>fastForward(30)
$('rate22').onchange=$('mode22').onchange=()=>{
 pause();tune22(m,+$('rate22').value,!!$('mode22').selectedIndex,m.dev?+$('cross23').value:undefined);refresh22()
}
$('csv22').onclick=()=>{
 const rows=['ramo,seme,specie,id,radice,genitore,generazione,ingresso,fine,causa,dna,locus,figli,'+keys22.join(',')+(m.dev?',padre,sesso,materno,paterno,origineM,origineP,latoMutazione,prima':'')]
 for(const w of [m,control])if(w?.morph){
  const kids={}
  for(const a of Object.values(w.book))for(const id of [a.parent,a.father])if(id)kids[id]=(kids[id]||0)+1
  for(const a of Object.values(w.book))rows.push([w===m?'prova':'controllo',w.seed,w.eco.catalog[a.sp].name,a.id,a.root,a.parent,a.gen,a.day,a.end,a.cause,a.dna,keys22[a.locus]??reg23[a.locus-12],kids[a.id]||0,...[...a.dna].map(c=>parseInt(c,16)),...(w.dev?[a.father,a.sex,...a.pair,...(a.origin||['','']),a.side,a.before]:[])].join(','))
 }
 file('genomi-'+m.seed+'-'+m.t+'.csv',rows.join('\n'),'text/csv')
}
if(document.body.dataset.demo==='genome'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,10,'morphRidge')
}
$('cross23').onchange=$('rate22').onchange
$('mother23').onclick=()=>{if(m.onto)mode24='family';compare23=paternal23=false;refresh22()}
$('father23').onclick=()=>{if(m.onto)mode24='family';compare23=false;paternal23=true;refresh22()}
$('before23').onclick=()=>{if(m.onto)mode24='family';compare23=true;refresh22()}
$('freeze23').onclick=()=>{pose23=pose23==null?frame:null;$('freeze23').textContent=pose23==null?'Ferma posa':'Anima'}
function show23(r,p){
 $('mother23').disabled=$('father23').disabled=!r.parent
 const before=compare23&&r.before
 $('before23').disabled=!r.before;$('before23').className=before?'on':''
 $('mother23').className=paternal23||before?'':'on';$('father23').className=paternal23&&!before?'on':''
 const name=i=>loci22[keys22[i]]?.[0]??reg23[i-12]
 const changes=keys22.flatMap((k,i)=>r.dna[i]!==p.dna[i]?[name(i)]:[])
 $('delta22').textContent=!r.parent?'Fondatore · avanza per osservare la discendenza':changes.length?'Differenze · '+changes.join(', '):before?'Nessun cambiamento visibile':'Stessa forma del genitore osservato'
 const cuts=(r.origin||[]).reduce((n,s)=>n+[...s].filter((c,i)=>i%5&&c!==s[i-1]).length,0)
 $('summary23').textContent=!r.parent?'Tre coppie di cromosomi':cuts+' crossing-over · '+(r.locus==null?'nessuna mutazione':name(r.locus)+(r.before===r.dna?' · mutazione nascosta':' · mutazione espressa'))
 const box=$('pair23')
 box.replaceChildren()
 function describe(i){
  const u=parseInt(r.pair[0][i],16),v=parseInt(r.pair[1][i],16),d=loci22[keys22[i]]
  const effect=['arti, torace e mole','sviluppo del dorso','manto e colore'][i-12]
  const expression=d?d[parseInt(r.dna[i],16)+1]:['riduzione','standard','attivazione'][u===v?u:1]
  $('reg23').textContent=name(i)+' · '+(d?d[u+1]+' / '+d[v+1]:u+' / '+v)+' → '+expression+' · '+(i<9?'dominanza del codice minore':i<12?'media prima della regolazione':effect)
 }
 for(let k=0;k<3;k++){
  const group=document.createElement('div')
  for(let side=0;side<2;side++)for(let i=k*5;i<k*5+5;i++){
   const btn=document.createElement('button')
   btn.textContent=r.pair[side][i].toUpperCase()
   btn.title=name(i)+' · '+(r.parent?(side?'Padre':'Madre'):'Omologo '+(side+1))
   if(+(r.origin?.[side][i]??side))btn.className='alt23'
   if(r.side===side&&r.locus===i)btn.classList.add('gold23')
   btn.onclick=()=>describe(i);group.append(btn)
  }
  box.append(group)
 }
 describe(r.locus??12)
}
if(document.body.dataset.demo==='development'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,10,'devRidge')
}

let mode24='age',at24=null,inside24=false
$('inside24').onclick=()=>{
 inside24=!inside24
 $('inside24').setAttribute('aria-pressed',String(inside24))
 $('inside24').className=inside24?'on':''
 refresh22()
}
function phase24(o){
 return o.late>0?'Senescenza':o.g>=1?'Adulto':o.g>=.6?'Pubertà':o.g>=.2?'Giovane':'Neonato'
}
function source24(r,age){
 return age<r.entry?'Stima iniziale':age>r.age?'Proiezione':'Registrato'
}
function show24(r){
 const draw=(age,sex)=>({...phenotype(m,r,true,r.dna,age,sex),shape:r.shape*100,diet:r.diet*100})
 const age=mode24==='family'?r.age:Math.min(r.life,at24??r.age)
 const v=draw(age),o=v.onto
 $('slider24').max=r.life;$('slider24').value=age
 $('stage24').textContent='Ontogenesi · #'+r.id+' · '+r.age+' g'+(r.end==null?'':' †')
 $('status24').textContent=source24(r,age)+' · '+phase24(o)+' · '+age+' g · Massa '+v.mass
 $('age24').className=mode24==='age'?'on':''
 $('sex24').className=mode24==='sex'?'on':''
 const strip=$('strip24');strip.replaceChildren()
 const mature=r.progress>=10*r.mat?Math.min(r.entry,r.mat)+r.steps.length:r.age+Math.ceil((10*r.mat-r.progress)/10)
 const ages=[0,Math.round(mature*.32),Math.round(mature*.75),mature,r.life].map(n=>Math.min(n,r.life))
 function choose(t,mode=mode24){
  pause();chosen22=r.id;at24=t;mode24=mode==='family'?'age':mode;refresh22()
 }
 for(const t of ages){
  const btn=document.createElement('button'),c=document.createElement('canvas'),s=draw(t)
  btn.className=t===age?'on':''
  btn.title=source24(r,t)+' · '+phase24(s.onto)
  portrait23(c,s,15)
  btn.append(c,phase24(s.onto)+' · '+t+' g'+(source24(r,t)==='Registrato'?'':' *'))
  btn.onclick=()=>choose(t);strip.append(btn)
 }
 $('slider24').oninput=e=>choose(+e.target.value)
 $('age24').onclick=()=>choose(age,'age')
 $('sex24').onclick=()=>choose(age,'sex')
 $('now24').onclick=()=>choose(null)
 const bars=$('organs24');bars.replaceChildren()
 for(const [name,value] of [['Crescita',o.g],['Vista',(.4+.6*o.eyes)*(1-.28*o.late)],['Mandibola',o.jaw],['Arti',o.limb],['Difese',o.shield]]){
  const el=document.createElement('span'),n=Math.round(100*value)
  el.textContent=name+' '+n+'%';el.style.background='linear-gradient(90deg,#30564b '+n+'%,#152c30 '+n+'%)'
  bars.append(el)
 }
 if(mode24!=='family'){
  const sex=mode24==='sex'
  plates22=[['adult22',sex?draw(age,'F'):draw(0)],['young22',sex?draw(age,'M'):v]]
  $('labelA22').textContent=sex?'FEMMINA · '+age+' g':'NASCITA · '+source24(r,0)
  $('labelB22').textContent=sex?'MASCHIO · '+age+' g':phase24(o).toUpperCase()+' · '+age+' g'
  for(const key of ['A','B'])$('code'+key+'22').textContent=r.dna
  $('delta22').textContent=sex?'Stesso genoma · massa ♀ '+plates22[0][1].mass+' / ♂ '+plates22[1][1].mass:'Sviluppo individuale · '+(o.g>=1?'maturità raggiunta':'immaturità')
  for(const id of ['mother23','father23','before23'])$(id).className=''
  for(const row of $('genes22').children)row.className=''
 }
 $('inner24').hidden=!inside24
 $('inner24').replaceChildren()
 for(const [name,value,color] of [['Cuore',o.heart,'#eb6972'],['Polmoni',o.lungs,'#39a9ae'],['Stomaco',o.stomach,'#fbd46c']]){
  const el=document.createElement('span')
  el.textContent=name+' '+Math.round(value*100)+'%'
  el.style.borderColor=color
  $('inner24').append(el)
 }
 for(const [,s] of plates22)s.cutaway=inside24
 animate22()
 $('csv24').onclick=()=>{
  const rows=['id,eta,fonte,fase,sesso,massa,crescita,mandibola,arti,difese,percezione,mobilita,cuore,polmoni,stomaco']
  for(let i=0;i<=Math.max(r.life,r.age);i++){
   const s=draw(i),z=s.onto
   rows.push([r.id,i,source24(r,i),phase24(z),r.sex,s.mass,z.g,z.jaw,z.limb,z.shield,s.sight,s.pace,z.heart,z.lungs,z.stomach].join(','))
  }
  file('crescita-'+r.id+'.csv',rows.join('\n'),'text/csv')
 }
}
if(document.body.dataset.demo==='onto'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,10,'ontoRidge')
}

let animate25=()=>{}
function plot25(){
 const j=$('mean25').selectedIndex,c=$('chart25'),ctx=c.getContext('2d')
 c.width=Math.max(270,c.clientWidth)
 const series=[m,control].filter(w=>w?.beh).map(w=>[w.beh.initial[j],...w.beh.history.map(d=>d.n?d.means[j]:null)])
 let lo=100,hi=0
 for(const line of series)for(const y of line)if(y!==null){lo=Math.min(lo,y*100);hi=Math.max(hi,y*100)}
 lo=Math.max(0,Math.floor(lo)-1);hi=Math.min(100,Math.ceil(hi)+1)
 const fmt=n=>n==null?'—':(100*n).toFixed(2)
 $('range25').textContent='G0–'+m.t+' · '+fmt(series[0][0])+' → '+fmt(series[0].at(-1))+(series[1]?' · Controllo '+fmt(series[1].at(-1)):'')
 ctx.fillStyle='#0c1a20';ctx.fillRect(0,0,c.width,84)
 ctx.font='12px monospace'
 for(const [value,y] of [[hi,10],[lo,74]]){
  ctx.fillStyle='#aacbb7';ctx.fillText(value,4,y+4);ctx.fillStyle='#27403d';ctx.fillRect(32,y,c.width-36,1)
 }
 series.forEach((line,i)=>{
  ctx.strokeStyle=ctx.fillStyle=i?'#76d4dd':'#ffd47c';ctx.lineWidth=2;ctx.setLineDash(i?[4,4]:[])
  ctx.beginPath()
  let gap=true
  line.forEach((val,t)=>{
   if(val==null){gap=true;return}
   const x=33+(c.width-39)*t/(m.t||1),y=74-64*(val*100-lo)/(hi-lo)
   if(gap)ctx.moveTo(x,y);else ctx.lineTo(x,y)
   if(t===line.length-1||gap)ctx.fillRect(x-2,y-2,4,4)
   gap=false
  })
  ctx.stroke()
 })
}
$('mean25').onchange=plot25
function show25(r,records){
 plot25()
 const h=r.mind,g=m.morph
 for(const k of ['learn','court','care','group']){
  const input=$(k+'25');input.checked=g.rules[k]
  input.onchange=()=>{
   pause();tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[k]:input.checked});refresh22()
  }
 }
 $('subject25').textContent=m.eco.catalog[r.sp].name+' #'+r.id+' · '+(r.sex==='F'?'♀':'♂')+' · '+(r.end==null?r.age+' g':'† G'+r.end)
 $('pin25').textContent=chosen22===r.id?'Ultimo nato':'Fissa individuo'
 $('pin25').onclick=()=>inspect22(chosen22===r.id?null:r.id)
 $('map25').disabled=r.end!=null;$('map25').onclick=()=>{chosen22=r.id;$('follow22').click()}
 animate25=habitat25(m,r);animate25(frame)
 const traits=$('traits25'),events=$('events25'),mem=$('memory25')
 traits.replaceChildren();events.replaceChildren();mem.replaceChildren()
 function bar(box,name,value,pct){
  const row=document.createElement('div')
  row.style.background='linear-gradient(90deg,#30564b '+pct+'%,#192f33 '+pct+'%)'
  for(const t of [name,value]){const e=document.createElement('span');e.textContent=t;row.append(e)}
  box.append(row)
 }
 instincts25.forEach((name,i)=>bar(traits,name,h.pair[0][i]+' / '+h.pair[1][i]+' → '+Math.round(100*h.traits[i]),100*h.traits[i]))
 for(const [i,name] of ['Prato','Bosco'].entries())bar(mem,name+' · '+h.visits[i]+' g',h.quality[i].toFixed(2),50+45*clip(h.quality[i],-1,1))
 if(!h.events.length)events.textContent='Nessuna parata o cura registrata. Avanza di 10 giorni per osservare la popolazione.'
 for(const [day,what,id] of h.events){
  const btn=document.createElement('button')
  btn.textContent='G'+day+' · '+what+' #'+id;btn.onclick=()=>lookup22(id);events.append(btn)
 }
 function find(key){
  let candidate
  for(const a of records){
   if(a.end!=null)continue
   const e=a.mind.events.find(z=>key.test(z[1]))
   if(e&&(!candidate||e[0]>candidate.day))candidate={day:e[0],id:a.id}
  }
  return candidate
 }
 for(const [btn,re] of [['lover25',/Parata/],['family25',/Nutre/]]){
  const hit=find(re);$(btn).disabled=!hit;$(btn).onclick=()=>lookup22(hit.id)
 }
 $('social25').textContent='Giorni in compagnia '+h.social+' / '+h.days+' · Parate accolte '+h.pairs+' / '+h.offers+' · Energia ceduta '+h.given.toFixed(2)+' · Ricevuta '+h.received.toFixed(2)
 const summary=w=>{
  const d=w.beh.history.at(-1)
  return d?'G'+w.t+' · '+d.grouped+' individui in '+d.clusters+' gruppi · Max '+d.largest+' · Parate accolte '+d.pairs+' / '+d.offers+' · '+d.gifts+' pasti ai piccoli · '+d.births+' nati':'Avanza per iniziare il censimento sociale.'
 }
 $('pop25').textContent=summary(m)
 $('compare25').textContent=control?.beh?'Controllo · '+summary(control):''
}
$('fork25').onclick=()=>$('fork').click()
$('one25').onclick=()=>{pause();day()}
$('log25').onclick=()=>{
 const rows=['ramo,seme,giorno,vivi,nati,parate,accettate,pasti,energia,contatti,gruppi,inGruppo,massimo,'+instincts25.join(',')]
 for(const w of [m,control])if(w?.beh)w.beh.history.forEach((d,i)=>rows.push([w===m?'prova':'controllo',w.seed,i+1,d.n,d.births,d.offers,d.pairs,d.gifts,d.energy,d.contacts,d.clusters,d.grouped,d.largest,...d.means].join(',')))
 file('etologia-'+m.seed+'-'+m.t+'.csv',rows.join('\n'),'text/csv')
}
if(document.body.dataset.demo==='behavior'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,10,'behRidge')
}

const colors26=['#ffd47c','#57d9c8','#d997ff','#8d9f9e']
function zones26(w,sp){
 const data=Object.entries(w.culture.history.at(-1).rows).filter(([k])=>k.startsWith(sp+'/')).map(([k,row])=>({...row,z:+k.split('/')[1],n:row.counts.reduce((a,b)=>a+b)}))
 return data.sort((a,b)=>a.z-b.z)
}
function map26(c,live,r,go){
 const el=$('geo26'),ctx=el.getContext('2d')
 el.width=W*2;el.height=H*2
 const img=ctx.createImageData(el.width,el.height),buf=new Uint32Array(img.data.buffer)
 function tile(i,color){
  const k=2*(i%W)+4*W*Math.floor(i/W)
  buf[k]=buf[k+1]=buf[k+2*W]=buf[k+2*W+1]=palette[color]
 }
 const pos=a=>a.mind.path.at(-1),here=c.zone[pos(r)]
 m.cells.forEach((v,i)=>tile(i,v.sea?24+hash(i)%2:v.water?27:v.rim?89:c.zone[i]===here?(v.tree?10:12):(v.tree?33:34)))
 for(const a of live)tile(pos(a),[54,30,77,92][c.nodes[a.school.node]?.way??3])
 ctx.putImageData(img,0,0)
 ctx.strokeStyle='#fff';ctx.lineWidth=2;ctx.strokeRect(2*(pos(r)%W)-5,2*Math.floor(pos(r)/W)-5,12,12)
 el.onclick=e=>{
  const x=Math.floor(e.offsetX*W/el.clientWidth),y=Math.floor(e.offsetY*H/el.clientHeight)
  go(c.zone[x+y*W])
 }
}
function show26(r,live){
 const c=m.culture,h=c.history.at(-1),rows=zones26(m,r.sp),z=c.zone[r.mind.path.at(-1)],s=r.school
 const local=live.filter(a=>c.zone[a.mind.path.at(-1)]===z).sort((a,b)=>b.school.rank-a.school.rank)
 const head=local[0],node=c.nodes[s.node],g=m.morph
 for(const key of ['imitate','hierarchy','bridge']){
  const input=$(key+'26');input.checked=g.rules[key]
  input.onchange=()=>{pause();tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[key]:input.checked});refresh22()}
 }
 function go(zone){
  const row=rows.find(a=>a.z===zone)
  if(row){pause();lookup22(row.leader)}
 }
 $('bridge26').disabled=!g.rules.imitate
 const tag=n=>'T'+(n+1)
 $('head26').textContent=m.eco.catalog[r.sp].name+' · '+rows.length+' TERRITORI ABITATI'
 map26(c,live,r,go)
 $('legend26').replaceChildren()
 ways26.forEach((name,i)=>{
  const e=document.createElement('span');e.textContent='■ '+name;e.style.color=colors26[i];$('legend26').append(e)
 })
 const zoneList=$('zones26')
 zoneList.replaceChildren()
 for(const row of rows){
  const btn=document.createElement('button'),bar=document.createElement('i')
  btn.onclick=()=>go(row.z);btn.className=row.z===z?'selected26':''
  btn.title=row.counts.map((v,i)=>ways26[i]+' '+v).join(' · ')
  row.counts.forEach((v,i)=>{
   const part=document.createElement('span')
   part.style.background=colors26[i];part.style.width=100*v/row.n+'%';bar.append(part)
  })
  btn.append(tag(row.z),bar,String(row.n));zoneList.append(btn)
 }
 const fmt=xs=>{const d=distance26(xs);return d==null?'campione insufficiente':(100*d).toFixed(1)+'%'}
 $('dist26').textContent='Distanza media · '+fmt(rows)+(control?.culture?' · Controllo '+fmt(zones26(control,r.sp)):'')
 $('who26').textContent=tag(z)+' · #'+r.id+' · '+ways26[node?.way??3]
 $('rank26').textContent=(r.end==null?'Posizione '+(local.indexOf(r)+1)+' / '+local.length:'Estinto G'+r.end)+' · Punti '+Math.round(s.rank)+' · Vinte '+s.wins+' / perse '+s.losses+' · Imitato '+s.taught+' volte'
 const pupil=live.filter(a=>c.nodes[a.school.node]?.depth>0).sort((a,b)=>c.nodes[b.school.node].depth-c.nodes[a.school.node].depth)[0]
 $('pupil26').disabled=!pupil;$('pupil26').onclick=()=>{pause();lookup22(pupil.id)}
 $('chief26').disabled=!head;$('chief26').onclick=()=>{pause();lookup22(head.id)}
 const top=$('top26');top.replaceChildren()
 for(const [k,a] of local.slice(0,8).entries()){
  const b=document.createElement('button')
  b.textContent=(k+1)+'. #'+a.id+' · '+Math.round(a.school.rank)+' pt · '+ways26[c.nodes[a.school.node]?.way??3]
  b.onclick=()=>{pause();lookup22(a.id)};top.append(b)
 }
 const line=$('chain26');line.replaceChildren()
 if(!node)line.textContent='Nessuna tecnica acquisita. Avanza per osservare scoperte e imitazioni.'
 for(let n=node;n;n=c.nodes[n.source]){
  const btn=document.createElement('button')
  btn.textContent='G'+n.day+' · #'+n.id+' · '+(n.source<0?'Scoperta':(n.remote?'A distanza da #':'Imita #')+c.nodes[n.source].id)
  btn.onclick=()=>{pause();lookup22(n.id)}
  btn.title='Tecnica al momento della trasmissione · '+ways26[n.way]
  line.append(btn)
 }
 $('today26').textContent='G'+m.t+' · '+h.copies+' IMITAZIONI · '+h.duels+' CONFRONTI · TUTTE LE SPECIE'
 $('jump26').disabled=r.end!=null;$('jump26').onclick=()=>$('map25').click()
}
$('fork26').onclick=()=>$('fork').click()
$('csv26').onclick=()=>{
 const rows=['ramo,seme,giorno,specie,territorio,ronda,ritorno,seguito,inesperti,primo,passaggiMax']
 for(const w of [m,control])if(w?.culture)w.culture.history.forEach((h,t)=>{
  for(const [key,r] of Object.entries(h.rows)){
   const [sp,z]=key.split('/').map(Number)
   rows.push([w===m?'prova':'controllo',w.seed,t,w.eco.catalog[sp].name,z+1,...r.counts,r.leader,r.depth].join(','))
  }
 })
 file('territori-'+m.seed+'-'+m.t+'.csv',rows.join('\n'),'text/csv')
}
$('nodes26').onclick=()=>{
 const rows=['ramo,seme,evento,giorno,specie,territorio,individuo,tecnica,maestro,puntiMaestro,eventoOrigine,eventoPrecedente,passaggi,aDistanza']
 for(const w of [m,control])if(w?.culture)w.culture.nodes.forEach((n,i)=>{
  rows.push([w===m?'prova':'controllo',w.seed,i,n.day,w.eco.catalog[w.book[n.id].sp].name,n.zone+1,n.id,ways26[n.way],w.culture.nodes[n.source]?.id,n.prestige,n.source,n.previous,n.depth,+!!n.remote].join(','))
 })
 file('trasmissioni-'+m.seed+'-'+m.t+'.csv',rows.join('\n'),'text/csv')
}
if(document.body.dataset.demo==='culture'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'cultIsles')
}

let audio27,eventIndex27=null
// Le frequenze descrivono soltanto i timbri. Il significato è appreso da ciascun animale.
function sample27(t,x){
 const beats=[5,1,3][t],phase=x*beats%1
 const env=Math.sin(Math.PI*phase)**(t===2?5:2)
 return env*Math.sin(2*Math.PI*([450,270,115][t]*x+[8,-68,4][t]*x*x+Math.sin(x*beats*6.28)))
}
async function sing27(t){
 try{
  audio27??=new AudioContext()
  await audio27.resume()
  const b=audio27.createBuffer(1,Math.floor(audio27.sampleRate*.52),audio27.sampleRate)
  const data=b.getChannelData(0)
  for(let i=0;i<data.length;i++)data[i]=.18*sample27(t,i/data.length)
  const src=audio27.createBufferSource()
  src.buffer=b;src.connect(audio27.destination);src.start()
 }catch{$('lex27').textContent='Audio non disponibile nel browser.'}
}
function show27(r,live){
 const radio=m.radio,g=m.morph,events=radio.events,zone=m.culture.zone[r.mind.path.at(-1)]
 for(const k of ['sound','deceit','associate','aid','conform']){
  const input=$(k+'27')
  input.checked=g.rules[k];input.disabled=k!=='sound'&&!g.rules.sound
  input.onchange=()=>{pause();tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[k]:input.checked});refresh22()}
 }
 $('head27').textContent=m.eco.catalog[r.sp].name+' #'+r.id+' · DIZIONARIO INDIVIDUALE'
 const sounds=$('sounds27');sounds.replaceChildren()
 tones27.forEach((name,t)=>{
  const btn=document.createElement('button'),c=document.createElement('canvas'),s=document.createElement('span')
  c.width=160;c.height=37
  const ctx=c.getContext('2d');ctx.fillStyle=colors26[t]
  for(let x=0;x<160;x++){
   let amp=0
   for(let i=0;i<32;i++)amp=Math.max(amp,Math.abs(sample27(t,(x+i/32)/160)))
   const y=Math.round(amp*16)
   ctx.fillRect(x,18-y,1,2*y+1)
  }
  s.textContent='▶ '+name;s.style.color=colors26[t]
  btn.append(s,c,contexts27[interpret27(r.voice.lex,t)]??'Incerto')
  btn.onclick=()=>sing27(t)
  btn.title=contexts27.map((label,j)=>label+' '+r.voice.lex[3*t+j].toFixed(2)).join(' · ')
  sounds.append(btn)
 })
 $('lex27').textContent='Soccorso · energia ceduta '+r.voice.aid.toFixed(2)+' · ricevuta '+r.voice.received.toFixed(2)
 function dialects(){
  const k=$('context27').selectedIndex,box=$('dialects27'),byZone=new Map()
  box.replaceChildren()
  for(const a of live){
   const z=m.culture.zone[a.mind.path.at(-1)]
   if(!byZone.has(z))byZone.set(z,{id:a.id,n:[0,0,0]})
  }
  for(const e of events)if(e.sp===r.sp&&e.intent===k&&e.context===k&&byZone.has(e.z))byZone.get(e.z).n[e.tone]++
  for(const [z,{id,n}] of [...byZone].sort((a,b)=>a[0]-b[0])){
   const btn=document.createElement('button'),bar=document.createElement('i'),total=n.reduce((a,b)=>a+b)
   btn.onclick=()=>{pause();lookup22(id)}
   btn.title=tones27.map((t,j)=>t+' '+n[j]).join(' · ')
   if(z===zone)btn.style.borderColor='#ffd47c'
   bar.style.background='#34474a'
   n.forEach((v,j)=>{
    const part=document.createElement('span')
    part.style.background=colors26[j];part.style.width=100*v/(total||1)+'%';bar.append(part)
   })
   btn.append('T'+(z+1),bar,String(total));box.append(btn)
  }
  $('caption27').textContent='T'+(zone+1)+' · '+(byZone.get(zone)?.n.map((n,j)=>tones27[j]+' '+n).join(' · ')??'Territorio vuoto')
 }
 $('context27').onchange=dialects;dialects()
 const matches=e=>e.sp===r.sp&&[true,e.context===0,e.intent===1,e.intent===2,e.intent!==e.context,e.fooled>0,e.aid>0][$('filter27').selectedIndex]
 function seek(i,step){
  while(i>=0&&i<events.length){if(matches(events[i]))return i;i+=step}
  return -1
 }
 function display(){
  const box=$('event27');box.replaceChildren()
  const i=eventIndex27!=null&&events[eventIndex27]&&matches(events[eventIndex27])?eventIndex27:seek(events.length-1,-1)
  for(const [id,index] of [['older27',seek(i-1,-1)],['newer27',seek(i+1,1)],['latest27',null]]){
   $(id).disabled=index===-1||i<0
   $(id).onclick=()=>{pause();eventIndex27=index;display()}
  }
  if(i<0){box.textContent='Nessun episodio per questo filtro. Avanza o cambia selezione.';return}
  const e=events[i]
  function line(text){const div=document.createElement('div');div.textContent=text;box.append(div)}
  function link(label,action){
   const b=document.createElement('button');b.textContent=label;b.onclick=action;box.append(b)
  }
  line('G'+e.day+' · T'+(e.z+1)+' · '+(e.context===e.intent?contexts27[e.context]:'Falso allarme sul cibo'))
  link('▶ '+tones27[e.tone],()=>sing27(e.tone))
  link('Mittente #'+e.id,()=>{pause();eventIndex27=i;lookup22(e.id)})
  line('Ascolti '+e.n+' · Corretti '+e.ok+' · Cambi di meta '+e.turned)
  line('Cibo ottenuto '+e.gain.toFixed(2)+' · Aiuto '+e.aid.toFixed(2))
  for(const [id,guess,trust,action,gift] of e.listeners){
   link('#'+id+' · '+(contexts27[guess]??'?')+(gift?' +'+gift.toFixed(2):action===2?' ↗':''),()=>{pause();eventIndex27=i;lookup22(id)})
   box.lastChild.title='Fiducia prima del segnale '+trust+'%'+(action===2?' · Destinazione cambiata':'')
  }
 }
 $('filter27').onchange=()=>{pause();eventIndex27=null;display()};display()
 function summary(w){
  const d=w.radio.history.at(-1)
  return d?'G'+w.t+' · '+d.calls+' richiami · '+d.correct+' letture corrette su '+d.heard+' ascolti · '+d.lies+' falsi allarmi · '+d.fooled+' depistaggi · '+d.donations+' aiuti':'Avanza per ascoltare i primi scambi.'
 }
 $('stats27').textContent=summary(m)
 $('comparison27').textContent=control?.radio?'Controllo · '+summary(control):''
}
$('fork27').onclick=()=>$('fork').click()
$('day27').onclick=()=>{pause();day()}
$('csv27').onclick=()=>{
 const rows=['ramo,seme,evento,giorno,territorio,specie,mittente,contesto,intenzione,suono,ciboMittente,ascoltatore,interpretazione,fiducia,risposta,energiaCeduta']
 for(const w of [m,control])if(w?.radio)w.radio.events.forEach((e,i)=>{
  for(const [id,guess,trust,state,gift] of e.listeners)rows.push([w===m?'prova':'controllo',w.seed,i,e.day,e.z+1,w.eco.catalog[e.sp].name,e.id,contexts27[e.context],contexts27[e.intent],tones27[e.tone],e.gain,id,contexts27[guess]??'Incerto',trust,['ignorato','selezionato','cambio meta'][state],gift].join(','))
 })
 file('ascolti-'+m.seed+'-'+m.t+'.csv',rows.join('\n'),'text/csv')
}
if(document.body.dataset.demo==='voices'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'talkIsles')
}

let denId28=0,huntIndex28=-1,tab28=null,animate28=()=>{}
function show28(r){
 const c=m.collective,g=m.morph,log=c.hunts
 const dens=c.dens.filter(h=>h?.hp>0),active=dens.filter(h=>h.hp>=3)
 const hut=dens.find(h=>h.id===denId28)??active.find(h=>Object.keys(h.builders).length>1)??active[0]??dens[0]
 const hunt=tab28==='den'?null:log[huntIndex28]??log.findLast(h=>h.success&&h.guided)??log.findLast(h=>h.success)??log.at(-1)
 function choose(id){
  pause();denId28=id;tab28='den';show28(r)
 }
 for(const k of ['pack','build','border']){
  const input=$(k+'28');input.checked=g.rules[k]
  input.disabled=k==='border'&&!g.rules.build
  input.onchange=()=>{pause();tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[k]:input.checked});refresh22()}
 }
 $('members28').textContent=active.length+' RIPARI COMPLETI · '+Object.keys(c.claims).length+' CELLE MARCATE'
 claims28(m,hut)
 $('atlas28').onclick=e=>{
  const x=Math.floor(e.offsetX*W/e.target.clientWidth),y=Math.floor(e.offsetY*H/e.target.clientHeight)
  const owner=c.claims[x+W*y]?.home
  if(owner)return choose(owner)
  let best=Infinity,nearest
  for(const h of dens){
   const d=(x-h.i%W)**2+(y-Math.floor(h.i/W))**2
   if(d<best){best=d;nearest=h}
  }
  if(nearest)choose(nearest.id)
 }
 const builders=hut?Object.entries(hut.builders).sort((a,b)=>b[1]-a[1]):[]
 $('den28').textContent=hut?'Rifugio '+hut.id+' · '+m.eco.catalog[hut.sp].name+' · Fondato G'+hut.born+' · '+builders.length+' costruttori · '+(hut.hp>=3?'completo':'incompleto'):'Avanza per osservare la fondazione dei primi rifugi.'
 $('next28').disabled=$('visit28').disabled=$('shelter28').disabled=!hut
 $('visit28').onclick=()=>{pause();focus=hut.i;centerOn(hut.i);$('views').firstElementChild.click();refresh();$('show21').click()}
 $('next28').onclick=()=>choose(dens[(dens.indexOf(hut)+1)%dens.length].id)
 $('shelter28').onclick=()=>choose(hut.id)
 $('hunt28').disabled=!log.length
 $('hunt28').onclick=()=>{pause();tab28='hunt';huntIndex28=-1;show28(r)}
 $('shelter28').className=hunt?'':'on';$('hunt28').className=hunt?'on':''
 for(const [id,n] of [['back28',-1],['forward28',1]]){
  $(id).disabled=(hunt?log:dens).length<2
  $(id).onclick=()=>{
   if(!hunt)return choose(dens[(dens.indexOf(hut)+n+dens.length)%dens.length].id)
   pause();huntIndex28=(log.indexOf(hunt)+n+log.length)%log.length;tab28='hunt';show28(r)
  }
 }
 animate28=scene28(m,hunt,hut);animate28(frame)
 const info=$('event28'),people=$('people28')
 people.replaceChildren()
 function link(id,name){
  const b=document.createElement('button')
  b.textContent=name+' #'+id;b.onclick=()=>{pause();lookup22(+id)}
  people.append(b)
 }
 if(hunt){
  info.textContent='G'+hunt.day+' · '+(hunt.success?'Cattura':'Fuga')+(hunt.guided?' · Richiamo riconosciuto':'')+' · Probabilità '+(100*hunt.chance).toFixed(1)+'% → '+(100*hunt.boosted).toFixed(1)+'% · Sorteggio '+(100*hunt.roll).toFixed(1)+'% · Quota al compagno '+hunt.share.toFixed(2)
  link(hunt.leader,'Attacco');link(hunt.helper,'Blocco');link(hunt.prey,'Preda')
 }else if(hut){
  info.textContent='Ricostruzione · Integrità '+hut.hp.toFixed(2)+' / soglia 3 · '+Object.values(c.claims).filter(v=>v.home===hut.id).length+' celle sotto controllo'
  for(const [id,n] of builders.slice(0,5))link(id,n+' interventi ·')
 }else info.textContent='Nessuna battuta o costruzione registrata.'
 const t=r.team,rows=$('jobs28')
 $('agent28').textContent=m.eco.catalog[r.sp].name+' #'+r.id+' · AZIONI NELLA VITA'
 rows.replaceChildren()
 jobs28.forEach((name,i)=>{
  const div=document.createElement('div'),pct=100*t.jobs[i]/Math.max(...t.jobs,1)
  div.style.background='linear-gradient(90deg,#30564b '+pct+'%,#192f33 '+pct+'%)'
  div.textContent=name+' · '+t.jobs[i];rows.append(div)
 })
 $('follow28').disabled=r.end!=null
 $('follow28').onclick=()=>$('map25').click()
 const poly=m.animals.reduce((best,a)=>m.book[a.id].team.jobs.filter(Boolean).length>best.n?{n:m.book[a.id].team.jobs.filter(Boolean).length,id:a.id}:best,{n:0})
 $('role28').disabled=poly.n<2;$('role28').onclick=()=>{pause();lookup22(poly.id)}
 const summary=w=>{
  const d=w.collective.history.at(-1)
  return d?'G'+w.t+' · '+'Piani '+d.plans+' · Attacchi coordinati '+d.attempts+' · Catture in coppia '+d.caught+' · Lavori '+d.work+' · Attacchi al riparo '+d.protected+' · Contese '+d.disputes:'Avanza di 10 giorni per osservare le prime azioni.'
 }
 $('summary28').textContent=summary(m)
 $('comparison28').textContent=control?.collective?'Controllo · '+summary(control):''
}
$('fork28').onclick=()=>$('fork').click()
$('day28').onclick=()=>{pause();day()}
for(const [id,key] of [['csv28','history'],['hunts28','hunts']])$(id).onclick=()=>{
 const rows=[]
 for(const w of [m,control])if(w?.collective)w.collective[key].forEach((d,i)=>{
  const row=key==='history'?{day:i+1,...d}:{...d,ages:d.ages.join('/')}
  if(!rows.length)rows.push(['ramo','seme',...Object.keys(row)].join(','))
  rows.push([w===m?'prova':'controllo',w.seed,...Object.values(row)].join(','))
 })
 if(rows.length)file('gruppi-'+key+'-'+m.t+'.csv',rows.join('\n'),'text/csv')
 else $('summary28').textContent='Nessun dato da esportare. Avanza la simulazione.'
}
$('roles28').onclick=()=>{
 const rows=['ramo,seme,giorno,id,specie,eta,fine,rifugio,attacco,blocco,costruzione,pattuglia,numeroRuoli,energiaRicevuta']
 for(const w of [m,control])if(w?.collective)for(const r of Object.values(w.book)){
  const t=r.team
  rows.push([w===m?'prova':'controllo',w.seed,w.t,r.id,w.eco.catalog[r.sp].name,r.age,r.end,t.home,...t.jobs,t.jobs.filter(Boolean).length,t.shared].join(','))
 }
 file('ruoli-'+m.seed+'-'+m.t+'.csv',rows.join('\n'),'text/csv')
}
if(document.body.dataset.demo==='team'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'teamRidge')
}
let home29=0,index29=-1,faces29=[]
function animate29(f){
 for(const [canvas,v] of faces29)portrait23(canvas,v,f)
}
function show29(r){
 const s=m.society,g=m.morph,dens=m.collective.dens
 for(const key of ['leaders','esteem','returns','pacts','strife']){
  const el=$(key+'29');el.checked=g.rules[key]
  el.onchange=()=>{pause();tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[key]:el.checked});refresh22()}
 }
 const entries=s.events.filter(e=>e.type===$('type29').value)
 const e=entries[index29]??entries.at(-1)
 function shift(n){
  pause();home29=0
  index29=n&&entries.length?(entries.indexOf(e)+n+entries.length)%entries.length:-1
  show29(r)
 }
 $('type29').onchange=()=>shift(0)
 $('prev29').onclick=()=>shift(-1);$('next29').onclick=()=>shift(1)
 const id=home29||e?.x||r.team.home||+Object.keys(s.groups)[0]||0,h=s.groups[id]
 function button(where,label,fn){
  const b=document.createElement('button');b.textContent=label;b.onclick=()=>{pause();fn()};$(where).append(b)
 }
 $('actors29').replaceChildren()
 $('entry29').textContent=e?'G'+e.day+' · '+(entries.indexOf(e)+1)+' / '+entries.length+' · '+e.type+'\n'+({
  Alleanza:'R'+e.x+' e R'+e.y+' stringono un patto. Fiducia '+e.value+'.',
  Conflitto:'R'+e.x+' prevale su R'+e.y+' alla cella '+e.value%W+', '+Math.floor(e.value/W)+'.',
  Restituzione:'R'+e.x+' → R'+e.y+' · 0,75 energia restituita.',
  Dono:'R'+e.x+' → R'+e.y+' · 0,75 energia ceduta.',
  Successione:'R'+e.x+' cambia guida.'
 })[e.type]:'Nessun evento di questo tipo. Avanza di 10 giorni o cambia categoria.'
 faces29=[]
 if(e)for(const [a,x] of [[e.a,e.x],[e.b,e.y]]){
  const record=m.book[a],canvas=document.createElement('canvas')
  button('actors29','R'+x+' · #'+a+(record.end!=null?' †':''),()=>{home29=x;lookup22(a)})
  canvas.title='Aspetto all’ultima osservazione'
  $('actors29').lastChild.prepend(canvas)
  faces29.push([canvas,{...phenotype(m,record,true,record.dna,record.age),shape:record.shape*100,diet:record.diet*100}])
 }
 animate29(0)
 const edges=Object.values(s.edges),links=edges.filter(v=>v.x===id||v.y===id)
 $('network29').textContent=id?'Oggi · R'+id+' · Alleanze '+links.filter(v=>v.pact).length+' · Rivalità '+links.filter(v=>v.trust<0).length:''
 const el=$('atlas29'),ctx=el.getContext('2d'),center=dens[id]?.i??Math.floor(H/2)*W+Math.floor(W/2)
 const ox=center%W-24,oy=Math.floor(center/W)-14
 const xy=k=>[(dens[k].i%W-ox)*4+2,(Math.floor(dens[k].i/W)-oy)*4+2]
 for(let j=0;j<28;j++)for(let i=0;i<48;i++){
  const x=i+ox,y=j+oy,v=x>=0&&x<W&&m.cells[y*W+x]
  ctx.fillStyle=!v?'#09181b':v.water?'#184258':v.rim?'#535351':v.tree?'#265044':'#1b3934'
  ctx.fillRect(i*4,j*4,4,4)
  if(v?.tree){ctx.fillStyle='#38715a';ctx.fillRect(i*4+1,j*4,2,2)}
 }
 for(const v of edges){
  ctx.strokeStyle=v.pact?'#78edd2':v.trust<0?'#ff8966':'#82948e'
  ctx.beginPath();ctx.moveTo(...xy(v.x));ctx.lineTo(...xy(v.y));ctx.stroke()
 }
 const keys=Object.keys(s.groups).map(Number)
 for(const k of [...keys,...(id?[id]:[])]){
  const [x,y]=xy(k)
  ctx.fillStyle='#0a161c';ctx.fillRect(x-2,y-2,5,5)
  ctx.fillStyle=k===id?'#ffdc78':s.groups[k]?.leader?'#f2ebcf':'#849995';ctx.fillRect(x-1,y-1,3,3)
  if(k===id)ctx.strokeStyle='#ffdc78';if(k===id)ctx.strokeRect(x-4,y-4,9,9)
 }
 el.onclick=ev=>{
  let best=8
  for(const k of keys){
   const [x,y]=xy(k),dist=Math.hypot(x-ev.offsetX*192/el.clientWidth,y-ev.offsetY*112/el.clientHeight)
   if(dist<best){best=dist;home29=k}
  }
  if(best<8){pause();show29(r)}
 }
 $('head29').textContent=h?'R'+id+' · '+m.eco.catalog[dens[id].sp].name+' · REPUTAZIONE':'Nessun residente'
 $('list29').replaceChildren()
 for(const a of h?.members||[])button('list29',(a===h.leader?'★ Guida ':'  #')+a+' · '+m.book[a].civic.rep.toFixed(1),()=>{home29=id;lookup22(a)})
 const v=r.civic
 $('stats29').textContent='#'+r.id+' · Reputazione '+v.rep.toFixed(1)+' / 100 · '+v.given+' trasferimenti, di cui '+v.returned+' restituzioni · '+v.days+' giorni alla guida · Debiti aperti '+Object.values(v.owed).reduce((n,o)=>n+o.n,0)
 $('follow29').disabled=r.end!=null;$('follow29').onclick=()=>$('map25').click()
 const summary=w=>{
  const d=w.society.history.at(-1)
  return d?'G'+w.t+' · '+d.groups+' gruppi · '+d.leaders+' guide · '+d.pacts+' alleanze attive · Oggi '+d.changes+' successioni, '+d.gifts+' trasferimenti ('+d.returns+' restituzioni), '+d.fights+' conflitti':'I gruppi nascono quando almeno due individui condividono un rifugio.'
 }
 $('summary29').textContent=summary(m);$('comparison29').textContent=control?.society?'Controllo · '+summary(control):''
}
$('fork29').onclick=()=>$('fork').click()
$('day29').onclick=()=>{pause();day()}
$('ten29').onclick=()=>$('next22').click()
$('csv29').onclick=()=>{
 const rows=['ramo,seme,giorno,tipo,rifugioA,rifugioB,individuoA,individuoB,valore']
 for(const w of [m,control])if(w?.society)for(const e of w.society.events)rows.push([w===m?'prova':'controllo',w.seed,e.day,e.type,e.x,e.y,e.a,e.b,e.value].join(','))
 file('societa-'+m.t+'.csv',rows.join('\n'),'text/csv')
}
if(document.body.dataset.demo==='society'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'civicRidge')
}
let index30=-1,person30=0,animate30=()=>{}
function show30(r){
 const c=m.clans,g=m.morph,dens=m.collective.dens
 for(const key of ['kin','dynasty','split','village']){
  const input=$(key+'30');input.checked=g.rules[key]
  input.onchange=()=>{pause();tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[key]:input.checked});refresh22()}
 }
 const entries=c.events.filter(e=>e.type===$('type30').value)
 const e=entries[index30]??entries.at(-1),v=e?.trip?c.trips[e.trip-1]:null
 const a=m.book[person30||e?.ids[0]]??r
 function shift(n){
  pause();person30=0
  index30=n&&entries.length?(entries.indexOf(e)+n+entries.length)%entries.length:-1
  show30(r)
 }
 $('type30').onchange=()=>shift(0)
 $('prev30').onclick=()=>shift(-1);$('next30').onclick=()=>shift(1)
 $('entry30').textContent=e?'G'+e.day+' · '+e.type+' · '+(entries.indexOf(e)+1)+' / '+entries.length+'\nR'+e.home+' · '+m.eco.catalog[dens[e.home].sp].name+(v?' → '+(v.to?'R'+v.to:v.end?v.reason:'in marcia'):''):'Nessun evento di questo tipo. Avanza di 10 giorni o cambia categoria.'
 $('legend30').textContent=v?'Posizioni giornaliere · terreno attuale · meta in oro':'Ricostruzione del rifugio · aspetto all’ultima osservazione'
 $('details30').textContent=v?'Partenza G'+v.start+(v.end?' · fine G'+v.end:'')+' · meta '+v.goal%W+', '+Math.floor(v.goal/W):e?.type==='Dinastia'?'La guida passa a '+(m.book[e.ids[1]].parent===e.ids[0]?'un discendente per linea materna.':'un discendente per linea paterna.'):e?'Rifugio consolidato da più costruttori.':''
 $('visit30').disabled=!e
 $('visit30').onclick=()=>{pause();focus=v?.goal??dens[e.home].i;centerOn(focus);$('views').firstElementChild.click();refresh();$('show21').click()}
 function link(where,id,label){
  const b=document.createElement('button'),p=m.book[id]
  b.textContent=label+' #'+id+' · C'+p.root+(p.end!=null?' †':'')
  b.onclick=()=>{pause();person30=id;lookup22(id)}
  $(where).append(b)
 }
 $('actors30').replaceChildren()
 e?.ids.forEach((id,i)=>link('actors30',id,e.type==='Dinastia'?['Guida uscente','Erede'][i]:v?'Migrante '+(i+1):'Residente'))
 const kin=Object.values(m.book).filter(b=>b.root===a.root),alive=kin.filter(b=>b.end==null)
 $('head30').textContent='CLAN C'+a.root+' · '+m.eco.catalog[a.sp].name
 $('family30').textContent='Individuo #'+a.id+' · Generazione '+a.gen+' · '+alive.length+' vivi su '+kin.length+' registrati'
 $('tree30').replaceChildren()
 if(a.father)link('tree30',a.father,'Padre')
 for(const b of kin)link('tree30',b.id,(a.id===b.id?'◆ ':'')+(b.id===a.parent?'Madre':b.parent===a.id?'Prole':'Gen. '+b.gen))
 const h=dens[a.team.home]
 $('line30').textContent=a.end!=null?'Ultimo giorno G'+a.end:c.routes[a.id]?'In viaggio · spedizione '+c.routes[a.id]:h?'R'+h.id+' · '+(h.village?'insediamento dal G'+h.village:'rifugio')+(h.source?' · origine R'+h.source:''):'Senza rifugio'
 const summary=w=>{
  const d=w.clans.history.at(-1)
  return d?'G'+w.t+' · '+d.families+' clan · '+d.villages+' insediamenti · '+d.travel+' in viaggio · Oggi '+d.departures+' scissioni, '+d.settled+' fondazioni, '+d.lost+' fallimenti, '+d.heirs+' successioni familiari':'Avanza di 10 giorni per cercare le prime colonie.'
 }
 $('summary30').textContent=summary(m);$('comparison30').textContent=control?.clans?'Controllo · '+summary(control):''
 const chain=[]
 for(let site=dens[e?.target||e?.home];site;site=dens[site.source]){
  chain.unshift('R'+site.id+' (G'+site.born+')')
  if(!site.source||site.source>=site.id)break
 }
 $('origin30').textContent=chain.length?'Origine · '+chain.join(' → '):''
 if(e){
  const successions=m.society.events.filter(q=>q.type==='Successione'&&q.x===(e.target||e.home))
  if(successions.length)$('origin30').textContent+=' · Ultimi passaggi di guida '+successions.slice(-3).map(q=>'G'+q.day+' #'+q.a+' → #'+q.b).join(' · ')
 }
 animate30=scene30(m,e,v);animate30(0)
}
$('fork30').onclick=()=>$('fork').click()
$('day30').onclick=()=>{pause();day()}
$('ten30').onclick=()=>$('next22').click()
for(const key of ['csv30','paths30'])$(key).onclick=()=>{
 const paths=key==='paths30',rows=[paths?'ramo,seme,viaggio,giorno,id,x,y':'ramo,seme,giorno,tipo,origine,destinazione,viaggio,individui,clan,causa']
 for(const w of [m,control])if(w?.clans){
  const branch=w===m?'prova':'controllo'
  if(paths)for(const v of w.clans.trips)v.tracks.forEach((track,t)=>{
   for(const [id,i] of track)rows.push([branch,w.seed,v.id,v.start+t,id,i%W,Math.floor(i/W)].join(','))
  })
  else for(const e of w.clans.events)rows.push([branch,w.seed,e.day,e.type,e.home,e.target,e.trip,e.ids.join('/'),e.ids.map(id=>w.book[id].root).join('/'),e.type==='Fallimento'?w.clans.trips[e.trip-1].reason:''].join(','))
 }
 file((paths?'percorsi':'clan')+'-'+m.t+'.csv',rows.join('\n'),'text/csv')
}
if(document.body.dataset.demo==='clans'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'clanRidge')
}
let event31=0,person31=0,animate31=()=>{}
function show31(r){
 const c=m.guild,g=m.morph,log=c.events,filter=$('type31').value
 for(const key of ['invent','teach','skill','trade']){
  const input=$(key+'31');input.checked=g.rules[key]
  input.onchange=()=>{pause();tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[key]:input.checked});refresh22()}
 }
 // A cultural lineage follows a specific discovery, including independent rediscoveries.
 const origins=[],living=new Map()
 for(const [i,event] of log.entries()){
  if(event.type==='trade')continue
  const root=event.type==='invent'?i+1:origins[event.parents[0]-1]
  origins[i]=root
  if(m.book[event.b||event.a].end==null)living.set(root,(living.get(root)||0)+1)
 }
 const entries=log.filter((e,i)=>filter==='legacy'&&e.type==='teach'&&m.book[e.b].end==null&&m.book[log[origins[i]-1].a].end!=null||
  e.type===filter||filter==='advanced'&&e.tech===4||
  e.type==='teach'&&(filter==='foreign'&&e.home!==e.target||filter==='next'&&m.book[e.a].gen<m.book[e.b].gen))
 const e=log[event31-1]??entries.at(-1),a=m.book[person31||e?.a]??r,v=a.art
 function jump(id){
  pause();person31=0;event31=id;show31(r)
 }
 function shift(n){
  if(entries.length)jump(log.indexOf(entries[(entries.indexOf(e)+n+entries.length)%entries.length])+1)
 }
 $('type31').onchange=()=>jump(0)
 $('prev31').onclick=()=>shift(-1);$('next31').onclick=()=>shift(1)
 const labels={invent:'Scoperta',trade:'Baratto',teach:'Lezione'}
 $('date31').textContent=e?'G'+e.day+' · '+labels[e.type]+' · scena illustrativa':'In attesa dei primi insediamenti'
 $('entry31').textContent=e?'Evento '+(log.indexOf(e)+1)+' · R'+e.home+(e.target&&e.target!==e.home?' → R'+e.target:'')+'\n'+(e.type==='trade'?'Una razione di semi in cambio di un fascio di fibre.':crafts31[e.tech]):'Nessun evento in questa categoria. Avanza di 10 giorni o cambia filtro.'
 for(const id of ['actors31','stores31','jobs31','ideas31'])$(id).replaceChildren()
 function button(where,label,fn){
  const b=document.createElement('button');b.textContent=label;b.onclick=()=>{pause();fn()};$(where).append(b)
 }
 if(e){
  for(const id of new Set([e.home,e.target]))if(id){
   const store=c.stores[id],bar=document.createElement('div')
   bar.textContent='R'+id+' oggi · '+(store?'Semi '+store.food+' · Fibre '+store.fiber:'Deposito perduto')
   $('stores31').append(bar)
  }
  for(const [k,id] of [e.a,e.b].entries())if(id){
   const role=e.type==='trade'?(k?'Fibre':'Semi'):e.type==='teach'?(k?'Allievo':'Maestro'):'Inventore'
   button('actors31',role+' #'+id+' · Gen. '+m.book[id].gen,()=>{person31=id;lookup22(id)})
  }
  for(const id of e.parents){
   const p=log[id-1]
   button('ideas31','↖ G'+p.day+' · '+crafts31[p.tech]+' #'+(p.b||p.a),()=>{$('type31').value=p.type;jump(id)})
  }
 }
 $('origin31').textContent=!e?'':e.parents.length?'Risali alle fonti della tecnica':e.type==='trade'?'Costo per partecipante · 0,04 energia':'Scoperta indipendente'
 if(e&&e.type!=='trade'){
  const root=origins[log.indexOf(e)],source=log[root-1]
  $('origin31').textContent+=' · Origine G'+source.day+' #'+source.a+(m.book[source.a].end!=null?' †':'')+' · '+(living.get(root)||0)+' portatori vivi'
 }
 $('head31').textContent=m.eco.catalog[a.sp].name+' #'+a.id+(a.end!=null?' †':'')+' · LAVORI NELLA VITA'
 tasks31.forEach((name,k)=>{
  const div=document.createElement('div'),pct=100*v.xp[k]/Math.max(...v.xp,1)
  div.style.background='linear-gradient(90deg,#30564b '+pct+'%,#192f33 '+pct+'%)'
  div.textContent=name+' · '+v.xp[k];$('jobs31').append(div)
 })
 $('know31').textContent=Object.keys(v.knows).length?'Tecniche · apri la fonte':'Nessuna tecnica'
 for(const [k,id] of Object.entries(v.knows))button('know31',crafts31[k],()=>{$('type31').value=log[id-1].type;jump(id)})
 $('follow31').disabled=a.end!=null
 $('follow31').onclick=()=>{pause();lookup22(a.id);$('map25').click()}
 $('visit31').disabled=!e
 $('visit31').onclick=()=>{
  pause();focus=m.collective.dens[e.b===a.id&&e.target?e.target:e.home].i
  centerOn(focus);$('views').firstElementChild.click();refresh();$('show21').click()
 }
 const summary=w=>{
  const d=w.guild.history.at(-1)
  return d?'G'+w.t+' · '+d.sites+' siti attivi · '+d.advanced+' dispense avanzate · '+d.specialists+' specialisti · '+d.food+' semi · '+d.fiber+' fibre · Oggi '+d.invent+' scoperte, '+d.teach+' lezioni, '+d.trade+' baratti':'Avanza di 10 giorni. Le officine richiedono insediamenti consolidati.'
 }
 $('summary31').textContent=summary(m);$('comparison31').textContent=control?.guild?'Controllo · '+summary(control):''
 animate31=market31(m,e);animate31(0)
}
$('fork31').onclick=()=>$('fork').click()
$('day31').onclick=()=>{pause();day()}
$('ten31').onclick=()=>$('next22').click()
for(const key of ['csv31','stock31'])$(key).onclick=()=>{
 const stock=key==='stock31',rows=[]
 for(const w of [m,control])if(w?.guild){
  const branch=w===m?'prova':'controllo'
  const list=stock?w.guild.history:w.guild.events
  list.forEach((e,i)=>{
   const data=stock?{day:i+1,...e}:{id:i+1,...e,tech:crafts31[e.tech]??'',parents:e.parents.join('/')}
   if(!rows.length)rows.push(['ramo','seme',...Object.keys(data)].join(','))
   rows.push([branch,w.seed,...Object.values(data)].join(','))
  })
 }
 if(rows.length)file((stock?'bilanci':'officine')+'-'+m.t+'.csv',rows.join('\n'),'text/csv')
 else $('summary31').textContent='Nessun dato da esportare. Avanza la simulazione.'
}
if(document.body.dataset.demo==='guild'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'guildRidge')
}
let pick32=null,cell32=null,animate32=()=>{}
function show32(){
 const n=m.niche,g=m.morph,d=n.history.at(-1),key=$('type32').value
 const active=k=>g.rules[k]&&(k!=='ditch'||g.rules.farm)
 for(const k of Object.keys(works32)){
  const input=$(k+'32');input.checked=g.rules[k]
  input.disabled=k==='ditch'&&!g.rules.farm
  input.onchange=()=>{pause();tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[k]:input.checked});refresh22()}
 }
 const entries=key==='trail'?Object.keys(n.paths).filter(i=>n.paths[i].wear>=9).map(i=>({i:+i,key})):n.events.filter(e=>e.key===key&&!e.end)
  const token=q=>q.home?'R'+q.home:q.i
 const best=()=>{
  const rank=q=>key==='trail'?n.paths[q.i].wear:n.sites[q.home][key].total
  return entries.reduce((a,b)=>rank(b)>rank(a)?b:a,entries[0])
 }
 const e=entries.find(e=>token(e)===pick32)??(key==='farm'||key==='ditch'?best():entries.at(-1)),s=n.sites[e?.home],w=s?.[key]
 $('best32').hidden=!['farm','ditch','trail'].includes(key)
 $('best32').disabled=!entries.length
 $('best32').textContent=key==='farm'?'Massima crescita cumulata':key==='ditch'?'Massima acqua trasferita':'Sentiero più battuto'
 $('best32').onclick=()=>{pause();cell32=null;pick32=token(best());show32()}
 const i=cell32??e?.i??Math.floor(H/2)*W+Math.floor(W/2),v=m.cells[i]
 function choose(step){
  pause();cell32=null;pick32=step&&entries.length?token(entries[(entries.indexOf(e)+step+entries.length)%entries.length]):null;show32()
 }
 $('type32').onchange=()=>choose(0)
 $('prev32').onclick=()=>choose(-1);$('next32').onclick=()=>choose(1)
 $('entry32').textContent=!e?'Nessuna opera di questo tipo. Avanza di 10 giorni o cambia categoria.':works32[key]+' · '+(entries.indexOf(e)+1)+' / '+entries.length+(active(key)?'':' · effetto sospeso')+(w?'\nR'+e.home+' · G'+e.day+'–'+w.until+' al massimo\nCosto · '+e.food+(e.food===1?' seme e ':' semi e ')+e.fiber+(e.fiber===1?' fibra':' fibre'):'\nUsura '+n.paths[e.i].wear+' / 23')
 $('effect32').textContent=!e?'':key==='farm'?'Crescita aggiuntiva cumulata '+w.total.toFixed(3)+' · '+(s.ditch?'Canale presente':'Senza canale'):key==='ditch'?'Acqua trasferita '+w.total.toFixed(3)+' · oggi '+(active(key)?w.flow||0:0).toFixed(3)+' · campo '+s.farm.i%W+', '+Math.floor(s.farm.i/W):key==='depot'?'Capacità di raccolta +8 per risorsa. Riduce le perdite periodiche.':key==='fence'?'Riduce del 45% la probabilità di base di cattura dopo il riparo.':'Traccia di passaggi ripetuti. Perde intensità se abbandonata.'
 if(e&&i!==e.i)$('entry32').textContent+='\nOpera a '+e.i%W+', '+Math.floor(e.i/W)
 if(key==='ditch'&&w&&control?.niche){
  const j=s.farm.i
  $('effect32').textContent+=' · Umidità del campo '+m.cells[j].moist.toFixed(3)+' (controllo '+control.cells[j].moist.toFixed(3)+')'
 }
 $('maker32').disabled=!e?.agent;$('maker32').textContent=e?.agent?'Costruttore #'+e.agent:'Nessun costruttore'
 $('maker32').onclick=()=>{pause();pick32=token(e);lookup22(e.agent)}
 $('visit32').onclick=()=>{pause();focus=i;centerOn(i);$('views').firstElementChild.click();refresh();$('show21').click()}
 const el=$('play32')
 el.onclick=ev=>{
  const x=i%W+Math.floor(ev.offsetX*11/el.clientWidth)-5,y=Math.floor(i/W)+Math.floor(ev.offsetY*7/el.clientHeight)-3
  if(x<0||x>=W||y<0||y>=H)return
  pause();cell32=x+y*W
  const obj=n.events.findLast(q=>q.i===cell32&&!q.end)
  if(obj){$('type32').value=obj.key;pick32=token(obj)}
  else if(n.paths[cell32]?.wear>=9){$('type32').value='trail';pick32=cell32}
  show32()
 }
 $('loc32').textContent='Cella '+i%W+', '+Math.floor(i/W)+' · Umidità '+v.moist.toFixed(3)+' · Cibo '+v.food.toFixed(3)
 $('jobs32').replaceChildren()
 for(const [k,name] of Object.entries(works32)){
  const div=document.createElement('div'),pct=100*(d?.[k]||0)/Math.max(1,...Object.keys(works32).map(x=>d?.[x]||0))
  div.style.background='linear-gradient(90deg,#30564b '+pct+'%,#192f33 '+pct+'%)'
  div.textContent=name+' · '+(d?.[k]||0);$('jobs32').append(div)
 }
 $('cost32').textContent=d?'Investiti '+d.seeds+' semi e '+d.bundles+' fibre · Opere perdute '+d.abandoned:'Le comunità usano le proprie scorte per costruire.'
 function summary(w){
  const d=w.niche.history.at(-1)
  return d?'G'+w.t+' · Acqua deviata '+d.water.toFixed(3)+' · Crescita extra '+d.gain.toFixed(3)+' · Passaggi '+d.steps+' · Attacchi sotto difesa '+d.guard+' · Semi salvati '+d.saved:'Avanza per osservare la trasformazione del territorio.'
 }
 $('summary32').textContent=summary(m)
 $('comparison32').textContent=control?.niche?'Controllo · '+summary(control)+' · Stessa cella, umidità '+control.cells[i].moist.toFixed(3)+' e cibo '+control.cells[i].food.toFixed(3):''
 animate32=scene32(m,i);animate32(0)
}
$('fork32').onclick=()=>$('fork').click()
$('day32').onclick=()=>{pause();day()}
$('ten32').onclick=()=>$('next22').click()
for(const key of ['csv32','stock32'])$(key).onclick=()=>{
 const stock=key==='stock32',rows=[]
 for(const w of [m,control])if(w?.niche)(stock?w.niche.history:w.niche.events).forEach((e,i)=>{
  const data=stock?{day:i+1,...e}:{...e,x:e.i%W,y:Math.floor(e.i/W)}
  if(!rows.length)rows.push(['ramo','seme',...Object.keys(data)].join(','))
  rows.push([w===m?'prova':'controllo',w.seed,...Object.values(data)].join(','))
 })
 if(rows.length)file((stock?'territorio':'opere')+'-'+m.t+'.csv',rows.join('\n'),'text/csv')
 else $('summary32').textContent='Nessun dato da esportare. Avanza la simulazione.'
}
if(document.body.dataset.demo==='niche'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'nicheRidge')
}
let pen33=null,specimen33=0,animate33=()=>{}
function show33(){
 const h=m.herd,g=m.morph,filter=$('type33').value
 for(const key of ['husbandry','breed','tutor','reward']){
  const input=$(key+'33');input.checked=g.rules[key];input.disabled=key!=='husbandry'&&!g.rules.husbandry
  input.onchange=()=>{pause();tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[key]:input.checked});refresh22()}
 }
 $('goal33').value=g.rules.goal33
 $('goal33').disabled=!g.rules.husbandry||!g.rules.breed
 $('goal33').onchange=()=>{pause();tune22(m,g.rate,g.neutral,g.cross,{...g.rules,goal33:+$('goal33').value});refresh22()}
 const entries=Object.keys(h.pens).filter(id=>{
  const p=h.pens[id]
  return p.ids.length&&(filter==='all'||(filter==='wild'?!p.keeper:filter==='managed'?p.keeper:m.book[p.keeper]?.keeper?.teacher))
 })
 const newest=id=>h.stock[h.pens[id].ids.at(-1)]
 const id=entries.includes(pen33)?pen33:entries.reduce((a,b)=>!a||newest(b).gen>newest(a).gen?b:a,null)
 const p=h.pens[id],keeper=m.book[p?.keeper],z=p?(h.stock[specimen33]?.home===+id&&h.stock[specimen33].day>=p.start?h.stock[specimen33]:newest(id)):null
 function shift(n){
  pause();specimen33=0;pen33=n&&entries.length?entries[(entries.indexOf(id)+n+entries.length)%entries.length]:null;show33()
 }
 $('type33').onchange=()=>shift(0)
 $('prev33').onclick=()=>shift(-1);$('next33').onclick=()=>shift(1)
 $('head33').textContent=z?'MELARIO M'+z.id+' · GEN '+z.gen+' · G'+z.day+(z.end?'–'+z.end+' †':' · vivo'):'IN ATTESA DELLE COLONIE'
 $('traits33').replaceChildren()
 if(z)lines33.forEach((name,k)=>{
  const div=document.createElement('div'),pct=z.traits[k]*100
  div.style.background='linear-gradient(90deg,'+(k?'#30564b':'#705129')+' '+pct+'%,#192f33 '+pct+'%)'
  div.textContent=name+' '+pct.toFixed(1)+' · alleli '+z.pair[0][k]+' / '+z.pair[1][k];$('traits33').append(div)
 })
 $('entry33').textContent=p?'R'+id+' · '+(entries.indexOf(id)+1)+' / '+entries.length+' · '+p.ids.length+' vivi\nDal G'+p.start+' · '+p.feed+' razioni · '+p.energy.toFixed(2)+' energia restituita':'Nessuna colonia per questo filtro. Avanza di 10 giorni o cambia categoria.'
 $('parents33').replaceChildren()
 function select(j,label){
  const b=document.createElement('button');b.textContent=label+' M'+j
  b.onclick=()=>{pause();pen33=id;specimen33=j;show33()};$('parents33').append(b)
 }
 if(z){
  for(const j of z.parents)select(j,'↖ Genitore')
  select(p.ids[(p.ids.indexOf(z.id)+1)%p.ids.length],'Altro vivo')
 }
 $('care33').textContent=keeper?'Custode #'+keeper.id+' · Cura '+(100*keeper.mind.traits[4]).toFixed(1)+' · Preferenza '+lines33[keeper.keeper.line]+(keeper.keeper.teacher?' appresa da #'+keeper.keeper.teacher:' autonoma'):p?'Nessun custode oggi. Riproduzione casuale.':''
 if(keeper&&g.rules.goal33>=0&&g.rules.breed&&g.rules.husbandry)$('care33').textContent+=' · Obiettivo imposto '+lines33[g.rules.goal33]
 $('keeper33').disabled=!keeper
 $('keeper33').onclick=()=>{pause();pen33=id;lookup22(keeper.id);$('map25').click()}
 $('visit33').disabled=!p
 $('visit33').onclick=()=>{pause();pen33=id;focus=m.niche.sites[id].farm.i;centerOn(focus);$('views').firstElementChild.click();refresh();$('show21').click()}
 const ctx=$('plot33').getContext('2d')
 ctx.fillStyle='#0b1c22';ctx.fillRect(0,0,240,100);ctx.font='9px monospace'
 for(const k of [0,25,50,75,100]){
  ctx.fillStyle='#23433e';ctx.fillRect(21,93-.86*k,219,1)
  ctx.fillStyle='#bad6cd';ctx.fillText(k,1,96-.86*k)
 }
 for(const [key,color] of [['care','#f19eb5'],['docile','#78edd2'],['yield','#ffdc78']]){
  for(const w of [control,m])if(w?.herd){
   ctx.strokeStyle=color;ctx.setLineDash(w===m?[]:[2,3]);ctx.beginPath()
   for(const [t,d] of w.herd.history.entries())if(d[key]!=null)ctx.lineTo(22+216*t/Math.max(1,m.t-1),93-86*d[key])
   ctx.stroke()
  }
 }
 const pct=x=>x==null?'—':(100*x).toFixed(1)
 const d=h.history.at(-1)
 $('stats33').textContent=d?'G1–'+m.t+' · Cura nei custodi '+pct(d.keeperCare)+' · nei nuovi nati di oggi '+pct(d.offspringCare)+(control?' · Controllo tratteggiato':''):'La cura è misurata nella popolazione coltivatrice.'
 const summary=w=>{
  const d=w.herd.history.at(-1)
  return d?'G'+w.t+' · '+d.managed+' su '+d.pens+' colonie allevate · '+d.animals+' melari · Melata '+pct(d.yield)+' · Docilità '+pct(d.docile)+' · Cura '+pct(d.care)+' · Oggi '+d.selected+' selezioni e '+d.lessons+' lezioni':'I primi melari colonizzano i campi alla semina.'
 }
 $('summary33').textContent=summary(m);$('comparison33').textContent=control?.herd?'Controllo · '+summary(control):''
 animate33=portrait33(z,+id);animate33(0)
}
$('fork33').onclick=()=>$('fork').click()
$('day33').onclick=()=>{pause();day()}
$('ten33').onclick=()=>$('next22').click()
for(const key of ['csv33','stock33','log33'])$(key).onclick=()=>{
 const rows=[]
 for(const w of [m,control])if(w?.herd){
  const list=key==='csv33'?w.herd.stock.slice(1):key==='stock33'?w.herd.history:w.herd.events
  list.forEach((z,i)=>{
   const data=key==='csv33'?{id:z.id,home:z.home,day:z.day,end:z.end,gen:z.gen,parents:z.parents.join('/'),yield:z.traits[0],docile:z.traits[1],strand1:z.pair[0].join('/'),strand2:z.pair[1].join('/')}:
    key==='stock33'?{day:i+1,...z}:{...z,parents:z.parents.join('/')}
   if(!rows.length)rows.push(['ramo','seme',...Object.keys(data)].join(','))
   rows.push([w===m?'prova':'controllo',w.seed,...Object.values(data)].join(','))
  })
 }
 if(rows.length)file(key+'-'+m.t+'.csv',rows.join('\n'),'text/csv')
 else $('summary33').textContent='Nessun dato da esportare. Avanza la simulazione.'
}
if(document.body.dataset.demo==='herd'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'herdRidge')
}
let index34=-1,variety34=0,animate34=()=>{}
function show34(){
 const q=m.mosaic,g=m.morph,mode=$('type34').value,trip=mode==='routes',flight=mode==='visits'
 function change(k,value){pause();tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[k]:value});refresh22()}
 for(const k of ['apiary','pack34','seed34']){
  const input=$(k+'34');input.checked=g.rules[k]
  input.onchange=()=>change(k,input.checked)
 }
 $('goal34').value=g.rules.goal34;$('goal34').disabled=!g.rules.seed34
 $('goal34').onchange=()=>change('goal34',+$('goal34').value)
 const list=trip?q.routes:flight?q.visits:mode==='all'?q.crops.slice(1):q.crops.filter(v=>v&&v.parents[0]!==v.parents[1])
 const e=list[index34]??list.at(-1),home=e?.from??e?.home
 const v=q.crops[variety34]??(trip?q.crops[e?.variety]:flight?q.crops[e?.plant]:e)
 function shift(step){
  pause();variety34=0;index34=step&&list.length?(list.indexOf(e)+step+list.length)%list.length:-1;show34()
 }
 $('type34').onchange=()=>shift(0)
 $('prev34').onclick=()=>shift(-1);$('next34').onclick=()=>shift(1)
 $('head34').textContent=(trip?'DORSELLO DA SOMA':flight?'BOMBI ALLEVATI':'COLTURA')+' · SCENA ILLUSTRATIVA'
 $('loc34').textContent=e?'G'+(e.day??e.start)+' · R'+home+(e.to?' → R'+e.to:'')+' · '+(list.indexOf(e)+1)+' / '+list.length:'Avanza di 10 giorni per cercare le prime attività.'
 $('entry34').textContent=!e?'Nessuna registrazione.':trip?'Dorsello D'+e.animal+' · viaggio '+e.id+'\n'+(e.n===1?'Una razione all’andata, un fascio al ritorno.':e.n+' razioni all’andata, '+e.n+' fasci al ritorno.'):flight?'Polline V'+e.pollen+' → pianta V'+e.plant:'Varietà V'+e.id+' · '+(e.gen?'Generazione '+e.gen:'Fondatrice')
 $('details34').textContent=!e?'':trip?(e.delivered?'Semi consegnati al G'+e.delivered+'. ':'')+(e.failed?'Viaggio interrotto al G'+e.end:e.paused?'Carovana bloccata da '+e.paused+' g':e.end?'Rientro al G'+e.end:'In viaggio · rientro previsto G'+(e.start+2*e.leg+(e.delay||0))):flight?'Da ('+e.source%W+', '+Math.floor(e.source/W)+') a ('+e.target%W+', '+Math.floor(e.target/W)+'). Polline disponibile per la prossima fecondazione fino al G'+(e.day+3)+'.':e.goal>=0?'Selezionata per '+targets34[e.goal].toLowerCase()+' fra cinque discendenti.':e.gen?'Seme scelto a caso.':'Popolazione locale iniziale.'
 for(const [name,id] of [['visit34',home],['target34',e?.to]]){
  $(name).disabled=!id
  $(name).onclick=()=>{pause();focus=flight?(name==='visit34'?e.source:e.target):m.collective.dens[id].i;centerOn(focus);$('views').firstElementChild.click();refresh();$('show21').click()}
 }
 if(trip&&e&&e.variety)$('details34').textContent+=' · Semente V'+e.variety
 $('plant34').textContent=v?'V'+v.id+' · GEN '+v.gen+' · R'+v.home+' · G'+v.day:'Nessuna varietà registrata'
 $('traits34').replaceChildren();$('parents34').replaceChildren()
 if(v)targets34.forEach((name,k)=>{
  const div=document.createElement('div'),pct=v.traits[k]*100
  div.style.background='linear-gradient(90deg,'+['#705129','#30564b','#704456'][k]+' '+pct+'%,#192f33 '+pct+'%)'
  div.textContent=name+' '+pct.toFixed(1)+' · '+v.pair[0][k]+' / '+v.pair[1][k];$('traits34').append(div)
 })
 function link(id,label){
  const b=document.createElement('button');b.textContent=label+' V'+id
  b.onclick=()=>{pause();index34=list.indexOf(e);variety34=id;show34()};$('parents34').append(b)
 }
 if(v)for(const id of new Set(v.parents))link(id,'↖ Genitore')
 if(e&&flight){link(e.pollen,'Polline');link(e.plant,'Pianta')}
 if(variety34&&e&&!flight)link(trip?e.variety:e.id,'Torna a')
 const store=m.guild.stores[home]
 $('stores34').textContent=store?'R'+home+' oggi · Semi '+store.food+' · Fibre '+store.fiber:''
 function summary(w){
  const d=w.mosaic.history.at(-1)
  return d?'G'+w.t+' · '+d.fields+' campi · '+d.hives+' arnie · '+d.bees+' bombi · '+d.carriers+' dorselli · Oggi '+d.visits+' visite, '+d.cross+' incroci · In transito o riservati '+d.transitFood+' semi e '+d.transitFiber+' fibre':'Le comunità usano le eccedenze per allevare bombi e organizzare viaggi.'
 }
 $('summary34').textContent=summary(m);$('comparison34').textContent=control?.mosaic?'Controllo · '+summary(control):''
 animate34=scene34(v,trip,flight);animate34(0)
}
$('fork34').onclick=()=>$('fork').click()
$('day34').onclick=()=>{pause();day()}
$('ten34').onclick=()=>$('next22').click()
for(const [key,field] of Object.entries({crop34:'crops',fly34:'visits',road34:'routes',stock34:'history'}))$(key).onclick=()=>{
 const rows=[]
 for(const w of [m,control])if(w?.mosaic)w.mosaic[field].forEach((z,i)=>{
  if(!z)return
  const data=field==='crops'?{id:z.id,home:z.home,day:z.day,gen:z.gen,parents:z.parents.join('/'),goal:z.goal,yield:z.traits[0],dry:z.traits[1],nectar:z.traits[2],strand1:z.pair[0].join('/'),strand2:z.pair[1].join('/')}:
    field==='history'?{day:i+1,...z}:z
  if(!rows.length)rows.push(['ramo','seme',...Object.keys(data)].join(','))
  rows.push([w===m?'prova':'controllo',w.seed,...Object.values(data)].join(','))
 })
 if(rows.length)file(field+'-'+m.t+'.csv',rows.join('\n'),'text/csv')
 else $('summary34').textContent='Nessun dato da esportare. Avanza la simulazione.'
}
if(document.body.dataset.demo==='mosaic'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'mosaicRidge')
}
let site35=0,tripId35=0
const colors35=['#86ddac','#ffe088','#ff9948','#ff627c','#939cac']
function show35(){
 const c=m.crisis,g=m.morph,r=g.rules,d=c.history.at(-1),dens=m.collective.dens
 const sites=Object.values(c.sites).filter(s=>!s.ended),filter=+$('filter35').value
 const list=sites.filter(s=>filter<0||filter===s.stage)
 const selected=list.find(s=>s.id===site35)??list.find(s=>s.stage===2)??list.find(s=>s.stage===3)??list[0]
 const id=selected?.id,h=dens[id],days=selected?.history.slice(-30)||[],today=days.at(-1)
 function choose(i){pause();site35=i;show35()}
 $('filter35').onchange=()=>choose(0)
 for(const [key,step] of [['prev35',-1],['next35',1]])$(key).onclick=()=>{if(list.length)choose(list[(list.indexOf(selected)+step+list.length)%list.length].id)}
 $('buffer35').checked=r.buffer35
 $('buffer35').onchange=()=>{pause();tune22(m,g.rate,g.neutral,g.cross,{...r,buffer35:$('buffer35').checked});refresh22()}
 const active=r.shock35&&m.t<r.end35
 $('stop35').disabled=!active
 $('start35').disabled=!!active
 $('notice35').textContent=active?['','Perdita vegetale','Blocco delle rotte','Crisi combinata'][r.shock35]+' fino al G'+r.end35+' · '+(r.center35<0?'Tutta la riserva':'Centro '+r.center35%W+', '+Math.floor(r.center35/W)+' · raggio '+r.radius35):'Avvia una crisi dal prossimo giorno. In assenza di controllo verrà conservata una copia della riserva.'
 $('start35').onclick=()=>{
  pause()
  const radius=+$('area35').value,days=+$('duration35').value
  if(!Number.isInteger(days)||days<1||days>120){$('notice35').textContent='Durata consentita da 1 a 120 giorni interi.';return}
  if(radius>=0&&!h){$('notice35').textContent='Seleziona un sito per il centro della crisi.';return}
  if(!control)$('fork').click()
  shock35(m,+$('type35').value,days,radius<0?-1:h.i,Math.max(0,radius));refresh22()
 }
 $('stop35').onclick=()=>{pause();shock35(m,0,0);refresh22()}
 const map=$('map35'),ctx=map.getContext('2d')
 map.width=W*2;map.height=H*2
 const xy=i=>[i%W*2+1,Math.floor(i/W)*2+1]
 m.cells.forEach((v,i)=>{
  const [x,y]=xy(i)
  ctx.fillStyle=v.water?'#164153':v.rim?'#535351':v.tree?'#21453c':'#18312f';ctx.fillRect(x-1,y-1,2,2)
 })
 if(active&&r.center35>=0){ctx.strokeStyle='#ffdc78';ctx.beginPath();ctx.arc(...xy(r.center35),Math.max(4,2*r.radius35),0,Math.PI*2);ctx.stroke()}
 for(const trip of m.mosaic.routes)if(!trip.end){
  ctx.strokeStyle=trip.paused?'#ff785f':'#74b9ce';ctx.beginPath();ctx.moveTo(...xy(dens[trip.from].i));ctx.lineTo(...xy(dens[trip.to].i));ctx.stroke()
 }
 for(const s of sites){
  const [x,y]=xy(dens[s.id].i);ctx.fillStyle=colors35[s.stage];ctx.fillRect(x-2,y-2,4,4)
 }
 if(h){const [x,y]=xy(h.i);ctx.strokeStyle='#ffe79c';ctx.lineWidth=2;ctx.strokeRect(x-7,y-7,14,14)}
 map.onclick=ev=>{
  let best=14,which
  for(const s of sites){
   const [x,y]=xy(dens[s.id].i),dist=Math.hypot(x-ev.offsetX*map.width/map.clientWidth,y-ev.offsetY*map.height/map.clientHeight)
   if(dist<best){best=dist;which=s.id}
  }
  if(which){$('filter35').value='-1';choose(which)}
 }
 $('legend35').replaceChildren()
 stages35.forEach((name,k)=>{const span=document.createElement('span');span.style.color=colors35[k];span.textContent='■ '+name;$('legend35').append(span)})
 $('entry35').textContent=today?'R'+id+' · '+stages35[today.stage]+' · '+today.hungry+' su '+today.people+' in deficit energetico':'Nessun sito in questa categoria.'
 const chart=$('plot35').getContext('2d')
 chart.fillStyle='#0a1a1e';chart.fillRect(0,0,270,96)
 const max=Math.max(1,...days.map(row=>Math.max(row.food,row.imports)))
 days.forEach((row,i)=>{
  const x=i*9
  chart.fillStyle=colors35[row.stage];chart.fillRect(x,88,8,7)
  chart.fillStyle='#edcc78';chart.fillRect(x,84,5,-80*row.food/max)
  chart.fillStyle='#75c7e1';chart.fillRect(x+5,84,3,-80*row.imports/max)
 })
 $('range35').textContent=today?'G'+days[0].day+'–'+m.t+' · Oro scorte, azzurro importazioni · max '+max:'Avanza per osservare la storia locale.'
 $('details35').textContent=today?'Semi '+today.food+' · Raccolti '+today.harvest+' · Importati '+today.imports+' · Giorni consecutivi di deficit '+today.streak+' · Senza entrate '+today.idle:''
 function exposure(site){
  const window=site.history.slice(-30)
  const imported=window.reduce((n,x)=>n+x.imports,0),total=imported+window.reduce((n,x)=>n+x.harvest,0)
  return {imported,total,share:total?imported/total:0}
 }
 const share=selected&&exposure(selected)
 const matching=control?.crisis&&h&&control.collective.dens[id]?.i===h.i&&control.collective.dens[id]?.born===h.born?control.crisis.sites[id]:null
 $('exposure35').textContent=share?'Importazioni nel periodo · '+(share.total?Math.round(100*share.share)+'% ('+share.imported+' su '+share.total+')':'Nessuna entrata')+(matching?' · Controllo '+(matching.ended?'sito perduto':stages35[matching.stage]):''):''
 const ranked=sites.map(site=>({site,...exposure(site)})).filter(a=>a.imported).sort((a,b)=>b.share-a.share||b.imported-a.imported)
 $('supply35').disabled=!ranked.length
 $('supply35').onclick=()=>{$('filter35').value='-1';choose(ranked[0].site.id)}
 const delayed=m.mosaic.routes.filter(v=>v.paused||v.interrupted)
 const routes=delayed.length?delayed:m.mosaic.routes
 const trip=routes.find(v=>v.id===tripId35)??routes.at(-1)
 $('trip35').disabled=!trip
 $('cargo35').textContent=trip?'D'+trip.animal+' · R'+trip.from+' → R'+trip.to+' · '+(trip.interrupted?'Carico perso':trip.end?(trip.failed?'Viaggio perso':'Rientro G'+trip.end):trip.paused?'Fermo da '+trip.paused+' g':'In viaggio')+' · '+(trip.delivered?'Semi già consegnati':'Semi '+trip.n)+' · Fibre '+trip.n:''
 $('trip35').onclick=()=>{
  const next=routes[(routes.indexOf(trip)+1)%routes.length]
  tripId35=next.id;$('filter35').value='-1';choose(next.to)
 }
 $('visit35').disabled=!h
 $('visit35').onclick=()=>{pause();focus=h.i;centerOn(focus);$('views').firstElementChild.click();refresh();$('show21').click()}
 const events=$('events35');events.replaceChildren()
 for(let j=c.events.length-1;j>=0&&events.childElementCount<6;j--){
  const e=c.events[j]
  if(c.sites[e.id].ended||!(e.stage===2||e.stage===3||e.before===3))continue
  const b=document.createElement('button')
  b.textContent='G'+e.day+' · R'+e.id+' · '+(e.before===3?'Ripresa':stages35[e.stage]);b.style.color=colors35[e.stage]
  b.onclick=()=>{$('filter35').value='-1';choose(e.id)};events.append(b)
 }
 $('routes35').textContent=d?'Oggi · Carovane bloccate '+d.blocked+' · Viaggi interrotti dal blocco '+d.failed+' · Razioni importate '+d.imports:'Avanza di 20 giorni per far crescere la rete commerciale.'
 const summary=w=>{
  const z=w.crisis.history.at(-1)
  return z?'G'+w.t+' · Vivi '+w.animals.length+' · Scarsità '+z.short+' · Carestia '+z.famine+' · Collasso '+z.collapsed+' · Nuovi collassi '+z.newCollapse+' · Riprese '+z.recovered:''
 }
 $('summary35').textContent=summary(m);$('comparison35').textContent=control?.crisis?'Controllo · '+summary(control):''
}
$('fork35').onclick=()=>$('fork').click()
$('day35').onclick=()=>{pause();day()}
$('ten35').onclick=()=>$('next22').click()
for(const key of ['csv35','stock35'])$(key).onclick=()=>{
 const rows=[]
 for(const w of [m,control])if(w?.crisis){
  const data=key==='csv35'?Object.values(w.crisis.sites).flatMap(s=>s.history):w.crisis.history.map((v,i)=>({day:i+1,...v}))
  for(const row of data){
   if(!rows.length)rows.push(['ramo','seme',...Object.keys(row)].join(','))
   rows.push([w===m?'prova':'controllo',w.seed,...Object.values(row)].join(','))
  }
 }
 if(rows.length)file(key+'-'+m.t+'.csv',rows.join('\n'),'text/csv')
 else $('notice35').textContent='Nessun dato da esportare. Avanza la simulazione.'
}
if(document.body.dataset.demo==='crisis'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'crisisRidge')
}
let index36=-1,phase36=1,animate36=()=>{}
function show36(){
 const a=m.archive,g=m.morph,dens=m.collective.dens,filter=$('type36').value
 for(const k of ['reuse','relics','feral','volunteer']){
  const input=$(k+'36');input.checked=g.rules[k];input.disabled=k==='relics'&&!g.rules.reuse
  input.onchange=()=>{pause();tune22(m,g.rate,g.neutral,g.cross,{...g.rules,[k]:input.checked});refresh22()}
 }
 const list=filter==='wild'?a.wild:filter==='patch'?a.seeds:filter==='resown'?a.seeds.filter(p=>p.to):filter==='ruins'?a.ruins:a.events.filter(e=>filter==='reuse'||e.saved)
 const item=list[index36]??list.at(-1),id=item?.home??item?.from
 const r=a.ruins.find(v=>v.home===id),event=r&&a.events.find(e=>e.ruin===r.id)
 const swarm=filter==='wild'?item:a.wild.findLast(v=>v.home===id&&!v.end)
 const patch=['patch','resown'].includes(filter)?item:a.seeds.findLast(v=>v.home===id&&!v.end)
 const to=patch?.to||r?.reused
 const origin=filter==='wild'?swarm?.source:['patch','resown'].includes(filter)?patch?.i:r?.i
 const target=filter==='wild'?swarm?.i:dens[to]?.i
 function select(i,phase=1){pause();index36=i;phase36=phase;show36()}
 $('type36').onchange=()=>select(-1)
 for(const [k,n] of [['prev36',-1],['next36',1]])$(k).onclick=()=>{if(item)select((list.indexOf(item)+n+list.length)%list.length)}
 for(const [j,k] of ['before36','after36','again36'].entries()){
  $(k).disabled=!r||j===2&&!event
  $(k).onclick=()=>select(list.indexOf(item),j)
 }
 const phase=r&&phase36===2&&!event?1:phase36
 $('head36').textContent=(r?['ABITATO','ROVINE','RECUPERO'][phase]:'PAESAGGIO')+' · RICOSTRUZIONE ILLUSTRATIVA'
 $('entry36').textContent=item?'R'+id+' · '+m.eco.catalog[dens[id].sp].name+' · '+(list.indexOf(item)+1)+' / '+list.length:'Nessuna registrazione in questa categoria. Avanza di 60 giorni o cambia registro.'
 const timeline=$('timeline36');timeline.replaceChildren()
 function note(day,text){const div=document.createElement('div');div.textContent='G'+day+' · '+text;timeline.append(div)}
 if(id){
  const events=[[dens[id].born,'Fondazione R'+id]]
  if(r)events.push([r.day,'Abbandono · '+r.cause])
  if(r?.buried)events.push([r.buried,'Resti scomparsi'])
  if(swarm)events.push([swarm.start,'Fuga di '+swarm.founders.length+' melari'])
  if(patch)events.push([patch.start,'Varietà spontanea V'+patch.crop])
  if(patch?.to)events.push([patch.end,'Risemina a R'+patch.to])
  if(event)events.push([event.day,'Recupero a R'+event.to])
  events.sort((x,y)=>x[0]-y[0]).forEach(v=>note(...v))
 }
 const mean=swarm?.ids.length?swarm.ids.reduce((s,j)=>s+m.herd.stock[j].traits[1],0)/swarm.ids.length:null
 $('details36').textContent=filter==='wild'&&swarm?'Nati liberi '+swarm.births+' · Vivi '+swarm.ids.length+' · Docilità alla fuga '+(100*swarm.calm).toFixed(1)+(mean!=null?' → oggi '+(100*mean).toFixed(1):' · Estinta al G'+swarm.end):
  patch&&['patch','resown'].includes(filter)?'Crescita spontanea '+patch.gain.toFixed(3)+' · '+(patch.end?'Fine G'+patch.end:'Ancora presente'):
  r?'Picco locale '+r.peak+' residenti · '+(event?'Integrità trasferita +'+event.gain.toFixed(2)+(event.saved?' · '+works32[event.saved]+' ripristinata':''):'Resti '+Math.round(r.integrity)+'%'):''
 $('founder36').disabled=!id;$('founder36').onclick=()=>{pause();lookup22(dens[id].founder)}
 $('artisan36').disabled=!event;$('artisan36').onclick=()=>{pause();lookup22(event.artisan)}
 for(const [k,i] of [['visit36',origin],['target36',target]]){
  $(k).disabled=i==null
  $(k).onclick=()=>{pause();focus=i;centerOn(i);$('views').firstElementChild.click();refresh();$('show21').click()}
 }
 const map=$('map36'),ctx=map.getContext('2d')
 map.width=W*2;map.height=H*2
 const xy=i=>[i%W*2+1,Math.floor(i/W)*2+1]
 m.cells.forEach((v,i)=>{
  const [x,y]=xy(i)
  ctx.fillStyle=v.water?'#164153':v.rim?'#535351':v.tree?'#21453c':'#18312f';ctx.fillRect(x-1,y-1,2,2)
 })
 for(const v of a.ruins){
  const [x,y]=xy(v.i)
  ctx.fillStyle=v.reused?'#78edd2':v.integrity?'#ffdc78':'#958675';ctx.fillRect(x-2,y-2,5,5)
 }
 if(origin!=null){
  const [x,y]=xy(origin)
  ctx.strokeStyle='#ff9069';ctx.lineWidth=2;ctx.strokeRect(x-6,y-6,13,13)
  if(target!=null){ctx.beginPath();ctx.moveTo(x,y);ctx.lineTo(...xy(target));ctx.stroke()}
 }
 map.onclick=ev=>{
  let best=14,which
  for(const s of a.ruins){
   const [x,y]=xy(s.i),dist=Math.hypot(x-ev.offsetX*map.width/map.clientWidth,y-ev.offsetY*map.height/map.clientHeight)
   if(dist<best){best=dist;which=s.id}
  }
  if(which){$('type36').value='ruins';select(which-1)}
 }
 $('line36').textContent=r?'Opere storiche · '+([...new Set(r.works)].map(k=>works32[k]).join(', ')||'Solo rifugio'):''
 const summary=w=>{
  const d=w.archive.history.at(-1)
  return d?'G'+w.t+' · '+w.archive.ruins.length+' siti perduti · '+d.ruins+' rovine · '+w.archive.events.length+' recuperi · '+d.wild+' melari liberi · '+d.patches+' colture spontanee':'Le prime rovine compaiono quando un insediamento perde tutta la sua integrità.'
 }
 $('summary36').textContent=summary(m);$('comparison36').textContent=control?.archive?'Controllo · '+summary(control):''
 animate36=ruins36(r,phase,swarm,patch);animate36(0)
}
$('fork36').onclick=()=>$('fork').click()
$('day36').onclick=()=>{pause();day()}
$('ten36').onclick=()=>fastForward(10)
$('sixty36').onclick=()=>fastForward(60)
for(const [key,field] of Object.entries({csv36:'ruins',wild36:'wild',seed36:'seeds',stock36:'history'}))$(key).onclick=()=>{
 const rows=[]
 for(const w of [m,control])if(w?.archive)w.archive[field].forEach((v,i)=>{
  const e=field==='ruins'&&w.archive.events.find(t=>t.ruin===v.id)
  const data=field==='ruins'?{...v,buried:v.buried||0,works:v.works.join('/'),artisan:e?.artisan||0,gain:e?.gain||0,saved:e?.saved||''}:field==='wild'?{...v,ids:v.ids.join('/'),founders:v.founders.join('/')}:field==='history'?{day:i+1,...v}:v
  if(!rows.length)rows.push(['ramo','seme',...Object.keys(data)].join(','))
  rows.push([w===m?'prova':'controllo',w.seed,...Object.values(data)].join(','))
 })
 if(rows.length)file(field+'-'+m.t+'.csv',rows.join('\n'),'text/csv')
 else $('summary36').textContent='Nessun dato da esportare. Avanza la simulazione.'
}
if(document.body.dataset.demo==='archive'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'archiveRidge')
}

let index37=-1,eventIndex37=-1,site37=-1,layer37=-1,life37=false,animate37=()=>{}
function show37(){
 const s=m.strata,g=m.morph.rules,visible=s.bones.filter(f=>f.mature&&!f.lost)
 const name=j=>m.eco.catalog[j].name
 for(const key of ['deposit37','erosion37'])$(key).checked=g[key]
 const scheduled=g.pulse37>m.t
 $('cancel37').disabled=!scheduled
 $('rules37').textContent=(scheduled?'Eruzione G'+g.pulse37+' · '+g.severity37+'% · una nuova data sostituisce la precedente.':'Nessuna eruzione in programma.')+' Tempo compresso · sedimenti ogni 6 giorni e cenere durante le eruzioni. Servono almeno 10 giorni e una copertura per formare un fossile.'
 const f=visible.find(b=>b.n===index37)??(site37<0?visible.at(-1):null)
 const key=site37>=0?site37:f?sector37(f.i):sector37(Math.floor(H/2)*W+W/2)
 const col=s.columns[key],stack=(col?.stack||[]).map(id=>s.layers[id]).reverse()
 const layer=stack.find(l=>l.id===(layer37>=0?layer37:f?.layer))||stack[0]
 const play=$('play37')
 function select(b,k=-1,l=-1){
  pause();index37=b?.n??-1;site37=k;layer37=l;show37()
 }
 $('head37').textContent=f?name(f.sp)+' · #'+f.id+' · '+(life37?'RICOSTRUZIONE':'CONSERVAZIONE '+f.quality+'%'):'NESSUN FOSSILE SELEZIONATO'
 $('entry37').textContent=f?'Morte G'+f.day+' per '+f.cause+' · sepoltura G'+f.buried+' · fossile G'+f.mature+'. Linea materna #'+f.root+'. Anatomia schematica.':'Avanza di 20 giorni o sfoglia i fossili con le frecce. I resti esposti possono scomparire.'
 const v=f&&{...phenotype(m,f,true,undefined,f.age),shape:f.shape*100,diet:f.diet*100}
 animate37=f&&life37?t=>portrait23(play,v,t):()=>{}
 if(f&&life37)animate37(0)
 else slab37(play,f,v,layer?.rock??0)
 $('life37').textContent=life37?'Reperto':'In vita'
 for(const k of ['life37','book37','visit37'])$(k).disabled=!f
 $('life37').onclick=()=>{pause();life37=!life37;show37()}
 $('book37').onclick=()=>{pause();lookup22(f.id);$('info22').scrollIntoView({block:'center'})}
 $('visit37').onclick=()=>{pause();focus=f.i;centerOn(f.i);$('views').firstElementChild.click();refresh();$('show21').click()}
 for(const [id,delta] of [['prev37',-1],['next37',1]]){
  $(id).disabled=!visible.length
  $(id).onclick=()=>select(visible[((f?visible.indexOf(f):delta<0?0:-1)+delta+visible.length)%visible.length])
 }
 const core=$('core37'),ctx=core.getContext('2d'),colors=['#896647','#bc904d','#934e40','#525261']
 const start=Math.max(0,Math.min(stack.length-9,stack.indexOf(layer)-4)),rows=stack.slice(start,start+9)
 ctx.fillStyle='#101e25';ctx.fillRect(0,0,260,164);ctx.font='12px monospace'
 const fossils=l=>l.items.map(i=>s.bones[i]).filter(b=>b.mature&&!b.lost)
 rows.forEach((l,j)=>{
  const y=j*18
  ctx.fillStyle=colors[l.rock];ctx.fillRect(0,y,103,17)
  for(let n=0;n<150;n++){
   const h=hash(l.id*197+n)
   ctx.fillStyle=h%2?'#ffffff30':'#00000030';ctx.fillRect(h%100,y+(h>>8&15),1+h%4,1)
  }
  ctx.fillStyle=l===layer?'#ffde84':'#d5e2ce'
  ctx.fillText('G'+l.day+' '+rocks37[l.rock]+' · '+fossils(l).length,111,y+13)
  if(l===layer)ctx.fillRect(0,y,4,17)
 })
 core.onclick=e=>{
  const l=rows[Math.floor(e.offsetY*164/core.clientHeight/18)]
  if(l)select(fossils(l)[0],key,l.id)
 }
 $('timeline37').textContent='Settore '+key+' · '+stack.length+' strati'+(layer?' · G'+layer.day+' · '+rocks37[layer.rock]+' · '+'resti '+layer.items.length+' · fossili '+fossils(layer).length:'')
 $('details37').textContent='Clicca una fascia per ispezionarla. Il numero indica i fossili conservati.'+(stack.length>9?' Finestra di 9 strati.':'')
 const map=$('map37'),c=map.getContext('2d')
 map.width=W*2;map.height=H*2
 m.cells.forEach((v,i)=>{c.fillStyle=v.water?'#164153':v.rim?'#535351':v.tree?'#285943':'#18312f';c.fillRect(i%W*2,Math.floor(i/W)*2,2,2)})
 for(const b of visible){
  c.fillStyle=b.cause==='catastrofe'?'#ffac53':'#8de1bc';c.fillRect(b.i%W*2,Math.floor(b.i/W)*2,3,3)
 }
 c.strokeStyle='#fff4ca';c.lineWidth=2;c.strokeRect(key%(W/10)*20,Math.floor(key/(W/10))*20,20,20)
 map.onclick=e=>{
  const i=Math.floor(e.offsetX*W/map.clientWidth)+W*Math.floor(e.offsetY*H/map.clientHeight),k=sector37(i)
  select(visible.filter(b=>sector37(b.i)===k).sort((a,b)=>Math.hypot(i%W-a.i%W,(i-a.i)/W)-Math.hypot(i%W-b.i%W,(i-b.i)/W))[0],k)
 }
 const events=s.events,event=events[eventIndex37]||events.at(-1)
 for(const [id,d] of [['back37',-1],['forward37',1]]){
  $(id).disabled=events.length<2
  $(id).onclick=()=>{pause();eventIndex37=(events.indexOf(event)+d+events.length)%events.length;show37()}
 }
 $('event37').textContent=event?'Eruzione G'+event.day:'Nessuna eruzione'
 $('loss37').textContent=(event?event.dead+' vittime · '+visible.filter(b=>b.day===event.day&&b.cause==='catastrofe').length+' fossili. Linee materne perse '+event.lost+'/'+event.roots+'. Specie estinte sul colpo · '+(event.extinct.map(name).join(', ')||'nessuna')+'. '+event.before.map((n,j)=>name(j)+' '+n+' → '+event.after[j]).join(' · ')+'. ':'')+'Arancio · vittime di eruzioni. Verde · altre morti.'
 function summary(w){
  const u=w.strata,d=u.history.at(-1)
  return 'G'+w.t+' · '+w.animals.length+' animali · '+new Set(w.animals.map(a=>a.sp)).size+' specie · '+u.bones.length+' sepolture · '+(d?.visible||0)+' fossili conservati · '+u.history.reduce((a,b)=>a+b.destroyed,0)+' fossili erosi'
 }
 $('summary37').textContent=summary(m);$('comparison37').textContent=control?.strata?'Controllo · '+summary(control):''
}
function rules37(changes){
 pause();const g=m.morph;tune22(m,g.rate,g.neutral,g.cross,{...g.rules,...changes});refresh22()
}
for(const k of ['deposit37','erosion37'])$(k).onchange=()=>rules37({[k]:$(k).checked})
$('pulse37').onclick=()=>{
 pause();pulse37(m,clip(Math.round(+$('severity37').value),0,100),clip(Math.round(+$('delay37').value),1,500));eventIndex37=-1;refresh22()
}
$('cancel37').onclick=()=>rules37({pulse37:0})
$('fork37').onclick=()=>$('fork').click()
$('day37').onclick=()=>{pause();day()}
$('twenty37').onclick=()=>fastForward(20)
$('sixty37').onclick=()=>fastForward(60)
for(const [id,bones] of [['csv37',true],['stock37',false]])$(id).onclick=()=>{
 const rows=[bones?'prova,id,specie,linea,cella,morte,causa,strato,sepoltura,qualita,fossile,erosione':'prova,strato,settore,giorno,roccia,resti,fossili_conservati,erosione']
 for(const w of [m,control])if(w?.strata){
  const s=w.strata,tag=w===m?'esperimento':'controllo'
  if(bones)for(const f of s.bones)rows.push([tag,f.id,f.sp,f.root,f.i,f.day,f.cause,f.layer,f.buried,f.quality,f.mature||'',f.lost||''].join(','))
  else for(const l of s.layers.slice(1))rows.push([tag,l.id,l.key,l.day,rocks37[l.rock],l.items.length,l.items.filter(n=>s.bones[n].mature&&!l.lost).length,l.lost||''].join(','))
 }
 file((bones?'resti-':'strati-')+m.t+'.csv',rows.join('\n'),'text/csv')
}
if(document.body.dataset.demo==='strata'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'strataRidge')
}
$('events37').onclick=()=>{
 const rows=['prova,giorno,intensita,specie,prima,dopo,estinta,linee_totali_prima,linee_totali_perse']
 for(const w of [m,control])if(w?.strata)for(const e of w.strata.events)e.before.forEach((n,j)=>{
  rows.push([w===m?'esperimento':'controllo',e.day,e.severity,j,n,e.after[j],+e.extinct.includes(j),e.roots,e.lost].join(','))
 })
 file('eruzioni-'+m.t+'.csv',rows.join('\n'),'text/csv')
}

let from38=0,to38=-1,cell38=-1,entry38=-1
const habitat38=['bacino','fiume','ghiaccio','neve','bosco','arido','prato','cenere']
function notebook38(fs,a,b,point){
 const p=m.planet,notes=p.notes??=[],list=$('notes38'),field=$('note38')
 const index=list.selectedIndex
 list.replaceChildren(...notes.map(n=>new Option('G'+n.day+' · '+n.i+' · '+n.text.slice(0,20))))
 list.selectedIndex=index>=0&&index<notes.length?index:notes.length-1
 function read(){
  const n=notes[list.selectedIndex],j=n?fs.findIndex(f=>f.day===n.day):-1
  $('read38').disabled=j<0
  $('memo38').textContent=n?n.text+(j<0?' · Epoca assente nella cronologia corrente.':''):''
  $('read38').onclick=()=>{pause();cell38=n.i;to38=j;show38()}
 }
 list.onchange=read;read()
 field.onfocus=pause
 $('add38').onclick=()=>{
  const text=field.value.trim()
  if(!text)return
  pause();notes.push({i:point,day:b.day,text});if(m.divergence)award40(m);field.value='';list.selectedIndex=-1;show38()
 }
 const key=$('measure38').value,ref=control?.planet?.frames??[],canvas=$('trend38'),c=canvas.getContext('2d')
 const values=[...fs,...ref].map(f=>f[key]),min=Math.min(...values),max=Math.max(...values)
 const x=f=>8+984*f.day/Math.max(1,fs.at(-1).day),y=f=>max===min?40:68-56*(f[key]-min)/(max-min)
 c.fillStyle='#0b1d25';c.fillRect(0,0,1000,80)
 for(let j=0;j<fs.length;j++){
  const f=fs[j]
  c.fillStyle=['#203c36','#21405a','#235056','#52372b'][f.era]
  c.fillRect(x(f),0,Math.max(2,(fs[j+1]?x(fs[j+1]):992)-x(f)),80)
 }
 for(const series of [ref,fs]){
  c.beginPath();c.strokeStyle=series===ref?'#beb2eb':'#88efd8';c.lineWidth=2
  for(const f of series)c.lineTo(x(f),y(f))
  c.stroke()
 }
 for(const f of [a,b]){
  c.fillStyle=f===a?'#ffcd70':'#f3ffff';c.fillRect(x(f)-1,0,2,80);c.fillRect(x(f)-4,y(f)-4,8,8)
 }
 $('range38').textContent='G0–G'+fs.at(-1).day+' · min '+min+' · max '+max+' · A '+a[key]+' · B '+b[key]+(ref.length?' · lilla controllo':'')+' · clic per scegliere B'
 $('measure38').onchange=()=>notebook38(fs,a,b,point)
 canvas.onclick=e=>{
  pause();const d=e.offsetX*1000/canvas.clientWidth
  to38=fs.reduce((best,f,j)=>Math.abs(x(f)-d)<Math.abs(x(fs[best])-d)?j:best,0);show38()
 }
}

function show38(){
 const p=m.planet,g=m.morph.rules,fs=p.frames,last=fs.length-1
 const a=fs[from38]||fs[0],b=fs[to38]||fs[last],mode=$('mode38').selectedIndex
 const point=cell38>=0?cell38:p.vents.at(-1)?.i??Math.floor(H/2)*W+Math.floor(W/2)
 const signed=n=>n>0?'+'+n:String(n)
 function pick(id,list,k,fn){
  const el=$(id)
  el.replaceChildren(...list.map((s,j)=>new Option(s,j)))
  el.selectedIndex=k;el.onchange=()=>{pause();fn(el.selectedIndex);show38()}
 }
 for(const id of ['drift38','level38','climate38']){
  $(id).value=g[id];$(id).onchange=()=>rules37({[id]:+$(id).value})
 }
 $('volcano38').checked=g.volcano38;$('volcano38').onchange=()=>rules37({volcano38:$('volcano38').checked})
 $('status38').textContent='G'+m.t+' · '+eras38[p.era]+' · livello '+signed(p.sea)+' m · prossimo aggiornamento G'+(m.t+6-m.t%6)+(g.vent38>m.t?' · eruzione locale G'+g.vent38+' nella cella '+g.point38:' · tempo geologico compresso')
 $('legend38').textContent=['▲ Vulcano · bianco neve · azzurro ghiaccio',p.plates.length===1?'Placca singola · nessun margine interno':p.plates.length+' placche · frecce di deriva · margini chiari','Rispetto ad A · arancio sollevamento · blu abbassamento','Turchese ghiaccio · bianco neve'][mode]
 const labels=fs.map(f=>'G'+f.day+' · '+eras38[f.era])
 pick('from38',labels,fs.indexOf(a),j=>from38=j)
 pick('to38',labels,fs.indexOf(b),j=>to38=j)
 function change(fn){return ()=>{pause();fn();show38()}}
 $('mode38').onchange=change(()=>{})
 $('swap38').onclick=change(()=>{from38=fs.indexOf(b);to38=fs.indexOf(a)})
 $('last38').onclick=change(()=>{to38=entry38=-1})
 for(const [id,f,tag] of [['left38',a,'A'],['right38',b,'B']]){
  $(tag.toLowerCase()+'38').textContent=tag+' · '+f.temp+' °C'
  chart38($(id),f,a,mode,point,p.vents)
  $('info'+tag+'38').textContent='Livello '+signed(f.sea)+' m · terra '+f.land+' · ghiaccio '+f.ice+' · bosco '+f.forest+' · fauna '+f.alive+' · fossili '+f.fossils
  $(id).onclick=e=>{pause();cell38=Math.floor(e.offsetX*W/$(id).clientWidth)+W*Math.floor(e.offsetY*H/$(id).clientHeight);show38()}
 }
 const desc=f=>{const t=tile38(f,point);return habitat38[t.type]+' · '+t.z+' m · placca '+(t.plate+1)}
 $('point38').textContent='X '+point%W+' · Y '+Math.floor(point/W)+' · '+desc(b)
 section38($('profile38'),a,b,point)
 $('profile38').onclick=e=>{pause();cell38=Math.floor(point/W)*W+Math.round(e.offsetX*(W-1)/$('profile38').clientWidth);show38()}
 const transitions=fs.filter((f,j)=>!j||tile38(f,point).type!==tile38(fs[j-1],point).type||tile38(f,point).plate!==tile38(fs[j-1],point).plate)
 $('path38').replaceChildren(...transitions.reverse().map(f=>{const div=document.createElement('div');div.textContent='G'+f.day+' · '+desc(f);return div}))
 $('fire38').disabled=!!m.cells[point].rim
 $('fire38').textContent=g.vent38>m.t?'Annulla eruzione':'Eruzione qui · G'+(m.t+1)
 if(g.vent38>m.t)$('fire38').disabled=false
 $('fire38').onclick=()=>rules37(g.vent38>m.t?{vent38:0,point38:-1}:{vent38:m.t+1,point38:point})
 $('visit38').onclick=()=>{pause();focus=point;centerOn(point);$('views').firstElementChild.click();refresh();$('show21').click()}
 $('dig38').onclick=()=>{pause();site37=sector37(point);layer37=index37=-1;show37();$('lab37').scrollIntoView({block:'center'})}
 $('diff38').textContent='B − A · terra '+signed(b.land-a.land)+' celle · ghiaccio '+signed(b.ice-a.ice)+' · bosco '+signed(b.forest-a.forest)+' · animali '+signed(b.alive-a.alive)+' · fossili '+signed(b.fossils-a.fossils)+' · quota del sito '+signed(tile38(b,point).z-tile38(a,point).z)+' m'
 notebook38(fs,a,b,point)
 const filter=$('filter38')
 if(m.range&&filter.length===5)filter.add(new Option('Biogeografia'))
 if(!m.range&&filter.length===6){if(filter.selectedIndex===5)filter.selectedIndex=0;filter.remove(5)}
 const waves=m.range?waves39(m):[]
 const topic=filter.selectedIndex,entries=[]
 function add(j,k,title,text,site=-1){
  if(!topic||topic===k)entries.push({j,title:'G'+fs[j].day+' · '+title,text,site})
 }
 const events=new Map(p.events.map(e=>[e.day,e])),pulses=new Map(m.strata.events.map(e=>[e.day,e]))
 fs.forEach((f,j)=>{
  const e=events.get(f.day),v=pulses.get(f.day),old=fs[j-1]
  if(!j||e)add(j,1,!e?'Origine':e.change?'Era '+eras38[f.era]:e.delta<0?'Regressione':e.delta>0?'Trasgressione':'Bacini',eras38[f.era]+' · media '+f.temp+' °C · livello '+signed(f.sea)+' m · '+f.ice+' celle glaciali.'+(e?' Tra due rilievi sono emerse '+e.emerged+' celle e ne sono state sommerse '+e.flooded+', inclusi gli spostamenti dei fiumi.':' Il rilievo iniziale è il riferimento per i confronti.'))
  if(e)add(j,2,e.vent>=0?'Eruzione locale':'Tettonica',e.raised+' celle in sollevamento e '+e.rift+' in distensione oltre 5 m per passo. Quota massima '+f.zmax+' m. '+(e.vent>=0?'Cono nella cella '+e.vent+'. ':'')+'Spostamenti forzati '+e.moved+', morti dirette '+e.dead+'.',e.vent)
  const names=f.count.map((n,k)=>m.eco.catalog[k].name+' '+n+(old?.count[k]&&!n?' (scomparsa)':'')).join(' · ')
  add(j,3,v?'Catastrofe globale':old&&f.count.some((n,k)=>old.count[k]&&!n)?'Scomparsa':'Fauna',names+(v?'. Vittime immediate '+v.dead+', linee materne perdute '+v.lost+'.':''))
  if(m.divergence){
   const snapshot=m.divergence.history.find(v=>v.day===f.day)
   if(snapshot)for(const l of snapshot.labels)if(l.confirmed)add(j,3,'Speciazione teorica',m.eco.catalog[l.sp].name+' · nessun collegamento compatibile tra i gruppi dal G'+l.since+' nei censimenti degli adulti · '+l.parts.map(part=>part.map(u=>'T'+(u+1)).join('+')).join(' / ')+'.')
  }
  if(m.range&&j){
   const d=m.range.history[f.day-1],prev=m.range.history[old.day-1],flock=waves.filter(e=>e.day===f.day)
   const top=flock.sort((a,b)=>b.ids.length-a.ids.length)[0]
   add(j,5,'Biogeografia',d.bridges+' percorsi aperti, '+d.sheltered+' animali nei rifugi. Dal G'+old.day+' al G'+f.day+' · transiti '+(d.crossings-(prev?.crossings||0))+' · primi contatti '+(d.contacts-(prev?.contacts||0))+' · nascite miste '+(d.mix-(prev?.mix||0))+'.'+(top?' Gruppo più numeroso · '+m.eco.catalog[top.sp].name+', '+top.ids.length+' individui da T'+(top.u+1)+' verso '+top.dir+'.':''),top?.i??-1)
  }
  add(j,4,'Archivio materiale',f.fossils+' fossili conservati · '+f.sites+' siti abbandonati cumulativi.'+(old?' Variazione netta dei fossili '+signed(f.fossils-old.fossils)+'.':''))
 })
 entries.sort((x,y)=>y.j-x.j)
 const chosen=entries.findIndex(e=>e.j===entry38)
 const active=entries[Math.max(0,chosen)]
 function describe(item){
  $('text38').textContent=item?.text||'In attesa del primo aggiornamento geologico.'
  $('jump38').disabled=!item
  $('jump38').onclick=change(()=>{entry38=to38=item.j;from38=Math.max(0,item.j-1);if(item.site>=0)cell38=item.site})
 }
 const menu=$('entry38')
 menu.replaceChildren(...entries.map((e,j)=>new Option(e.title,j)))
 menu.selectedIndex=entries.indexOf(active);describe(active)
 menu.onchange=()=>{pause();describe(entries[menu.selectedIndex])}
 $('filter38').onchange=change(()=>entry38=-1)
 const ref=control?.planet?.frames.find(f=>f.day===b.day)
 $('control38').textContent=ref?'Controllo G'+ref.day+' · terra '+ref.land+' · ghiaccio '+ref.ice+' · fauna '+ref.alive+' · fossili '+ref.fossils:''
 $('local38').onclick=()=>{
  const rows=['giorno,cella,placca,quota_m,ambiente']
  for(const f of fs){const t=tile38(f,point);rows.push([f.day,point,t.plate+1,t.z,habitat38[t.type]].join(','))}
  file('sito-'+point+'.csv',rows.join('\n'),'text/csv')
 }
}
$('fork38').onclick=()=>$('fork').click()
for(const [id,n] of [['six38',6],['thirty38',30],['full38',96]])$(id).onclick=()=>fastForward(n)
$('csv38').onclick=()=>{
 const rows=['prova,giorno,era,livello_m,temperatura,terra,ghiaccio,bosco,quota_max,animali,fossili,rovine,emerse,sommerse,sollevate,distese,cono,trasferiti,morti_dirette']
 for(const w of [m,control])if(w?.planet)for(const f of w.planet.frames){
  const e=w.planet.events.find(v=>v.day===f.day)
  rows.push([w===m?'esperimento':'controllo',f.day,eras38[f.era],f.sea,f.temp,f.land,f.ice,f.forest,f.zmax,f.alive,f.fossils,f.sites,e?.emerged,e?.flooded,e?.raised,e?.rift,e?.vent>=0?e.vent:'',e?.moved,e?.dead].join(','))
 }
 file('epoche-'+m.t+'.csv',rows.join('\n'),'text/csv')
}
if(document.body.dataset.demo==='planet'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'planetRidge')
}

let epoch39=-1,event39=-1
$('geography').addEventListener('change',()=>{const v=$('geography').value;$('preLabel40').hidden=!/^(guide|herb|tree|museum|div)/.test(v);$('countLabel39').hidden=!/^(guide|herb|tree|museum|div|range)/.test(v)})
function waves39(w){
 const groups=new Map(),dirs=['E','SE','S','SO','O','NO','N','NE']
 for(const e of w.range.journeys){
  if(!e.span)continue
  const dx=e.i%W-e.from%W,dy=Math.floor(e.i/W)-Math.floor(e.from/W)
  const dir=dirs[(8+Math.round(Math.atan2(dy,dx)*4/Math.PI))%8],u=w.culture.zone[e.from]
  if(u<0)continue
  const day=Math.ceil(e.day/6)*6,key=[day,e.sp,u,dir].join('/')
  if(!groups.has(key))groups.set(key,{day,u,dir,sp:e.sp,i:e.i,ids:[]})
  groups.get(key).ids.push(e.id)
 }
 return [...groups.values()].filter(e=>e.ids.length>=3&&e.day<=w.t)
}

function show39(){
 const h=m.range,p=m.planet,g=m.morph.rules,fs=p.frames,idx=epoch39<0?fs.length-1:Math.min(epoch39,fs.length-1),f=fs[idx],n=p.plates.length
 $('scale39').textContent=W+' × '+H+' · '+(n===1?'1 placca · interno stabile':n+' placche')+(h.choice?' · scelta manuale':' · scala automatica')
 for(const id of ['seek39','travel39']){
  $(id).checked=g[id];$(id).onchange=()=>rules37({[id]:$(id).checked})
 }
 function choose(fn){return ()=>{pause();fn();show39()}}
 $('prev39').disabled=!idx;$('next39').disabled=idx===fs.length-1
 $('prev39').onclick=choose(()=>epoch39=idx-1);$('next39').onclick=choose(()=>epoch39=idx+1)
 $('now39').onclick=choose(()=>epoch39=-1)
 $('date39').textContent='G'+f.day+' · '+eras38[f.era]
 const type=$('type39').selectedIndex,rows=[h.links,h.journeys.filter(e=>e.path),h.journeys.filter(e=>!e.path),h.contacts,h.mix,waves39(m)][type]
 const select=$('record39'),zone=k=>'T'+(k+1),route=e=>zone(e.u)+' → '+zone(e.v)
 select.replaceChildren(...rows.map((e,j)=>new Option('G'+e.day+' · '+(e.ids?zone(e.u)+' '+e.dir+' × '+e.ids.length:e.id?'#'+e.id:route(e)),j)))
 const slot=event39<0?rows.length-1:Math.min(event39,rows.length-1),e=rows[slot]
 select.selectedIndex=slot
 $('type39').onchange=choose(()=>event39=-1)
 const frameAt=day=>fs.findLastIndex(t=>t.day<=day)
 select.onchange=choose(()=>{event39=select.selectedIndex;epoch39=frameAt(rows[event39].day)})
 const position=e=>e.i??e.path[Math.floor(e.path.length/2)]
 const empty=['Nessun ponte registrato. Le terre iniziali con almeno 24 celle sono '+h.zones.length+'.','Nessun passaggio completato.','Nessun animale ha ancora raggiunto la soglia di '+Math.ceil(H*.1)+' celle dalla nascita o dal primo censimento.','Nessun incontro fra origini materne distinte.','Nessuna nascita da genitori di origini materne diverse.','Servono almeno tre individui della stessa specie e terra di partenza con lo stesso orientamento in sei giorni.']
 let info=empty[type]
 if(e){
  const who=e.id?m.eco.catalog[e.sp].name+' #'+e.id+' · ':''
  info='G'+e.day+' · '+who+[
   route(e)+' · percorso di '+(e.path?.length-1)+' passi · '+(e.end?'chiuso al G'+e.end:'ancora percorribile'),
   route(e)+(e.forced?' · con evacuazione forzata':' · senza evacuazione forzata'),
   e.span+' celle dalla posizione iniziale, misurate sulla griglia a otto direzioni.',
   'Incontro con #'+e.other+' · origini '+zone(e.u)+' e '+zone(e.v)+'.',
   'Origini materne dei genitori · '+zone(e.u)+' e '+zone(e.v)+'.',
   e.ids?m.eco.catalog[e.sp].name+' · '+e.ids.length+' individui da '+zone(e.u)+' verso '+e.dir+' in sei giorni. La direzione comune non dimostra coordinamento.':''
  ][type]
 }
 $('info39').textContent=info
 $('gene39').disabled=!e?.id;$('jump39').disabled=!e
 $('gene39').onclick=()=>{pause();lookup22(e.id);$('info22').scrollIntoView({block:'center'})}
 function atlas(i,k){
  pause();cell38=i;to38=k;from38=Math.max(0,k-1);show38();$('lab38').scrollIntoView({block:'center'})
 }
 $('jump39').onclick=()=>atlas(position(e),frameAt(e.day))
 const map=$('map39'),ctx=map.getContext('2d'),base=document.createElement('canvas')
 chart38(base,f,f,0,e&&e.day<=f.day?position(e):Math.floor(H/2)*W+Math.floor(W/2),p.vents)
 map.width=W*3;map.height=H*3;ctx.imageSmoothingEnabled=false;ctx.drawImage(base,0,0,W*3,H*3)
 const x=i=>i%W*3+1,y=i=>Math.floor(i/W)*3+1
 ctx.fillStyle='#57ffca'
 for(const i of f.havens)ctx.fillRect(x(i)-1,y(i)-1,3,3)
 function line(path,color){
  ctx.beginPath();for(const i of path)ctx.lineTo(x(i),y(i))
  ctx.strokeStyle='#1b1b2b';ctx.lineWidth=5;ctx.stroke()
  ctx.strokeStyle=color;ctx.lineWidth=3;ctx.stroke()
 }
 for(const l of h.links)if(l.day<=f.day&&(!l.end||l.end>f.day))line(l.path,'#ffde72')
 for(const l of h.journeys)if(l.path&&l.day<=f.day&&l.day>f.day-6)line(l.path,'#ff8573')
 const centers={}
 m.culture.zone.forEach((v,i)=>{
  if(v<0)return
  const c=centers[v]??=[0,0,0];c[0]+=x(i);c[1]+=y(i);c[2]++
 })
 ctx.textAlign='center';ctx.font='bold '+Math.round(W*.084)+'px monospace'
 for(const k of h.zones){
  const [a,b,n]=centers[k]
  ctx.strokeStyle='#112531';ctx.lineWidth=4;ctx.strokeText(zone(k),a/n,b/n)
  ctx.fillStyle='#fff7da';ctx.fillText(zone(k),a/n,b/n)
 }
 map.onclick=ev=>atlas(Math.floor(ev.offsetX*W/map.clientWidth)+W*Math.floor(ev.offsetY*H/map.clientHeight),idx)
 function summary(w){
  const d=w.range.history[f.day-1]
  return d?d.bridges+' ponti attivi · '+d.refuges+' celle rifugio · '+d.sheltered+' animali al riparo · '+d.far+' distanti almeno '+Math.ceil(H*.1)+' celle dall’origine.':'Censimento iniziale · '+h.zones.length+' terre di almeno 24 celle.'
 }
 $('stats39').textContent='Carta G'+f.day+' · '+summary(m)
 $('control39').textContent=control?.range?'Controllo · '+summary(control):''
 const d=h.history.at(-1)
 $('balance39').textContent='Archivio fino al G'+m.t+' · '+h.links.length+' percorsi · '+(d?.crossings||0)+' transiti · '+h.contacts.length+' primi contatti · nascite miste '+h.mix.length+' · '+h.journeys.filter(l=>!l.path).length+' grandi spostamenti'
}
$('fork39').onclick=()=>$('fork').click()
for(const [id,n] of [['six39',6],['ice39',42],['summer39',48]])$(id).onclick=()=>{epoch39=-1;fastForward(n)}
$('demo39').onclick=()=>{
 $('seed').value=9;$('map').selectedIndex=1;$('count39').value=0
 launchReserve(9,1,4,m.guide?'guideIsles':m.herb?'herbIsles':m.tree?'treeIsles':m.museum?'museumIsles':m.divergence?'divIsles':'rangeIsles')
}
for(const id of ['events39','csv39'])$(id).onclick=()=>{
 const events=id==='events39',rows=[events?'prova,tipo,giorno,fine,id,specie,origine,destinazione_o_seconda_origine,altro_id,cella,forzato,distanza,percorso':'prova,giorno,ponti,celle_rifugio,ospiti,distanti,transiti,contatti,nascite_miste']
 for(const w of [m,control])if(w?.range){
  const h=w.range,label=w===m?'esperimento':'controllo'
  if(events){
   for(const [kind,list] of [['ponte',h.links],['transito',h.journeys],['contatto',h.contacts],['nascita',h.mix]])
    for(const e of list)rows.push([label,e.span?'spostamento':kind,e.day,e.end||'',e.id,e.sp,e.u==null?'':e.u+1,e.v==null?'':e.v+1,e.other,e.i,e.forced,e.span,e.path?.join(' ')].join(','))
   for(const e of waves39(w))rows.push([label,'gruppo_'+e.dir,e.day,'',e.ids.join(' '),e.sp,e.u+1,'','',e.i,'','',''].join(','))
  }else for(const d of h.history)rows.push([label,d.day,d.bridges,d.refuges,d.sheltered,d.far,d.crossings,d.contacts,d.mix].join(','))
 }
 file((events?'rotte-':'biogeografia-')+m.t+'.csv',rows.join('\n'),'text/csv')
}
if(document.body.dataset.demo==='range'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'rangeRidge')
}

let pairKey40='',attempt40=-1
function show40(){
 const d=m.divergence,g=m.morph.rules,h=d.history,latest=h.at(-1),key=e=>[e.sp,e.u,e.v].join('/'),pct=x=>(x*100).toFixed(1)+'%'
 for(const id of ['barrier40','sterility40']){
  $(id).value=g[id];$(id).onchange=()=>rules37({[id]:+$(id).value})
 }
 $('intro40').textContent=d.epochs+' generazioni simulate prima di G0 · '+d.trials.length+' tentativi'
 const pairs=$('pair40'),dict=new Map()
 for(const f of h)for(const e of f.pairs)dict.set(key(e),e)
 const pairName=e=>m.eco.catalog[e.sp].name+' · T'+(e.u+1)+' / T'+(e.v+1)
 pairs.replaceChildren(...Array.from(dict,([k,e])=>new Option(pairName(e),k)))
 if(dict.has(pairKey40))pairs.value=pairKey40
 pairs.onchange=()=>{pause();pairKey40=pairs.value;show40()}
 const seq=h.map(f=>f.pairs.find(e=>key(e)===pairs.value)),current=seq.at(-1)
 const chart=$('graph40').getContext('2d')
 chart.fillStyle='#0a1c24';chart.fillRect(0,0,320,80)
 chart.font='10px monospace'
 for(const z of [0,.5,1]){
  const y=72-64*z
  chart.fillStyle='#284648';chart.fillRect(34,y,280,1);chart.fillStyle='#b8cfbd';chart.fillText(z*100+'%',2,y+3)
 }
 let prev=null
 seq.forEach((v,j)=>{
  if(!v){prev=null;return}
  const x=36+275*j/Math.max(1,seq.length-1),y=72-64*v.gap
  if(prev){chart.beginPath();chart.moveTo(...prev);chart.lineTo(x,y);chart.strokeStyle='#52dbc1';chart.lineWidth=2;chart.stroke()}
  chart.fillStyle='#ffdc78';chart.fillRect(x-2,y-2,4,4);prev=[x,y]
 })
 $('gap40').textContent=current?'G'+latest.day+' · distanza '+pct(current.gap)+' · campioni '+current.n+' e '+current.k+(seq[0]?' · G0 '+pct(seq[0].gap):''):dict.size?'Gruppo assente all’ultimo censimento.':'Una sola terra di origine per specie. Per confrontare popolazioni scegli la prova sulle isole.'
 const mixed=e=>e.u!==e.v&&e.u>=0&&e.v>=0
 const rows=d.trials.filter([mixed,()=>true,e=>e.result==='barriera',e=>e.result==='ipofertilità',e=>e.born][$('filter40').selectedIndex])
 const box=$('trial40')
 box.replaceChildren(...rows.map((e,j)=>new Option('G'+e.day+' · '+e.mother+' × '+e.father,j)))
 box.selectedIndex=attempt40<0?rows.length-1:Math.min(rows.length-1,attempt40)
 $('filter40').onchange=()=>{pause();attempt40=-1;show40()}
 box.onchange=()=>{pause();attempt40=box.selectedIndex;show40()}
 const e=rows[box.selectedIndex],c=$('dna40').getContext('2d')
 c.fillStyle='#0a1c24';c.fillRect(0,0,320,65)
 const child=e?.born&&Object.values(m.book).find(r=>r.day===e.day&&r.parent===e.mother&&r.father===e.father)
 for(const [id,n] of [['mom40',e?.mother],['dad40',e?.father],['child40',child?.id]]){
  $(id).disabled=!n;$(id).onclick=()=>{pause();lookup22(n);$('info22').scrollIntoView({block:'center'})}
 }
 c.fillStyle='#cddeca';c.font='11px monospace'
 if(!e){
  c.fillText('In attesa di un tentativo',15,36)
  $('outcome40').textContent='Il filtro «Tutti» include gli accoppiamenti interni.'
 }else{
  const x=m.book[e.mother],y=m.book[e.father]
  ;[x,y].forEach((r,k)=>{
   c.fillStyle='#cbe5db';c.fillText(k?'P':'M',6,18+k*30)
   r.mark40.forEach((s,l)=>Array.from(s,(v,i)=>{
    const a=20+i*19+Math.floor(i/5)*4,b=5+k*30+l*12
    c.fillStyle=v==='1'?'#ffcd72':'#409f9a';c.fillRect(a,b,17,10)
    c.fillStyle=v==='1'?'#fff0af':'#86ddd5';c.fillRect(a,b,17,2)
   }))
  })
  $('outcome40').textContent=m.eco.catalog[e.sp].name+' · distanza '+pct(e.d)+' · compatibilità '+pct(e.accept)+' · fertilità congiunta '+pct(e.fertile)+' · '+e.result+' · nati '+e.born+(child?' · fertilità potenziale del primo figlio '+pct(fertility40(child,g)):'')
 }
 if(current)$('gap40').textContent+=' · saggio virtuale su '+current.tested+' coppie adulte · esito atteso '+(current.expected==null?'non stimabile':pct(current.expected))
 const candidate=d.candidates.at(-1)
 $('candidate40').textContent=candidate?'G'+candidate.day+' · '+pairName(candidate)+' · separazione candidata dopo '+candidate.attempts+' tentativi.':'Nessuna separazione candidata. Una grande distanza da sola non basta.'
 const split=latest.labels.find(l=>l.confirmed)
 if(split)$('candidate40').textContent='G'+latest.day+' · '+m.eco.catalog[split.sp].name+' · gruppi riproduttivi separati dal G'+split.since+' · '+split.parts.map(part=>part.map(n=>'T'+(n+1)).join('+')).join(' / ')+'.'
 else if(d.splits.length)$('candidate40').textContent+=' Ultima separazione teorica al G'+d.splits.at(-1).day+'.'
 function total(w){
  const t=w.divergence.trials.filter(mixed)
  return 'G'+w.t+' · tentativi misti '+t.length+' · barriere '+t.filter(e=>e.result==='barriera').length+' · ipofertilità '+t.filter(e=>e.result==='ipofertilità').length+' · figli misti '+w.range.mix.length+' · candidati '+w.divergence.candidates.length+' · scissioni teoriche '+w.divergence.splits.length
 }
 $('summary40').textContent=total(m);$('control40').textContent=control?.divergence?'Controllo · '+total(control):''
}
$('demo40').onclick=()=>{$('epochs40').value=24;$('demo39').click()}
$('strong40').onclick=()=>{
 $('epochs40').value=64;$('demo39').click();rules37({barrier40:250,sterility40:100})
}
$('fork40').onclick=()=>$('fork').click()
$('six40').onclick=()=>fastForward(6)
$('sixty40').onclick=()=>fastForward(60)
for(const id of ['data40','export40'])$(id).onclick=()=>{
 const gaps=id==='data40',rows=[gaps?'prova,giorno,specie,terra_a,terra_b,n_a,n_b,distanza,coppie_virtuali,probabilita_media':'prova,giorno,specie,madre,padre,terra_a,terra_b,distanza,compatibilita,fertilita,esito,nati']
 for(const w of [m,control])if(w?.divergence){
  const label=w===m?'esperimento':'controllo',d=w.divergence
  if(gaps)for(const f of d.history)for(const e of f.pairs)rows.push([label,f.day,e.sp,e.u+1,e.v+1,e.n,e.k,e.gap,e.tested,e.expected].join(','))
  else for(const e of d.trials)rows.push([label,e.day,e.sp,e.mother,e.father,e.u+1,e.v+1,e.d,e.accept,e.fertile,e.result,e.born].join(','))
 }
 file((gaps?'distanze-':'incroci-')+m.t+'.csv',rows.join('\n'),'text/csv')
}
initGallery40()
if(document.body.dataset.demo==='div'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'divRidge')
}

let taxon41=0,day41=-1,stone41=false,walk41=true,animate41=()=>{}
function ancestry41(s,t){
 const cv=$('tree41'),c=cv.getContext('2d'),hits=[]
 c.fillStyle='#0b1c25';c.fillRect(0,0,320,172)
 c.textAlign='center';c.font='12px monospace'
 function arc(x,y,a,b){
  c.strokeStyle='#58938b';c.beginPath();c.moveTo(x,y);c.lineTo((x+a)/2,y);c.lineTo((x+a)/2,b);c.lineTo(a,b);c.stroke()
 }
 function node(x,y,label,color,fn){
  const w=Math.min(298,Math.max(58,8*label.length+12))
  c.fillStyle='#183f42';c.fillRect(x-w/2,y-9,w,18);c.strokeStyle=color;c.strokeRect(x-w/2,y-9,w,18)
  c.fillStyle=color;c.fillText(label,x,y+4,w-4)
  hits.push({x,y,w,fn})
 }
 if(!$('treeMode41').selectedIndex){
  function branch(id,depth,y){
   const r=m.book[id],x=43+depth*112
   if(depth<2)for(const [k,v] of [[r.parent,-1],[r.father,1]])if(k){
    const Y=y+v*42/(depth+1)
    arc(x,y,x+112,Y);branch(k,depth+1,Y)
   }
   node(x,y,(r.sex==='F'?'♀':'♂')+' #'+id,depth?r.sex==='F'?'#ffabab':'#97dcf9':'#ffce70',()=>{lookup22(id);$('info22').scrollIntoView({block:'center'})})
  }
  branch(s.id,0,86)
  const r=m.book[s.id]
  if(!r.parent){
   c.fillStyle='#b8daca';c.fillText('Fondatore',194,77);c.fillText('Ascendenza ignota',194,98)
  }
  $('legend41').textContent='Esemplare, genitori e nonni. Seleziona un individuo per aprire il registro.'
 }else{
  const snapshot=m.divergence.history.findLast(f=>f.day<=s.day)
  const tag=snapshot.labels.find(l=>l.sp===t.sp&&l.confirmed)
  const parts=tag?.parts||[]
  const jump=()=>{to38=s.frame;cell38=s.i;show38();$('lab38').scrollIntoView({block:'center'})}
  if(parts.length){
   parts.forEach((xs,k)=>{
    const y=12+(k+.5)*148/parts.length
    arc(42,86,217,y)
    node(217,y,xs.map(n=>'T'+(n+1)).join('+'),'#85e2d0',jump)
   })
  }else{
   c.fillStyle='#b8daca';c.fillText('Nessuna scissione',205,81);c.fillText('al G'+snapshot.day,205,100)
  }
  node(42,86,'S'+(t.sp+1),'#ffce70',jump)
  $('legend41').textContent=tag?'Separazione teorica dal G'+tag.since+'. I rami indicano origini materne senza collegamenti compatibili.':'Saggio degli adulti al G'+snapshot.day+'. Le origini possono tornare compatibili.'
 }
 cv.onclick=e=>{
  pause();const x=e.offsetX*320/cv.clientWidth,y=e.offsetY*172/cv.clientHeight
  hits.find(p=>Math.abs(p.x-x)<=p.w/2&&Math.abs(p.y-y)<=10)?.fn()
 }
}
function plate41(t,s,subtitle){
 const cv=document.createElement('canvas'),c=cv.getContext('2d')
 cv.width=1240;cv.height=856;c.imageSmoothingEnabled=false
 c.fillStyle='#0d2329';c.fillRect(0,0,1240,856)
 c.strokeStyle='#a68654';c.strokeRect(18,18,1204,820);c.strokeRect(23,23,1194,810)
 function label(text,x,y,size,color='#b5dbce',font='monospace',limit=1140){
  c.fillStyle=color;c.font=size+'px '+font;c.fillText(text,x,y,limit)
 }
 label('ECOTONO    /    MUSEO DI STORIA NATURALE     ·     SEME '+m.seed+'     ·     S'+(t.sp+1),52,66,21)
 label(t.name,50,128,'italic 48','#ffda90','Georgia')
 label(m.eco.catalog[t.sp].name+'   /   G'+s.day,842,119,24,'#ffda90','monospace',345)
 c.drawImage($('art41'),52,162,528,336);c.drawImage($('map41'),618,162,560,350)
 label(subtitle,52,540,17,'#ffe7b2','monospace',533)
 label($('region41').textContent,619,540,17,'#ffe7b2','monospace',555)
 c.drawImage($('plot41'),52,566,528,102);c.drawImage($('tree41'),698,560,416,224)
 label('G0 – G'+m.t+'   /   Popolazione'+(control?.museum?.records[t.sp]?' e controllo':''),52,702,17)
 label('Picco '+t.peak+' al G'+t.peakDay+'   /   '+s.lineages+' linee materne al G'+s.day,52,746,17)
 const tag=m.museum.labels?.[(t.key?'R'+t.id:t.sp)+'/'+s.day]
 label(tag||('Nomenclatura simulata   ·   '+$('treeMode41').selectedOptions[0].textContent+'   ·   Archivio al G'+m.t),52,810,17)
 cv.toBlob(blob=>file('tavola-S'+(t.sp+1)+'-G'+s.day+'.png',blob,'image/png'))
}
function show41(){
 const h=m.museum,filter=$('filter41').selectedIndex,bones=m.strata.bones.filter(f=>f.mature&&!f.lost),available=new Set(bones.map(f=>f.sp))
 const taxa=Object.values(h.records).filter(t=>[true,t.absent===null,t.absent!==null,available.has(t.sp)][filter])
 const box=$('species41'),base=taxa.find(x=>x.sp===taxon41)||taxa[0]
 const lineage=$('lineage42'),options=m.tree?.nodes.filter(n=>n.sp===base?.sp&&n.parent!==null)||[]
 const node=options.find(n=>n.id===museumBranch42)
 lineage.hidden=!options.length
 lineage.replaceChildren(new Option('Intera specie di origine',-1),...options.map(n=>new Option(title42(m,n),n.id)))
 lineage.value=node?.id??-1
 const t=node?{...node,name:title42(m,node),first:node.day,absent:node.end}:base
 const relics=bones.filter(b=>b.sp===t?.sp&&(!node||historical42(m,b.sp,m.book[b.id].origin39,b.day)===node.id))
 box.replaceChildren(...taxa.map(x=>new Option('S'+(x.sp+1)+' · '+m.eco.catalog[x.sp].name+(x.absent!==null?' †':''),x.sp)))
 const refresh=fn=>()=>{pause();fn();show41()}
 lineage.onchange=refresh(()=>{museumBranch42=+lineage.value;day41=-1;stone41=false})
 $('filter41').onchange=refresh(()=>{museumBranch42=-1;day41=-1;stone41=false})
 box.onchange=refresh(()=>{museumBranch42=-1;taxon41=+box.value;day41=-1;stone41=false})
 $('empty41').hidden=!!t;$('sheet41').hidden=!t
 for(const k of ['prev41','next41','now41','epoch41','plate41'])$(k).disabled=!t
 $('epoch41').replaceChildren();animate41=()=>{}
 if(!t){$('empty41').textContent='Nessuna specie osservata per questo filtro. Il catalogo si aggiorna a ogni fine giornata.';return}
 box.value=taxon41=t.sp
 const frames=t.series.slice()
 if(t.last.day!==frames.at(-1).day)frames.push(t.last)
 const s=frames.find(f=>f.day===day41)||t.last,j=frames.findIndex(x=>x.day===s.day),r=m.book[s.id]
 const fossil=relics.sort((a,b)=>b.quality-a.quality)[0]
 if(!fossil)stone41=false
 const epoch=$('epoch41')
 epoch.replaceChildren(...frames.map(x=>new Option('G'+x.day+' · '+x.cells.length+' vivi',x.day)))
 epoch.value=s.day
 epoch.onchange=refresh(()=>{day41=+epoch.value;stone41=false})
 $('prev41').disabled=!j;$('next41').disabled=j===frames.length-1
 $('prev41').onclick=refresh(()=>{day41=frames[j-1].day;stone41=false})
 $('next41').onclick=refresh(()=>{day41=frames[j+1].day;stone41=false})
 $('now41').onclick=refresh(()=>{day41=-1;stone41=false})
 $('name41').textContent=t.name
 $('tax41').textContent='S'+(t.sp+1)+' · '+(r.k?'Predatori':'Erbivori')+' · '+(t.absent===null?'Presente':'Scomparsa G'+t.absent)+' · nome simulato'
 const cv=$('art41'),v=s.v
 const title=stone41?'Reperto #'+fossil.id+' · '+rocks37[m.strata.layers[fossil.layer].rock]+' · morte G'+fossil.day+' · fossile G'+fossil.mature:'Esemplare #'+s.id+' · '+r.sex+' · generazione '+r.gen+' · età '+v.onto.age+' giorni'
 if(stone41)slab37(cv,fossil,v,m.strata.layers[fossil.layer].rock)
 else{animate41=f=>portrait23(cv,v,f);animate41(walk41?frame:0)}
 $('animal41').textContent=title+'. '+(stone41?'Miglior reperto della specie conservato oggi. Schema interpretativo.':['body','head','coat'].map(k=>parts21[k][0]+' '+parts21[k][v[k]+1].toLowerCase()).join(' · ')+'.')
 $('live41').onclick=refresh(()=>stone41=false)
 $('fossil41').disabled=$('bone41').disabled=!fossil
 $('fossil41').onclick=refresh(()=>stone41=true)
 $('freeze41').disabled=stone41;$('freeze41').textContent=walk41?'Ferma posa':'Anima'
 $('freeze41').onclick=refresh(()=>walk41=!walk41)
 $('gene41').onclick=()=>{pause();lookup22(stone41?fossil.id:s.id);$('info22').scrollIntoView({block:'center'})}
 $('bone41').onclick=()=>{pause();index37=fossil.n;site37=layer37=-1;show37();$('lab37').scrollIntoView({block:'center'})}
 const labelKey=(node?'R'+node.id:t.sp)+'/'+s.day,input=$('tag41')
 if(input.dataset.key!==labelKey){
  input.dataset.key=labelKey;input.value=h.labels?.[labelKey]||''
  $('status41').textContent=input.value?'Nota archiviata':''
 }
 input.onfocus=pause
 input.oninput=()=>$('status41').textContent='Modifica da conservare'
 $('saveTag41').onclick=()=>{
  pause();h.labels??={}
  h.labels[labelKey]=input.value.trim();$('status41').textContent=h.labels[labelKey]?'Nota archiviata':'Nota rimossa'
 }
 $('plate41').onclick=()=>{pause();plate41(t,s,title)}
 const f=m.planet.frames[s.frame],map=$('map41'),ctx=map.getContext('2d')
 chart38(map,f,f,0,s.i,m.planet.vents)
 ctx.fillStyle='#05182085';ctx.fillRect(0,0,W,H)
 for(const i of s.cells){ctx.fillStyle='#ffcb69';ctx.fillRect(i%W,i/W|0,2,2)}
 const X=s.i%W,Y=s.i/W|0
 ctx.strokeStyle='#ffffff';ctx.strokeRect(X-4.5,Y-4.5,10,10)
 $('region41').textContent='Areale G'+s.day+' · '+s.cells.length+' individui · carta G'+f.day
 function open(i){pause();to38=s.frame;from38=Math.max(0,s.frame-1);cell38=i;show38();$('lab38').scrollIntoView({block:'center'})}
 map.onclick=e=>open(Math.floor(e.offsetX*W/map.clientWidth)+W*Math.floor(e.offsetY*H/map.clientHeight))
 $('atlas41').onclick=()=>open(s.i)
 $('ecology41').textContent='Forme genetiche '+s.forms+' · linee materne '+s.lineages+' · '+Math.round(100*s.wood/s.cells.length)+'% nel bosco · quota media '+s.z+' m.'
 const plot=$('plot41'),c=plot.getContext('2d'),ref=node?control?.tree?.nodes.find(a=>a.key===node.key):control?.museum?.records[t.sp],peak=Math.max(t.peak,ref?.peak||0)
 c.fillStyle='#0a1d24';c.fillRect(0,0,320,62)
 for(const w of [ref?control:null,m])if(w){
  c.strokeStyle=w===m?'#ffc76d':'#ccaeff';c.lineWidth=2;c.beginPath()
  if(node){
   const id=w===m?node.id:ref.id
   for(const sample of w.tree.history)c.lineTo(3+313*sample.day/Math.max(1,m.t),58-53*(sample.counts[id]||0)/peak)
  }else for(const sample of w.eco.samples)c.lineTo(3+313*sample.day/Math.max(1,m.t),58-53*(sample.stats[t.sp]?.n||0)/peak)
  c.stroke()
 }
 c.fillStyle='#91eace';c.fillRect(3+313*s.day/Math.max(1,m.t),0,2,62)
 plot.onclick=e=>{pause();const goal=m.t*e.offsetX/plot.clientWidth;day41=frames.reduce((a,b)=>Math.abs(a.day-goal)<Math.abs(b.day-goal)?a:b).day;stone41=false;show41()}
 $('treeMode41').onchange=refresh(()=>{})
 ancestry41(stone41?{...s,id:fossil.id}:s,t)
 $('record41').textContent='Prima presenza G'+t.first+' · picco '+t.peak+' al G'+t.peakDay+' · ultima presenza G'+t.last.day+' · fossili conservati '+relics.length+'.'
 $('notes41').textContent=h.events.filter(e=>e.sp===t.sp).map(e=>'G'+e.day+' '+e.type).join('   /   ')+' · '+m.divergence.splits.filter(l=>l.sp===t.sp).length+' scissioni teoriche registrate.'
 if(node){
  $('tax41').textContent='R'+(node.id+1)+' · '+node.binomial+' · '+(node.end===null?'Presente':'Scomparsa G'+node.end)
  $('notes41').textContent=m.tree.events.filter(e=>e.id===node.id).map(e=>'G'+e.day+' '+e.type).join(' / ')
  $('comparison41').textContent=ref?'Controllo · picco del ramo '+ref.peak+' al G'+ref.peakDay:''
 }else $('comparison41').textContent=ref?'Controllo · G'+s.day+' · '+(control.eco.samples[s.day]?.stats[t.sp]?.n??0)+' individui · picco '+ref.peak+' al G'+ref.peakDay:''
}
$('fork41').onclick=()=>$('fork').click()
$('six41').onclick=()=>fastForward(6)
$('thirty41').onclick=()=>fastForward(30)
$('csv41').onclick=()=>{
 const rows=['prova,specie,nome,binomio_simulato,giorno,vivi,linee,forme,bosco,quota_media,esemplare,ultimo_giorno,scomparsa']
 for(const w of [m,control])if(w?.museum)for(const t of Object.values(w.museum.records)){
  const shots=t.series.slice()
  if(t.last.day!==shots.at(-1).day)shots.push(t.last)
  for(const s of shots)rows.push([w===m?'esperimento':'controllo',t.sp,w.eco.catalog[t.sp].name,t.name,s.day,s.cells.length,s.lineages,s.forms,s.wood,s.z,s.id,t.last.day,t.absent??''].join(','))
 }
 file('museo-'+m.seed+'-G'+m.t+'.csv',rows.join('\n'),'text/csv')
}
if(document.body.dataset.demo==='museum'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'museumRidge')
}

let catalogPick43=''
let museumBranch42=-1,selected42=-1,other42=0,birth42=false,animate42=()=>{}
function paint42(w,chosen,relative){
 const h=w.tree,nodes=h.nodes,order=[]
 function visit(n){
  order.push(n)
  for(const child of nodes.filter(v=>v.parent===n.id).reverse())visit(child)
 }
 for(const root of nodes.filter(n=>n.parent===null))visit(root)
 const cv=$('tree42'),c=cv.getContext('2d'),height=54+order.length*58
 cv.width=1280;cv.height=height*2;c.scale(2,2)
 const x=d=>22+315*d/Math.max(1,w.t),y=id=>62+order.findIndex(n=>n.id===id)*58
 c.fillStyle='#091e26';c.fillRect(0,0,640,height)
 c.font='13px monospace';c.textAlign='center'
 for(let i=0;i<5;i++){
  const t=Math.round(w.t*i/4)
  if(i&&t===Math.round(w.t*(i-1)/4))continue
  c.fillStyle='#203f43';c.fillRect(x(t),25,1,height-34)
  c.fillStyle='#a1c8b7';c.fillText('G'+t,x(t),17)
 }
 c.textAlign='left';c.fillStyle='#90b7af';c.fillText('TAXON',360,17);c.fillText('VIVI',588,17)
 const img=document.createElement('canvas')
 for(const n of order){
  const Y=y(n.id),X=x(n.day),end=x(n.end??w.t),dead=n.end!==null
  const color=n.id===chosen?'#ffcd70':dead?'#be8881':'#67d7bd'
  if(n.id===chosen){c.fillStyle='#efb44317';c.fillRect(0,Y-26,640,52)}
  if(n.parent!==null){
   c.strokeStyle=color;c.lineWidth=2;c.beginPath();c.moveTo(X,y(n.parent));c.lineTo(X,Y-6);c.quadraticCurveTo(X,Y,X+6,Y);c.stroke()
   c.fillStyle='#ffd38a';c.fillRect(X-3,y(n.parent)-3,6,6)
  }
  c.fillStyle=color;c.fillRect(X,Y-2,Math.max(2,end-X),4)
  c.fillRect(X-3,Y-4,7,9)
  c.fillStyle='#f9e4bc';c.font='12px monospace'
  if(n.parent!==null)c.fillText('G'+n.day,Math.min(310,X+6),Y-9)
  for(const e of h.events)if(e.id===n.id&&e.type==='compatibilità'){
   c.save();c.translate(x(e.day),Y);c.rotate(Math.PI/4);c.fillStyle='#0c2430';c.fillRect(-4,-4,8,8);c.strokeStyle='#cbb2ff';c.lineWidth=2;c.strokeRect(-4,-4,8,8);c.restore()
  }
  if(dead){c.fillStyle='#ff9580';c.font='bold 20px Georgia';c.fillText('†',end-4,Y+7)}
  else{c.fillStyle=color;c.fillRect(end-3,Y-4,7,9)}
  portrait23(img,n.last.v,0);c.imageSmoothingEnabled=false;c.drawImage(img,354,Y-19,58,37)
  c.fillStyle=color;c.font='bold 14px Georgia';c.fillText(title42(w,n),422,Y-3,158)
  c.fillStyle='#a4c6be';c.font='12px monospace';c.fillText('R'+(n.id+1)+' · '+(n.parent===null?'radice':n.origins.map(k=>'T'+(k+1)).join(' ')),422,Y+14,158)
  c.fillStyle=color;c.fillText(String(n.n),594,Y+4,42)
  if(n.id===relative){c.fillStyle='#cbb2ff';c.fillRect(633,Y-18,3,36)}
 }
 cv.onclick=e=>{
  const n=order[Math.floor((e.offsetY*height/cv.clientHeight-33)/58)]
  if(n){pause();selected42=n.id;birth42=false;show42()}
 }
}
function show42(){
 const w=m,h=w.tree,nodes=h.nodes,n=nodes[selected42]??nodes.at(-1),parent=nodes[n.parent],label=a=>'R'+(a.id+1)+' · '+title42(w,a)
 function act(fn){return ()=>{pause();fn();show42()}}
 for(const [id,index] of [['pick42',n.id],['compare42',other42]]){
  const box=$(id);box.replaceChildren(...nodes.map(v=>new Option(label(v),v.id)));box.value=index
  box.onchange=act(()=>{if(id==='pick42'){selected42=+box.value;birth42=false}else other42=+box.value})
 }
 const derived=nodes.filter(v=>v.parent!==null)
 $('status42').textContent='G'+w.t+' · '+nodes.length+' rami · '+derived.length+' nuove specie del modello · '+nodes.filter(v=>!v.n).length+' scomparsi'
 $('find42').disabled=!derived.length
 $('find42').onclick=act(()=>{selected42=-1;other42=derived.at(-1).parent;birth42=true})
 const relative=nodes[other42],common=common42(nodes,n.id,relative.id)
 $('ancestor42').textContent=relative===n?'Scegli un secondo ramo per risalire al loro antenato comune.':common?'Ultimo ramo comune a R'+(n.id+1)+' e R'+(relative.id+1)+' · '+label(common):'Radici distinte. Nessun antenato comune documentato.'
 paint42(w,n.id,other42)
 const events=h.events.filter(e=>e.id===n.id||e.father===n.id).reverse()
 $('journal42').textContent=events.map(e=>'G'+e.day+' · '+e.type+(e.child?' #'+e.child:'')).join('   /   ')
 const shot=birth42?n.first:n.last,r=w.book[shot.id]
 $('title42').textContent=title42(w,n)
 animate42=f=>portrait23($('art42'),shot.v,f);animate42(0)
 $('first42').onclick=act(()=>birth42=true);$('last42').onclick=act(()=>birth42=false)
 $('specimen42').textContent='G'+shot.day+' · #'+shot.id+' · '+r.sex+' · generazione '+r.gen+'. '+(n.end!==null?'Scomparsa G'+n.end+'. ':'')+'Picco di '+n.peak+' individui.'
 $('rank42').textContent='Famiglia '+n.family+' · genere '+n.genus+' · '+n.binomial+'. '+(parent?'Derivata da R'+(parent.id+1)+' al G'+n.day+'.':'Radice · '+w.eco.catalog[n.sp].name+'.')
 $('label42').hidden=!parent
 const input=$('name42'),msg=$('message42')
 if(input.dataset.key!==n.key){
  input.dataset.key=n.key;input.value=h.names[n.key]?.name||''
  msg.textContent=h.names[n.key]?'Nome registrato al G'+h.names[n.key].day+'.':''
 }
 input.onfocus=()=>{pause();selected42=n.id}
 function applyName(name){
  pause()
  try{
   rename42(w,n.id,name)
   input.dataset.key='';show42();show41();catalog43View()
   msg.textContent=name?'Nome registrato · '+title42(w,n):'Ripristinato il binomio.'
  }catch(e){msg.textContent=e.message}
 }
 $('christen42').onclick=()=>{if(input.value.trim())applyName(input.value);else msg.textContent='Scrivi un nome per il nuovo ramo.'}
 input.onkeydown=e=>{if(e.key==='Enter'){e.preventDefault();$('christen42').click()}}
 $('undo42').disabled=!h.names[n.key];$('undo42').onclick=()=>applyName('')
 $('evidence42').textContent=parent?'Distanza minima alla separazione '+(n.gap*100).toFixed(1)+'%. Differenze fra gli esemplari alla biforcazione · '+(n.changes.map(k=>parts21[k][0]).join(', ')||'nessun modulo corporeo')+'. Incroci fra rami '+n.flow+'.':'Per osservare la prima scissione, avvia la prova sulle isole e avanza di 18 giorni.'
 $('parent42').disabled=!parent;$('parent42').onclick=act(()=>{other42=n.id;selected42=parent.id;birth42=false})
 $('book42').onclick=()=>{pause();lookup22(shot.id);$('info22').scrollIntoView({block:'center'})}
 $('museum42').onclick=()=>{
  pause();museumBranch42=parent?n.id:-1;taxon41=n.sp;stone41=false;$('filter41').selectedIndex=0
  day41=shot.day;show41();$('lab41').scrollIntoView({block:'center'})
 }
}
$('demo42').onclick=()=>{$('strong40').click();selected42=-1;show42()}
$('six42').onclick=()=>fastForward(6)
$('eighteen42').onclick=()=>fastForward(18)
$('png42').onclick=()=>{pause();$('tree42').toBlob(blob=>file('albero-'+m.seed+'-G'+m.t+'.png',blob,'image/png'))}
$('nwk42').onclick=()=>file('albero-'+m.seed+'.nwk',newick42(m),'text/plain')
$('csv42').onclick=()=>{
 const lines=['ramo,madre,origine_catalogo,nome,binomio,famiglia,scoperta,scomparsa,vivi,picco,divergenza,incroci,terre']
 for(const n of m.tree.nodes)lines.push([n.id+1,n.parent===null?'':n.parent+1,n.sp+1,title42(m,n),n.binomial,n.family,n.day,n.end,n.n,n.peak,n.gap,n.flow,n.origins.map(u=>u+1).join(' ')].join(','))
 file('taxa-'+m.seed+'.csv',lines.join('\n'),'text/csv')
}
if(document.body.dataset.demo==='tree'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'treeRidge')
}

let branchId43=-1,specimen43=0,animate43=()=>{}
function show43(){
 const h=m.herb,nodes=h.nodes,n=nodes[branchId43]||nodes.find(a=>!a.wood)||nodes[0]
 if(!n){$('lab43').hidden=true;return}
 const r=h.records[specimen43||n.rep],title=a=>h.names[a.key]||a.name,d=h.history.at(-1)
 function put(id,str){$(id+'43').textContent=str}
 function select(a,id=0){
  pause();branchId43=a;specimen43=id;show43()
  const box=$('scroll43');box.scrollTop=+$('tree43').dataset.pos*box.clientWidth/440-128
 }
 put('stats','G'+m.t+'   ·   '+(d.alive-d.trees)+' erbacee   ·   '+d.trees+' legnose   ·   '+nodes.length+' rami   ·   '+h.visits+' visite   ·   '+h.carried+' semi da bombi   ·   '+d.born+' germogli oggi'+(control?.herb?'   ·   Δ piante rispetto al controllo '+(d.alive-control.herb.history.at(-1).alive):''))
 put('title',title(n));put('common','V'+(n.id+1)+' · '+n.common+' · '+(n.wood?'legnosa':'erbacea'))
 animate43=f=>botanical43($('plate43'),r,f,$('field43').checked)
 animate43(0)
 put('stage',($('field43').checked?'Ultimo stadio osservato':'Ricostruzione adulta')+' · '+(n.wood?'frutto':'fiore')+' e foglia a destra. '+n.n+' vive · picco '+n.peak+' · '+n.seeds+' semi in attesa.')
 put('branch','Dal G'+n.day+(n.parent===null?' · fondatrice':' · da V'+(n.parent+1))+' · '+(n.wood?n.fruit+' frutti':n.bloom+' in fiore · '+n.visits+' visite')+(n.end===null?'':' · assente dal G'+n.end))
 put('id','Esemplare #'+r.id+' · gen. '+r.gen)
 put('detail','G'+r.day+' → '+(r.end===null?'oggi':'G'+r.end)+' · '+r.via+' · '+(r.i%W)+', '+Math.floor(r.i/W)+(r.bloom?' · in fiore':'')+(r.fruit?' · con frutti':''))
 const traits=['Portamento','Foglia','Pigmento','Taglia','Stagione','Aridità']
 put('dna',traits.map((t,j)=>t.padEnd(12)+r.dna[j]+'  '+([['eretto','espanso','pendulo','ramificato'],['stretta','ovale','lobata','dentata'],['ocra','viola','rosa','avorio','arancio']][j]?.[+r.dna[j]]||['','','','altezza','ritardo','tolleranza'][j])+(j===r.mut?' ★':'')).join('\n')+'\n'+(r.mut<0?'Nessuna nuova mutazione':'★ Mutazione alla nascita'))
 for(const [k,id] of [['mom',r.mom],['dad',r.dad],['rep',n.rep]]){
  const b=$(k+'43');b.disabled=!id;b.onclick=()=>select(h.records[id].branch,id)
  if(k!=='rep')b.textContent=(k==='mom'?'Madre':'Polline')+(id?' #'+id:' —')
 }
 $('visit43').onclick=()=>{pause();tracked=null;focus=r.i;centerOn(focus);$('views').firstElementChild.click();refresh();$('show21').click()}
 put('visit',r.end===null?'Localizza':'Sito storico')
 for(const [id,test] of [['mut',a=>a.mut>=0],['bee',a=>a.via==='bombo'],['bird',a=>a.via==='uccello'],['wood',a=>a.k>=4]]){
  const a=h.records.findLast(a=>a&&test(a)),b=$(id+'43');b.disabled=!a;b.onclick=()=>select(a.branch,a.id)
 }
 put('hint',n.wood?'Le legnose trasmettono solo il genoma materno.':'Il donatore di polline può appartenere a un altro ramo.')
 for(const id of ['mutation43','bees43','selection43','match43']){
  const b=$(id),flag=b.type==='checkbox';b[flag?'checked':'value']=m.morph.rules[id];b.onchange=()=>rules37({[id]:flag?b.checked:+b.value})
 }
 const input=$('name43')
 if(input.dataset.key!==n.key){input.dataset.key=n.key;input.value=h.names[n.key]||'';put('msg','')}
 input.onfocus=()=>pause()
 $('christen43').onclick=()=>{
  const name=input.value.trim().normalize('NFC')
  if(!/^[\p{L}][\p{L} .’'-]{0,37}$/u.test(name)||nodes.some(a=>a!==n&&[a.name,title(a)].some(v=>v.toLowerCase()===name.toLowerCase())))return put('msg','Usa un nome unico in lettere.')
  h.names[n.key]=name;show43();catalog43View();put('msg','Nome registrato.')
 }
 $('undo43').onclick=()=>{delete h.names[n.key];input.dataset.key='';show43();catalog43View()}
 const rows=[]
 function add(parent,depth){for(const a of nodes)if(a.parent===parent){rows.push({a,depth});add(a.id,depth+1)}}
 add(null,0)
 const pick=$('pick43')
 pick.replaceChildren(...rows.map(({a,depth})=>new Option('· '.repeat(depth)+'V'+(a.id+1)+' '+title(a),a.id)))
 pick.value=n.id;pick.onchange=()=>select(+pick.value)
 const tree=$('tree43'),c=tree.getContext('2d'),py=j=>36+j*30,px=t=>10+t*182/Math.max(1,m.t)
 tree.height=py(rows.length);c.font='15px monospace';c.fillStyle='#b1c8b3';c.fillText('G0',8,16);if(m.t)c.fillText('G'+m.t,152,16);c.fillText('FORMA                VIVE',205,16)
 const pos=rows.findIndex(o=>o.a===n);tree.dataset.pos=py(pos)
 c.fillStyle='#254745';c.fillRect(0,py(pos)-14,440,29)
 for(const [j,{a}] of rows.entries()){
  const y=py(j),x=px(a.day),color=a.wood?'#ffbf74':'#8addae'
  if(a.parent!==null){const top=py(rows.findIndex(o=>o.a.id===a.parent));c.fillStyle='#638675';c.fillRect(x,top,1,y-top)}
  c.fillStyle=color
  for(const sample of h.history)if(sample.counts[a.id])c.fillRect(px(sample.day),y-1,Math.max(1,Math.min(192-px(sample.day)+1,182/Math.max(1,m.t))),3)
  c.fillRect(x-3,y-3,7,7);c.fillStyle=a.n?color:'#ab9990'
  c.fillText('V'+(a.id+1)+' '+(h.names[a.key]||a.common),205,y+5,177);c.textAlign='right';c.fillText(a.n,433,y+5);c.textAlign='left'
 }
 tree.onclick=e=>{const row=rows[Math.round((e.offsetY*tree.height/tree.clientHeight-36)/30)];if(row)select(row.a.id)}
 $('png43').onclick=()=>{
  pause();const out=document.createElement('canvas');out.width=896;out.height=736
  const g=out.getContext('2d');g.imageSmoothingEnabled=false;g.fillStyle='#132e2b';g.fillRect(0,0,896,736);g.drawImage($('plate43'),0,0,896,640)
  g.fillStyle='#ffdc91';g.font='italic 32px Georgia';g.fillText(title(n),22,681,850);g.font='21px monospace'
  g.fillText('V'+(n.id+1)+' · #'+r.id+' · DNA '+r.dna+' · G'+r.seen+' · '+($('field43').checked?'fase osservata':'ricostruzione adulta'),22,716,850)
  out.toBlob(blob=>file('erbario-'+m.seed+'-'+r.id+'.png',blob,'image/png'))
 }
}
$('wind43').onchange=$('field43').onchange=()=>show43()
$('animal43').onclick=()=>$('lab42').scrollIntoView()
$('fork43').onclick=()=>$('fork').click()
for(const [id,days] of [['six',6],['thirty',30],['season',120]])$(id+'43').onclick=()=>fastForward(days)
$('csv43').onclick=()=>{
 const h=m.herb,lines=['id,ramo,nome,cella,giorno,fine,madre,polline,via,generazione,dna,mutazione_indice_da_zero']
 for(const r of h.records)if(r){const a=h.nodes[r.branch];lines.push([r.id,a.id+1,h.names[a.key]||a.name,r.i,r.day,r.end,r.mom,r.dad,r.via,r.gen,r.dna,r.mut].join(','))}
 file('erbario-'+m.seed+'.csv',lines.join('\n'),'text/csv')
}
$('nwk43').onclick=()=>{
 const h=m.herb
 function sub(parent){const list=h.nodes.filter(a=>a.parent===parent);return list.length?'('+list.map(a=>sub(a.id)+"'V"+(a.id+1)+' '+(h.names[a.key]||a.name).replaceAll("'","''")+"'").join(',')+')':''}
 file('flora-'+m.seed+'.nwk',sub(null)+'Flora;','text/plain')
}
if(document.body.dataset.demo==='herb'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'herbRidge')
}

$('days43').onclick=()=>{
 const lines=['serie,giorno,ramo,forma,vive,totale_vive,legnose,germogli,incroci,mutanti,visite_cum,semi_da_bombi_cum']
 for(const w of [m,control])if(w?.herb){
  const h=w.herb
  for(const d of h.history)d.counts.forEach((v,j)=>lines.push([w===m?'esperimento':'controllo',d.day,j+1,h.nodes[j].key,v,d.alive,d.trees,d.born,d.hybrids,d.mutants,d.visits,d.carried].join(',')))
 }
 file('censimenti-'+m.seed+'.csv',lines.join('\n'),'text/csv')
}

// Identificativi stabili distinti per i due alberi. Le schede leggono il censimento corrente.
function catalog43View(){
 const extra=$('guilds43')
 extra.ontoggle=()=>{if(extra.open&&m.tree)populations43()}
 if(extra.open)populations43()
 const rows=[]
 for(const plant of [false,true]){
  const h=plant?m.herb:m.tree
  if(!h)continue
  for(const n of h.nodes){
   const code=(plant?'V':'R')+(n.id+1),name=plant?h.names[n.key]||n.name:title42(m,n)
   const common=plant?n.common:m.eco.catalog[n.sp].name,group=plant?n.wood?'Legnose':'Erbacee':'Animali'
   rows.push({plant,h,n,code,name,common,group,latin:plant?n.name:n.binomial})
  }
 }
 if(m.guide){show44(rows);show45(rows);show46(rows)}
 const group=$('group43').value,state=$('state43').value,order=$('sort43').value,q=$('query43').value.trim().toLowerCase()
 const items=rows.filter(({group:g,name,common,latin,n,code})=>(!group||g===group)&&(!state||(state==='new'?n.parent!==null:state==='live'?n.n:!n.n))&&[code,name,common,latin,n.family].join(' ').toLowerCase().includes(q))
 items.sort((a,b)=>order==='name'?a.name.localeCompare(b.name,'it'):order==='date'?a.n.day-b.n.day:b.n[order]-a.n[order])
 const selected=items.find(a=>a.code===catalogPick43)||items[0],list=$('list43')
 $('totals43').textContent='G'+m.t+' · '+m.tree.nodes.length+' rami animali'+(m.herb?' · '+m.herb.nodes.length+' forme vegetali':'')+' · '+rows.filter(a=>!a.n.n).length+' scomparsi · '+rows.filter(a=>a.n.parent!==null).length+' derivati'
 $('found43').textContent=items.length+' schede su '+rows.length+' · viventi per ramo'
 const scroll=list.scrollTop
 list.replaceChildren(...items.map(a=>{
  const b=document.createElement('button');b.setAttribute('aria-pressed',String(a===selected))
  for(const t of [a.code,a.name,a.n.n||'†']){const el=document.createElement('span');el.textContent=t;b.append(el)}
  b.onclick=()=>{pause();catalogPick43=a.code;catalog43View()}
  return b
 }))
 list.scrollTop=scroll
 $('portrait43').hidden=$('numbers43').hidden=$('export43').disabled=!selected
 if(!selected)return
 $('export43').onclick=()=>{
  const text=['codice,gruppo,nome,binomio,antenato,scoperta,assenza,presenti,picco']
  for(const {code,group,name,latin,n} of items)text.push([code,group,name,latin,n.parent===null?'':code[0]+(n.parent+1),n.day,n.end,n.n,n.peak].join(','))
  file('catalogo-'+m.seed+'-G'+m.t+'.csv',text.join('\n'),'text/csv')
 }
 const {n,plant,h,name,code,common,latin}=selected,cv=$('sample43'),facts=$('facts43')
 if(m.guide)$('open44').onclick=()=>{pause();state44.code=code;show44(rows);$('guide44').scrollIntoView()}
 const sample=plant?h.records[n.rep]:n.last
 $('tax43').textContent=code+' · '+name
 $('rank43').textContent=[common,name===latin?'':latin,plant?'forma materna':n.family].filter(Boolean).join(' · ')
 if(plant){cv.width=224;cv.height=160;botanical43(cv,sample,0,false)}else portrait23(cv,sample.v,0)
 $('caption43').textContent=(plant?'Tavola adulta':'Ultimo ritratto')+' · #'+sample.id+' · G'+(plant?sample.seen:sample.day)+' · '+(n.n?'presente':'assente dal G'+n.end)
 $('branchOpen43').onclick=()=>{
  pause()
  if(plant){branchId43=n.id;specimen43=0;show43();$('scroll43').scrollTop=+$('tree43').dataset.pos*$('tree43').clientWidth/440-128}
  else{selected42=n.id;birth42=false;show42()}
  $(plant?'lab43':'lab42').scrollIntoView()
 }
 $('origin43').disabled=n.parent===null
 $('origin43').onclick=()=>{
  pause();catalogPick43=code[0]+(n.parent+1);$('state43').value=$('query43').value='';catalog43View()
  list.querySelector('[aria-pressed=true]').scrollIntoView({block:'nearest'})
 }
 const chart=$('plot43'),c=chart.getContext('2d'),data=h.history.map(t=>[t.day,t.counts[n.id]||0])
 if(data.at(-1)?.[0]!==m.t)data.push([m.t,n.n])
 const peak=Math.max(1,n.peak),point=t=>5+t*449/Math.max(1,m.t)
 c.fillStyle='#0c2123';c.fillRect(0,0,460,100);c.fillStyle='#2e5047'
 for(let i=0;i<5;i++)c.fillRect(5,6+22*i,450,1)
 c.fillStyle='#f5cb87';c.fillRect(point(n.day),0,1,100)
 c.strokeStyle=plant?'#9ae09d':'#74ccc9';c.lineWidth=3;c.beginPath()
 for(const [t,count] of data)c.lineTo(point(t),94-count*88/peak)
 c.stroke();c.fillStyle=c.strokeStyle;c.fillRect(point(m.t)-3,91-n.n*88/peak,6,6)
 const peakDay=plant?data.find(a=>a[1]===n.peak)?.[0]:n.peakDay
 $('pop43').textContent=n.n+' viventi · picco '+n.peak+(peakDay==null?'':' al G'+peakDay)+' · scoperta G'+n.day
 const hint=()=>$('date43').textContent='G0 – G'+m.t+' · '+(plant?'ogni giorno':'ogni 6 giorni e oggi')+' · tocca il grafico'
 hint();chart.onpointerleave=hint;chart.onpointermove=chart.onclick=e=>{
  const t=(460*e.offsetX/chart.clientWidth-5)*m.t/449
  const [day,count]=data.reduce((a,b)=>Math.abs(a[0]-t)<Math.abs(b[0]-t)?a:b)
  $('date43').textContent='G'+day+' · '+(day<n.day?'prima della scoperta':count+' viventi')
 }
 facts.replaceChildren()
 function fact(label,value){const p=document.createElement('p'),b=document.createElement('b');b.textContent=label+' · ';p.append(b,value);facts.append(p)}
 const live=plant?h.records.filter(a=>a?.branch===n.id&&a.end===null):m.animals.filter(a=>a.sp===n.sp&&branch42(m,a.sp,m.book[a.id].origin39)===n.id)
 const mean=f=>live.reduce((sum,a)=>sum+f(a),0)/live.length
 if(live.length){
  fact('Habitat attuale',new Set(live.map(a=>a.i)).size+' celle · quota media '+Math.round(mean(a=>m.cells[a.i].z))+' m · '+Math.round(100*mean(a=>+m.cells[a.i].tree))+'% in bosco')
  fact('Popolazione',mean(a=>a.age).toFixed(1)+' giorni di età media · '+new Set(live.map(a=>plant?a.dna:m.book[a.id].dna)).size+' genotipi · generazione media '+mean(a=>a.gen).toFixed(1))
 }
 if(plant){
  const all=h.records.filter(a=>a?.branch===n.id)
  fact('Registro',all.length+' esemplari · '+all.filter(a=>a.mut>=0).length+' con nuova mutazione · '+n.seeds+' semi materni in attesa')
  fact(n.wood?'Disseminazione':'Impollinazione',n.wood?n.fruit+' frutti · '+all.filter(a=>a.via==='uccello').length+' germinazioni da uccelli':n.bloom+' fiorite · '+n.visits+' visite · '+all.filter(a=>a.via==='bombo').length+' germinazioni da bombi')
  fact('Forma',n.key+' · '+(n.parent===null?'gruppo fondatore':'portamento e foglia ricomparsi in due generazioni')+' · DNA esemplare '+sample.dna)
 }else{
  const v=sample.v
  fact('Anatomia',['body','head','coat'].map(k=>parts21[k][0]+' '+parts21[k][v[k]+1].toLowerCase()).join(' · '))
  fact('Esemplare',(m.book[sample.id].k?'predatore':'erbivoro')+' · '+m.book[sample.id].sex+' · generazione '+m.book[sample.id].gen+' · età '+v.onto.age+' giorni')
  fact('Origine',(n.parent===null?'gruppo fondatore':'separazione con distanza minima '+(100*n.gap).toFixed(1)+'%')+' · '+n.flow+' incroci tra rami')
 }
 $('events43').textContent=h.events.filter(e=>e.id===n.id||e.father===n.id).slice(-8).reverse().map(e=>'G'+e.day+' '+e.type).join(' · ')
}
for(const k of ['query43','group43','sort43','state43'])$(k).oninput=()=>{pause();catalogPick43='';$('list43').scrollTop=0;catalog43View()}

function populations43(){
 const rad=m.rad.history.at(-1),d=m.history.at(-1)
 const cards=[
  ['Auree',rad.patches.reduce((v,p)=>v+p.n,0)+' adulti','Linee attuali '+rad.types+' · linee registrate '+m.rad.nodes.length+' · siti occupati '+rad.patches.filter(p=>p.n).length+'. Riproduzione clonale ogni '+m.rad.period+' giorni.'],
  ['Bombi',m.flight.bees.length+' impollinatori',m.flight.visits+' visite · '+m.flight.deliveries+' consegne di polline · '+m.flight.beeSeeds+' semi. Una visita può terminare senza fecondazione.'],
  ['Arvicole',d.voles+' individui',d.recruits+' nuovi nati · '+d.caught+' catture · '+d.starved+' morti per fame. Piccole prede censite per cella.'],
  ['Uccelli',m.forest.birds.length+' frugivori',m.forest.eaten+' frutti consumati · '+m.forest.birds.filter(b=>b.load).length+' in trasporto. '+(m.forest.carry?'Dispersione attiva.':'Caduta locale dei semi.')]
 ]
 $('roles43').replaceChildren(...cards.map(([name,count,details])=>{
  const box=document.createElement('div'),b=document.createElement('b')
  b.textContent=name+' · '+count;box.append(b,document.createElement('br'),details);return box
 }))
 $('aurea43').onclick=()=>{pause();$('radPanel').scrollIntoView()}
}

let galleryState47={},state46={},state45={},state44={}
function show44(rows){
 const s=state44,g=m.guide,frames=g.frames,last=frames.length-1,stop=s.end<0?last:s.end
 const a=frames[s.start],b=frames[stop],by=Object.fromEntries(rows.map(row=>[row.code,row]))
 const current=by[s.code]||rows[0],{code,plant,n}=current
 const options=rows.filter(v=>v.plant===plant),other=options.find(v=>v.code===s.other)||options.find(v=>v!==current)||current
 s.code=code;s.other=other.code
 const write=(id,value)=>$(id+'44').textContent=value
 const action=fn=>()=>{pause();fn();show44(rows)}
 function choose(id,list,value,fn){
  const el=$(id+'44')
  el.replaceChildren(...list.map(([k,label])=>new Option(label,k)))
  el.value=value;el.onchange=action(()=>fn(el.value))
 }
 const label=r=>[r.code,r.code+' · '+r.name]
 choose('tax',rows.map(label),code,k=>{s.code=k})
 choose('versus',options.map(label),other.code,k=>{s.other=k})
 const days=frames.map((f,i)=>[i,'G'+f.day])
 choose('from',days.slice(0,stop+1),s.start,k=>s.start=+k)
 choose('to',days.slice(s.start),stop,k=>s.end=+k)
 const time=$('time44');time.max=last;time.min=s.start;time.value=stop
 time.oninput=action(()=>s.end=+time.value)
 $('latest44').onclick=action(()=>s.end=-1)
 $('layer44').onchange=$('early44').onchange=action(()=>{})
 $('self44').onclick=action(()=>{s.other=code;$('early44').checked=true})
 $('parent44').disabled=n.parent===null
 $('parent44').onclick=action(()=>{
  s.other=code[0]+(1+n.parent);$('early44').checked=true
  s.end=-1;s.start=Math.max(0,frames.findLastIndex(f=>f.day<n.day&&f.samples[s.other]))
 })
 $('catalog44').onclick=()=>{
  pause();catalogPick43=code;for(const k of ['query43','state43','group43'])$(k).value=''
  catalog43View();$('catalog43').scrollIntoView();$('list43').querySelector('[aria-pressed=true]').scrollIntoView({block:'nearest'})
 }
 const mode=$('layer44').selectedIndex,frame=m.planet.frames[mode===1?s.start:stop],cv=$('map44')
 const {past,now,gain,loss,kept}=changes44(a,b,code)
 $('overlay44').hidden=mode!==3
 const partner=by[s.overlay]||other,grain=mode===3?+$('grain44').value:1
 choose('target',[[ '', 'Come anatomia · '+other.code],...rows.map(label)],s.overlay||'',k=>s.overlay=k)
 $('grain44').onchange=action(()=>{})
 const square=i=>Math.floor(i%W/grain)+Math.ceil(W/grain)*Math.floor(i/W/grain)
 const group=set=>new Set(Array.from(set,square))
 const map=mode===3?[group(now),group(b.cells[partner.code]||[])]:[past,now]
 const overlap=[...map[0]].filter(i=>map[1].has(i)).length,union=map[0].size+map[1].size-overlap
 chart38(cv,frame,frame,0,-W*20,[])
 const ctx=cv.getContext('2d'),img=ctx.getImageData(0,0,W,H),buf=new Uint32Array(img.data.buffer)
 for(let i=0;i<N;i++){
  const j=square(i),left=map[0].has(j),right=map[1].has(j)
  const k=mode===1?left&&6:mode===2?right&&6:left&&right?6:left?67:right?30:0
  if(k)buf[i]=palette[grain>1&&(i%W%grain===0||Math.floor(i/W)%grain===0)?k===6?19:k-2:k]
  else{
   const {type,z}=tile38(frame,i)
   buf[i]=palette[type===0?24:type===1?26:type===4?9:type===2||type===3?92:z>1500?88+(hash(i)%7===0):hash(i)%4?33:34]
  }
 }
 ctx.putImageData(img,0,0)
 const key=$('key44')
 key.replaceChildren()
 const legend=mode===3?['solo '+code+' '+(map[0].size-overlap),'solo '+partner.code+' '+(map[1].size-overlap),'insieme '+overlap]:
 mode===0?['perse '+loss,'nuove '+gain,'comuni '+kept]:['','','presenti '+(mode===1?past.size:now.size)]
 legend.forEach((v,i)=>{if(v){const el=document.createElement('span');el.style.color=['#eb6972','#73d4c2','#fff4ca'][i];el.textContent='■ '+v+'  ';key.append(el)}})
 const period='G'+a.day+' – G'+b.day
 write('cell','Carta G'+frame.day+' · esplora una cella con il puntatore')
 cv.onpointermove=cv.onclick=e=>{
  const x=Math.floor(e.offsetX*W/cv.clientWidth),y=Math.floor(e.offsetY*H/cv.clientHeight),i=x+y*W
  const {type,z}=tile38(frame,i)
  write('cell','['+x+', '+y+'] '+['mare','fiume','ghiaccio','neve','bosco','arido','prato','cenere'][type]+' · '+z+' m · '+(mode===3?[map[0].has(square(i))?code:'',map[1].has(square(i))?partner.code:''].join(' '):'G'+a.day+(past.has(i)?' ✓':' —')+' / G'+b.day+(now.has(i)?' ✓':' —')))
 }
 const range=period+' · '+code+' passa da '+past.size+' a '+now.size+' celle occupate.'
 write('range',range+' '+(mode===3?'G'+b.day+' · '+grain+'×'+grain+' · '+(union?'indice di Jaccard '+(100*overlap/union).toFixed(1)+'% dei quadrati occupati in comune.':'nessun quadrato occupato.'):b.day<n.day?'Il ramo non era ancora stato osservato.':!now.size?'Assente al rilievo finale.':past.size?'Ritrovato nel '+Math.round(100*kept/past.size)+'% delle celle iniziali.':'Prima presenza successiva alla data iniziale.'))
 const edges=network44(g,a.day,b.day,code),box=$('edges44')
 write('window',period+' · date incluse')
 box.replaceChildren()
 const short=k=>by[k]?k+' '+(by[k].name!==by[k].latin?by[k].name:by[k].common):k
 const kinds={caccia:'catture',frutto:'frutti consumati',pascolo:'pasti',visita:'visite',dispersione:'germinazioni da uccelli',impollinazione:'germinazioni da bombi',polline:'incroci germinati'}
 for(const [x,y,t,count] of edges){
  const btn=document.createElement('button'),bar=document.createElement('i'),target=x===code?y:x
  btn.disabled=!by[target]||target===code
  btn.textContent=(x===code?x:short(x))+' → '+(y===code?y:short(y))+' · '+kinds[t]+' '+count
  bar.style.width=Math.max(1,count*100/edges[0][3])+'%';if(y===code)bar.style.background='#e7b577'
  btn.append(bar);box.append(btn)
  btn.onclick=action(()=>{s.code=target;s.other=code;box.scrollTop=0})
 }
 const incoming=edges.filter(e=>e[1]===code&&e[2]==='caccia').reduce((n,e)=>n+e[3],0)
 const meals=edges.filter(e=>e[0]===code&&['caccia','frutto','pascolo'].includes(e[2]))
 const total=meals.reduce((n,e)=>n+e[3],0)
 const pollen=edges.filter(e=>e[1]===code&&e[2]==='polline')
 write('note',!edges.length?'Nessuna interazione registrata nell’intervallo.':plant?
 (n.wood?'I frutti consumati e i semi germinati sono conteggi distinti.':'Donatori di polline da '+pollen.length+' rami, di cui '+pollen.filter(e=>e[0]!==code).length+' esterni al ramo.'):
 (total?'Su '+total+' pasti e catture, il '+Math.round(100*meals[0][3]/total)+'% riguarda '+short(meals[0][1])+'. ':'')+'Catture subite dal ramo · '+incoming+'.')
 function draw(which,row,f){
  const canvas=$(which==='A'?'left44':'right44'),sample=f.samples[row.code]
  canvas.width=plant?224:176;canvas.height=plant?160:112
  write('label'+which,row.code+' · G'+f.day+(sample?' · #'+(plant?sample:sample.id):' · assente'))
  if(!sample){
   const c=canvas.getContext('2d');c.fillStyle='#0c2024';c.fillRect(0,0,224,160);c.fillStyle='#c0cfb7';c.font='14px monospace';c.textAlign='center';c.fillText('Nessun campione',canvas.width/2,canvas.height/2)
   return []
  }
  if(plant){
   const r=m.herb.records[sample];botanical43(canvas,r,0,false)
   return Array.from(r.dna,(v,j)=>[['Portamento','Foglia','Pigmento','Taglia','Ritardo','Aridità'][j],[['Eretto','Espanso','Pendulo','Ramificato'],['Stretta','Ovale','Lobata','Dentata'],['Ocra','Viola','Rosa','Avorio','Arancio']][j]?.[+v]??v])
  }
  const v=sample.v;portrait23(canvas,v,0)
  return [...Object.entries(parts21).map(([k,labels])=>[labels[0],labels[v[k]+1]]),['Taglia',v.mass],['Età',v.onto.age]]
 }
 const left=draw('A',current,b),right=draw('B',other,$('early44').checked?a:b),table=$('diff44')
 table.replaceChildren()
 let different=0
 for(let j=0;j<Math.max(left.length,right.length);j++){
  const row=table.insertRow(),x=left[j]?.[1],y=right[j]?.[1]
  if(x!=null&&y!=null&&x!==y){row.className='different';if(plant||j<7)different++}
  for(const t of [(left[j]||right[j])[0],x??'—',y??'—'])row.insertCell().textContent=t
 }
 write('summary',left.length&&right.length?different+' su '+(plant?6:7)+' caratteri diversi fra gli esemplari.':'Prova altre date per confrontare due esemplari.')
 write('foot','Rilievi ogni 6 giorni e durante gli eventi geologici · '+(s.end<0?'ultimo rilievo automatico':'data finale fissata')+' · oggi G'+m.t+'. '+(plant?'Tavole adulte ricostruite.':'Taglia ed età escluse dal conteggio dei caratteri.')+' Le celle comuni alle due date non provano una presenza continua.')
 const base='atlante-'+code+'-G'+a.day+'-G'+b.day
 $('export44').onclick=()=>file(base+'-relazioni.csv',['da,a,azione,eventi,inizio,fine',...edges.map(e=>[...e,a.day,b.day].join(','))].join('\n'),'text/csv')
 $('places44').onclick=()=>{
  const data=['giorno,ramo,x,y']
  for(const f of frames.slice(s.start,stop+1))for(const k of new Set([code,mode===3?partner.code:other.code]))for(const i of f.cells[k]||[])data.push([f.day,k,i%W,Math.floor(i/W)].join(','))
  file(base+'-areali.csv',data.join('\n'),'text/csv')
 }
 $('png44').onclick=()=>{
  const out=document.createElement('canvas'),scale=Math.ceil(880/W)
  out.width=W*scale;out.height=H*scale+96
  const c=out.getContext('2d');c.imageSmoothingEnabled=false;c.fillStyle='#10292e';c.fillRect(0,0,out.width,out.height);c.drawImage(cv,0,48,out.width,H*scale)
  c.fillStyle='#ffdc91';c.font='24px Georgia';c.fillText(code+' '+current.name+' · '+period+' · carta G'+frame.day+(mode===3?' · '+partner.code+' · '+grain+'×'+grain:''),14,32,out.width-28)
  c.font='19px monospace';let x=15
  for(const el of key.children){c.fillStyle=el.style.color;c.fillText(el.textContent,x,out.height-16);x+=c.measureText(el.textContent).width}
  out.toBlob(blob=>file(base+'.png',blob,'image/png'))
 }
}
$('step44').onclick=()=>fastForward(6)
$('month44').onclick=()=>fastForward(30)
if(document.body.dataset.demo==='guide'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'guideRidge')
}

function stopStudy45(message='Prova interrotta. Nessun risultato parziale archiviato.'){
 const job=window.activeStudy45
 if(job){job.worker.terminate();URL.revokeObjectURL(job.url);window.activeStudy45=null}
 $('stop45').disabled=true;$('run45').disabled=false;$('run46').disabled=false;$('progress45').textContent=message
}
function startStudy45(study){
 if(window.activeStudy45||window.job46)return
 pause()
 const source=$('engine45').textContent.split('/* END_MODEL_45 */')[0]+
 '\nself.onmessage=e=>{const result=forecast45(e.data,step=>postMessage({step}));postMessage({result})}'
 const url=URL.createObjectURL(new Blob([source],{type:'text/javascript'}))
 const world=m
 try{
  const worker=new Worker(url)
  window.activeStudy45={worker,url}
  $('run46').disabled=true;$('run45').disabled=true;$('stop45').disabled=false
  $('progress45').textContent='Preparazione delle copie al G'+study.report.day+'…'
  worker.onerror=e=>{if(window.activeStudy45?.worker===worker)stopStudy45('Prova non completata · '+e.message)}
  worker.onmessage=({data})=>{
   if(window.activeStudy45?.worker!==worker||world!==m)return
   if(data.step){$('progress45').textContent=study.report.code+' · giorni simulati per coppie '+data.step+' / '+study.days*study.reps;return}
   study.result=data.result
   m.natural.trials.push(study);state45.trial=m.natural.trials.length-1
   stopStudy45('Prova archiviata · '+study.report.code+' · G'+study.report.day)
   results45();library46()
  }
  worker.postMessage({world,code:study.report.code,plan:study.plan,reps:study.reps,days:study.days})
 }catch(e){URL.revokeObjectURL(url);stopStudy45('Impossibile avviare la prova · '+e.message)}
}
function label45(plan){
 const value=x=>typeof x==='boolean'?x?'attiva':'sospesa':x
 return plan.label+' · controllo '+value(plan.base)+' → prova '+value(plan.change)
}
function follow45(t){
 if(t.caution)return t.caution
 if(t.reps===1)return 'Ripeti su tre coppie per verificare se la direzione cambia con il flusso casuale.'
 if(t.result.ties===t.reps&&t.days<120)return 'Estendi la durata per cercare un eventuale effetto ritardato.'
 return 'Ripeti lo stesso confronto in un nuovo mondo, con un altro seme e la stessa geografia.'
}
function paper45(t){
 const {report:r,plan:p,result:v}=t
 const text=['# '+r.code+' · '+r.name,'Ecotono · seme '+t.seed+' · '+({ridge:'montagne',coast:'costa',isles:'arcipelago'}[t.kind]||t.kind)+' · G'+r.day,t.reason,...r.lines,'## Ipotesi',p.reason,label45(p),t.prediction,t.caution]
 if(v)text.push('## Esito',v.verdict+' · differenza media '+v.mean.toFixed(2)+' viventi.',...v.runs.map((run,i)=>'Coppia '+(i+1)+' · stato casuale '+run.rng+' · controllo '+run.series.at(-1)[0]+' · trattamento '+run.series.at(-1)[1]+' · differenza '+run.delta+'.'),'Stesso stato iniziale per i due bracci. Le coppie successive variano il flusso casuale del modello, mantenendo lo stesso mondo. Il confronto include effetti indiretti. Non è una prova di significatività statistica.')
 if(v)text.push('## Verifica successiva',follow45(t))
 file('naturalista-'+r.code+'-G'+r.day+'.md',text.filter(Boolean).join('\n\n'),'text/markdown')
}
function results45(){
 const trials=m.natural.trials,box=$('results45')
 box.hidden=!trials.length
 if(!trials.length)return
 const k=trials[state45.trial]?state45.trial:trials.length-1,t=trials[k],r=t.result
 const pick=$('archive45')
 pick.replaceChildren(...trials.map((a,i)=>new Option((i+1)+' · '+a.report.code+' · G'+a.report.day+' · '+a.plan.label,i)).reverse())
 pick.value=k;pick.onchange=()=>{state45.trial=+pick.value;results45()}
 const c=$('plot45').getContext('2d'),colors=['#71cfba','#ffc676']
 const avg=Array.from({length:t.days+1},(_,j)=>[0,1].map(b=>r.runs.reduce((n,x)=>n+x.series[j][b],0)/t.reps))
 const yMax=Math.max(1,...avg.flat()),yMin=Math.max(0,Math.floor(Math.min(...avg.flat())*.96))
 c.fillStyle='#0a1e22';c.fillRect(0,0,600,152);c.font='14px monospace'
 for(let i=0;i<4;i++){
  const y=12+i*36;c.fillStyle='#2d5050';c.fillRect(63,y,526,1)
  c.fillStyle='#c9dcd2';c.fillText((yMax-i*(yMax-yMin)/3).toFixed(1),4,y+4,55)
 }
 for(let b=0;b<2;b++){
  c.strokeStyle=colors[b];c.lineWidth=3;c.beginPath();c.setLineDash(b?[6,4]:[])
  avg.forEach((v,j)=>c.lineTo(63+526*j/t.days,120-108*(v[b]-yMin)/(yMax-yMin)));c.stroke()
 }
 c.setLineDash([]);c.fillText('G'+t.report.day,62,143);c.fillText('G'+(t.report.day+t.days),530,143)
 $('legend45').textContent='Viventi medi · verde controllo · oro tratteggiato prova'
 $('verdict45').textContent=t.report.name+' · '+r.verdict
 $('evidence45').textContent=label45(t.plan)+'. '+t.prediction+' Δ medio '+(r.mean>0?'+':'')+r.mean.toFixed(2)+' viventi. '+r.agree+' su '+t.reps+' nella direzione prevista, '+r.ties+' in parità. '+follow45(t)
 $('pairs45').textContent=r.runs.map((a,i)=>'C'+(i+1)+' · '+a.series.at(-1).join(' → ')).join('   /   ')
 $('paper45').onclick=()=>paper45(t)
 $('data45').onclick=()=>{
  const lines=['seme,ramo,fattore,base,trattamento,coppia,stato_casuale,giorno,controllo,prova,delta']
  r.runs.forEach((run,i)=>run.series.forEach(([a,b],j)=>lines.push([t.seed,t.report.code,t.plan.key,t.plan.base,t.plan.change,i+1,run.rng,t.report.day+j,a,b,b-a].join(','))))
  file('prova-'+t.report.code+'-G'+t.report.day+'.csv',lines.join('\n'),'text/csv')
 }
}
function show45(rows){
 const s=state45,selected=rows.find(a=>a.code===s.code)||rows[0],{code,plant,n}=selected
 const report=report45(m,code),plan=report.plans.find(a=>a.key===s.key)||report.plans[0]
 const redraw=()=>show45(rows)
 const papers=m.natural.papers,ed=$('edition45')
 $('caption45').textContent='Monografie automatiche · '+papers.length+' edizioni · ultima al G'+papers.at(-1).report.day
 function openEdition(){
  const t=papers[s.edition]||papers.at(-1),q=t.report
  ed.value=papers.indexOf(t)
  $('historic45').textContent=[t.reason,...q.lines,t.plan.reason,label45(t.plan),t.prediction].join('\n')
  $('download45').onclick=()=>paper45(t)
  $('review45').onclick=()=>{pause();s.code=q.code;s.key=t.plan.key;$('days45').value=t.days;redraw();$('field45').scrollIntoView()}
 }
 const library=$('library45')
 function loadEditions(){
  if(!library.open)return
  ed.replaceChildren(...papers.map(({report:r},i)=>new Option('G'+r.day+' · '+r.code+' · '+r.name,i)).reverse())
  openEdition()
 }
 ed.onchange=()=>{pause();s.edition=+ed.value;openEdition()}
 library.ontoggle=loadEditions;loadEditions()
 function select(k){pause();s.code=k;s.key='';redraw()}
 const pick=$('tax45'),factor=$('factor45')
 pick.replaceChildren(...rows.map(a=>new Option(a.code+' · '+a.name,a.code)))
 pick.value=code;pick.onchange=()=>select(pick.value)
 $('title45').textContent=report.name
 $('date45').textContent='Giorno '+m.t+' · seme '+m.seed
 $('story45').replaceChildren(...report.lines.map(line=>{const p=document.createElement('p');p.textContent=line;return p}))
 const canvas=$('art45')
 if(plant){canvas.width=224;canvas.height=160;botanical43(canvas,m.herb.records[n.rep],0,false)}
 else portrait23(canvas,n.last.v,0)
 $('artLabel45').textContent=plant?'Tavola adulta · #'+n.rep:'Ultimo ritratto · #'+n.last.id
 const filter=$('filter45'),notes=m.natural.notes.filter(a=>!filter.checked||a.code===code),box=$('notes45')
 filter.onchange=redraw
 $('count45').textContent=notes.length+' segnalazioni'
 box.replaceChildren(...notes.slice(-80).reverse().map(e=>{
  const b=document.createElement('button');b.textContent='G'+e.from+'–'+e.day+' · '+e.code+' · '+e.kind+' '+e.x+' → '+e.y
  b.onclick=()=>select(e.code);return b
 }))
 if(!notes.length)box.textContent='Nessun cambiamento oltre le soglie. Nuovo confronto al prossimo rilievo.'
 $('log45').onclick=()=>file('diario-'+m.seed+'.csv',['inizio,fine,ramo,evento,prima,dopo',...notes.map(e=>[e.from,e.day,e.code,e.kind,e.x,e.y].join(','))].join('\n'),'text/csv')
 $('guideLink45').onclick=()=>{pause();state44.code=code;show44(rows);$('guide44').scrollIntoView()}
 $('back45').onclick=()=>{select(state44.code);$('field45').scrollIntoView()}
 factor.replaceChildren(...report.plans.map((p,j)=>new Option((j?'':'★ ')+p.label,p.key)))
 factor.value=plan.key;factor.onchange=()=>{pause();s.key=factor.value;redraw()}
 $('why45').textContent=plan.reason
 $('test45').textContent=label45(plan)
 const days=+$('days45').value,reps=+$('reps45').value
 $('days45').onchange=$('reps45').onchange=redraw
 const prediction='Previsione al G'+(m.t+days)+' · '+(plan.sign>0?'più':'meno')+' viventi di '+code+' rispetto al controllo.'
 const season=Array.from({length:days},(_,i)=>(m.t+i+1)%120)
 let caution=''
 if(n.wood&&plan.key==='threshold'&&!season.some(d=>d<35))caution='Il periodo esclude la germinazione delle legnose. Estendi la prova fino alla prossima stagione.'
 else if(n.wood&&plan.key==='carry'&&days<120)caution='Per includere trasporto e germinazione prova anche 120 giorni.'
 else if(plant&&!n.wood&&plan.key!=='rain'&&!season.some((d,i)=>d<65&&i+4<days))caution='Il periodo potrebbe essere troppo breve per produrre e far germinare nuovi semi.'
 else if(!n.n)caution='L’assenza iniziale limita la prova. Osserva anche eventuali ritorni.'
 $('prediction45').textContent=prediction+' '+caution
 const study={report,plan,days,reps,prediction,caution,seed:m.seed,kind:m.rad.kind}
 $('text45').onclick=()=>paper45(study)
 $('run45').onclick=()=>startStudy45(study)
 results45()
}
$('stop45').onclick=()=>stopStudy45()
$('week45').onclick=()=>fastForward(6)
$('month45').onclick=()=>fastForward(30)
if(document.body.dataset.demo==='field'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'guideRidge')
}

function signed46(x){return (x>0?'+':'')+Number(x.toFixed(2)).toLocaleString('it')}
function protocol46(q,i){
 const p=q.plans[i]
 return label45(p)+' · previsione di '+(p.sign>0?'più ':'meno ')+faculty46[i][3]+'.'
}
function stop46(text='Campagna interrotta. Le prove incomplete non sono archiviate.'){
 const job=window.job46
 if(job){job.worker.terminate();URL.revokeObjectURL(job.url);window.job46=null}
 $('stop46').disabled=true;$('run46').disabled=false;$('run45').disabled=false
 $('status46').textContent=text
}
function start46(params){
 if(window.job46||window.activeStudy45)return
 pause()
 const source=$('engine45').textContent.split('/* END_MODEL_45 */')[0]+
 '\nself.onmessage=e=>{const outcome=campaign46(e.data,step=>postMessage(step));postMessage({outcome})}'
 const url=URL.createObjectURL(new Blob([source],{type:'text/javascript'})),world=m
 try{
  const worker=new Worker(url)
  window.job46={worker,url}
  $('stop46').disabled=false;$('run46').disabled=$('run45').disabled=true
  $('status46').textContent='Preparazione delle copie al G'+world.t+'…'
  worker.onerror=e=>{if(window.job46?.worker===worker)stop46('Campagna non completata · '+e.message)}
  worker.onmessage=({data})=>{
   if(window.job46?.worker!==worker||world!==m)return
   if(data.step){
    $('status46').textContent=faculty46[data.lead][1]+' · '+data.step+' / '+(params.team.length*params.reps*params.days)+' passi di simulazione'
    return
   }
   const lib=m.natural.academy
   state46.book='C'+lib.campaigns.length
   lib.campaigns.push(data.outcome)
   $('search46').value=$('type46').value=''
   stop46('Campagna conclusa · verbale in biblioteca')
   library46();$('list46').scrollTop=0
  }
  worker.postMessage({world,...params})
 }catch(e){URL.revokeObjectURL(url);stop46('Avvio non riuscito · '+e.message)}
}
function show46(rows){
 const s=state46,artists=$('faculty46'),lead=s.lead
 if(!artists.childElementCount)faculty46.forEach((f,i)=>{
  const button=document.createElement('button'),cv=document.createElement('canvas'),desc=document.createElement('span')
  scholar46(cv,i)
  const name=document.createElement('strong'),stat=document.createElement('em')
  name.textContent=f[0];desc.append(name,f[1],stat);button.append(cv,desc);artists.append(button)
 })
 const plants=rows.filter(v=>v.plant)
 if(!plants.length){$('academy46').hidden=true;return}
 function bind(id,key,opts,base){
  const el=$(id)
  s[key]=opts.find(v=>v.code===s[key])?.code||base.code
  el.replaceChildren(...opts.map(v=>new Option(v.code+' · '+v.name,v.code)))
  el.value=s[key];el.onchange=()=>{pause();s[key]=el.value;show46(rows)}
 }
 bind('fauna46','animal',rows.filter(v=>!v.plant),rows[0])
 bind('flora46','plant',plants,plants.find(v=>v.n.k===1)||plants[0])
 const q=brief46(m,s.animal,s.plant)
 $('date46').textContent='COLLEGIO DEI NATURALISTI  /  G'+m.t+'  /  SEME '+m.seed
 faculty46.forEach((f,i)=>{
  const b=artists.children[i]
  b.setAttribute('aria-pressed',String(i===lead))
  b.querySelector('em').textContent=q.stats[i]+' '+f[2].toLowerCase()
  b.onclick=()=>{pause();s.lead=i;show46(rows)}
 })
 $('author46').textContent=faculty46[lead][0]+' · '+faculty46[lead][1]
 $('view46').textContent=q.review[lead]+' '+q.plans[lead].reason
 const peer=[3,2,1,0,0][lead]
 $('debate46').textContent=faculty46[peer][0]+' osserva\n'+q.review[peer]
 $('folio46').textContent=lead===4?'Apri registro fossile ↓':'Apri monografia ↓'
 $('folio46').onclick=()=>{
  pause()
  if(lead===4){$('lab37').scrollIntoView();return}
  state45.code=[1,2].includes(lead)?s.plant:s.animal;state45.key='';show45(rows);$('field45').scrollIntoView()
 }
 function schedule(){
  const team=$('team46').value==='single'?[lead]:Array.from($('team46').value,Number)
  const days=+$('days46').value,reps=+$('reps46').value
  $('method46').textContent='Protocollo · '+team.length+(team.length===1?' prova × ':' prove × ')+reps+(reps===1?' coppia × ':' coppie × ')+days+' giorni'
  $('plan46').textContent=team.map(i=>faculty46[i][1]+' · '+protocol46(q,i)).join('\n')+
   (team.includes(4)&&days<12?'\nLe sepolture recenti richiedono un periodo più lungo per maturare.':'')+
   (team.includes(1)&&q.plans[1].key==='threshold'&&days<120?'\nValuta 120 giorni per includere la stagione di germinazione delle legnose.':'')
  $('run46').onclick=()=>start46({animal:q.animal,plant:q.plant,team,days,reps,title:$('name46').value.trim()||'Indagine '+q.animal+' e '+q.plant+' · G'+q.day})
 }
 for(const id of ['team46','days46','reps46'])$(id).onchange=schedule
 schedule();library46()
}
function pages46(){
 const natural=m.natural,lib=natural.academy,pages=[]
 function add(id,type,day,title,lines,study=null){
  pages.push({id,type,day,title,lines,study})
 }
 function heading(q){return 'G'+q.day+' · seme '+q.seed+' · '+q.scale*40+' × '+q.scale*25+' · '+q.animal+' '+q.names[0]+' / '+q.plant+' '+q.names[1]}
 for(const [j,q] of lib.issues.entries()){
  add('I'+j,'Atti',q.day,'Seduta '+(j+1)+' · '+q.animal+' e '+q.plant,[heading(q),...faculty46.map(([name,field,,unit],i)=>name+' · '+field+' · '+q.stats[i]+' '+unit+'. '+q.review[i]+' '+protocol46(q,i))])
 }
 for(const [j,t] of natural.papers.entries())add('M'+j,'Monografie',t.report.day,t.report.code+' · '+t.report.name,[t.reason,...t.report.lines,t.plan.reason,label45(t.plan),t.prediction])
 for(const [j,t] of natural.trials.entries())add('T'+j,'Prove',t.report.day,t.report.code+' · '+t.plan.label,[...t.report.lines,t.plan.reason,label45(t.plan),t.prediction,t.result.verdict+' · Δ medio '+signed46(t.result.mean)+' viventi.',follow45(t)])
 for(const [j,t] of lib.campaigns.entries()){
  const q=t.brief
  const lines=[heading(q)+' · fino al G'+(q.day+t.days)+' · coppie per prova '+t.reps+'.',
   'Differenze finali medie fra trattamento e controllo. Ogni riga varia un solo fattore. Le aree sono quadrati 5 × 5 e i fossili si riferiscono a tutto il mondo.']
  for(const a of t.studies){
   const i=a.lead,d=a.delta
   const control=a.runs.reduce((n,r)=>n+r.series.at(-1)[0][i],0)/t.reps
   lines.push(faculty46[i][0]+' · '+protocol46(q,i)+' '+a.verdict+'. Media finale '+Number(control.toFixed(2))+' → '+Number((control+d[i]).toFixed(2))+'.'+(a.temporary?' Differenze transitorie in '+a.temporary+' coppie con parità finale.':''))
   let finding='',detail='',repeat=''
   const diff=k=>signed46(d[k])
   if(!d[1]&&d[2]){
    finding='Stessa abbondanza, diversità diversa'
    detail='Il ramo '+q.plant+' presenta lo stesso numero medio di piante nei due bracci. La differenza fra i genotipi distinti è '+diff(2)+'.'
    repeat='Verificare se la differenza persiste nella prossima stagione di germinazione.'
   }else if(d[0]*d[3]<0){
    finding='Abbondanza e areale divergono'
    detail='Il ramo '+q.animal+' mostra scarti di segno opposto. Viventi '+diff(0)+' e quadrati occupati '+diff(3)+'.'
    repeat='Ripetere su un altro seme e confrontare anche le carte storiche.'
   }else if(d[0]*d[4]<0){
    finding='Viventi e fossili in controtendenza'
    detail='Differenza di viventi del ramo '+q.animal+' pari a '+diff(0)+'. Differenza di fossili maturi nel mondo pari a '+diff(4)+'. I reperti includono morti precedenti alla prova e specie diverse.'
    repeat='Prolungare la prova per osservare la maturazione dei resti più recenti.'
   }else if(a.temporary){
    finding='Scarto transitorio'
    detail='In '+a.temporary+' delle '+t.reps+' coppie è stata osservata una differenza intermedia scomparsa alla fine.'
    repeat='Esaminare la serie giornaliera prima di cambiare la durata della prova.'
   }else if(a.verdict==='Direzione opposta'||a.verdict==='Esiti misti'){
    finding='Previsione da riesaminare'
    detail=a.verdict+' · differenza media '+diff(i)+' per '+faculty46[i][3]+'.'
    repeat='Ripetere su più coppie e su nuovi mondi prima di riformulare la previsione.'
   }
   if(finding){
    const pairs=a.runs.map((r,k)=>{
     const [a,b]=r.series.at(-1)
     return 'Coppia '+(k+1)+' · '+faculty46.map((f,j)=>f[2]+' '+a[j]+' → '+b[j]).join(' · ')
    })
    add('D'+j+'-'+i,'Scoperte',q.day,finding,[heading(q)+' · fino al G'+(q.day+t.days),faculty46[i][0]+' · '+protocol46(q,i),detail,...pairs,repeat,'Fonte · '+t.title+' · osservazione esplorativa su un singolo mondo.'])
    pages.at(-1).source='C'+j
   }
   if(d[0]*d[3]<0)lines.push('Zoologia ed ecologia · abbondanza e territorio variano in direzioni opposte nella prova '+q.plans[i].label+'.')
   if(!d[1]&&d[2])lines.push('Botanica e genetica · il numero medio di piante resta invariato, ma i genotipi cambiano di '+signed46(d[2])+' nella prova '+q.plans[i].label+'.')
   if(d[0]*d[4]<0)lines.push('Paleontologia · i fossili dell’intero mondo e i viventi del ramo animale variano in senso opposto. I reperti includono morti precedenti alla prova.')
  }
  lines.push('Le coppie condividono il mondo di partenza. Per verificare la generalità dei risultati ripetere su altri semi.')
  add('C'+j,'Campagne',q.day,t.title,lines,t)
 }
 return pages.reverse().sort((a,b)=>b.day-a.day)
}
function library46(){
 const s=state46,marks=m.natural.academy.marks,list=$('list46'),query=$('search46').value.trim().toLowerCase(),type=$('type46').value
 const all=pages46(),pages=all.filter(p=>(!type||(type==='Preferiti'?marks[p.id]?.star:p.type===type))&&[p.title,p.type,'G'+p.day,...p.lines,marks[p.id]?.note].join(' ').toLowerCase().includes(query))
 const current=pages.find(p=>p.id===s.book)||pages[0]
 $('found46').textContent=pages.length+' opere su '+all.length
 const scroll=list.scrollTop
 list.replaceChildren(...pages.map(p=>{
  const b=document.createElement('button');b.setAttribute('aria-pressed',String(p===current))
  b.textContent=(marks[p.id]?.star?'★ ':'')+'G'+p.day+' · '+p.type+' · '+p.title
  b.onclick=()=>{pause();s.book=p.id;library46()};return b
 }))
 list.scrollTop=scroll
 $('index46').onclick=()=>{
  const text=['giorno,tipo,titolo,preferito,nota']
  for(const p of pages)text.push([p.day,p.type,p.title,marks[p.id]?.star?1:0,marks[p.id]?.note||''].map(v=>'"'+String(v).replace(/^[=+@-]/,"'$&").replaceAll('"','""')+'"').join(','))
  file('indice-'+m.seed+'.csv',text.join('\n'),'text/csv')
 }
 $('volume46').hidden=!current
 if(!current)return
 const {id,title,lines,study:t,day}=current,body=$('body46'),input=$('note46')
 $('title46').textContent=title
 $('source46').hidden=!current.source
 $('source46').onclick=()=>{s.book=current.source;$('type46').value='Campagne';$('search46').value='';library46();list.querySelector('[aria-pressed=true]')?.scrollIntoView({block:'nearest'})}
 const mark=marks[id]||{star:false,note:''}
 if(input.dataset.key!==id){
  input.dataset.key=id;input.value=mark.note;$('saved46').textContent='';body.scrollTop=0
 }
 input.onfocus=()=>{pause();s.book=id}
 $('annotate46').onclick=()=>{marks[id]={...mark,note:input.value.trim()};library46();$('saved46').textContent='Nota salvata'}
 $('mark46').textContent=mark.star?'★ Preferito':'☆ Preferito'
 $('mark46').onclick=()=>{marks[id]={...mark,star:!mark.star};library46()}
 const paras=lines.map(line=>{const p=document.createElement('p');p.textContent=line;return p})
 body.replaceChildren(...paras)
 $('csv46').hidden=!t
 const tableRows=[]
 if(t){
  const table=document.createElement('table')
  tableRows.push(['Prova',...faculty46.map(f=>f[2])])
  for(const a of t.studies)tableRows.push([t.brief.plans[a.lead].label,...a.delta.map(signed46)])
  for(const [j,row] of tableRows.entries()){
   const tr=table.insertRow()
   row.forEach((value,i)=>{
    const cell=document.createElement(j?'td':'th');cell.textContent=value
    if(i&&j)cell.className=value.startsWith('+')?'pos':value.startsWith('-')?'neg':''
    tr.append(cell)
   })
  }
  paras[1].after(table)
  $('csv46').onclick=()=>{
   const q=t.brief,data=['seme,animale,pianta,fattore,base,prova,coppia,stato_casuale,giorno,braccio,animali,piante,genotipi,aree,fossili']
   for(const a of t.studies){
    const p=q.plans[a.lead]
    a.runs.forEach((r,j)=>r.series.forEach((pair,d)=>pair.forEach((values,b)=>data.push([q.seed,q.animal,q.plant,p.key,p.base,p.change,j+1,r.rng,q.day+d,b?'prova':'controllo',...values].join(',')))))
   }
   file('campagna-'+m.seed+'-'+id+'.csv',data.join('\n'),'text/csv')
  }
 }
 $('md46').onclick=()=>{
  const text=['# '+title,current.type+' · G'+day,...lines]
  if(t)text.splice(4,0,tableRows.map((row,j)=>'| '+row.join(' | ')+' |'+(j?'':'\n|'+row.map(()=> '---').join('|')+'|')).join('\n'))
  if(mark.note)text.push('## Nota di ricerca',mark.note)
  file('biblioteca-'+m.seed+'-'+id+'.md',text.join('\n\n'),'text/markdown')
 }
}
for(const id of ['search46','type46'])$(id).oninput=()=>{pause();state46.book=null;$('list46').scrollTop=0;library46()}
$('week46').onclick=()=>fastForward(6)
$('month46').onclick=()=>fastForward(30)
$('books46').onclick=()=>$('shelf46').scrollIntoView()
$('stop46').onclick=()=>stop46()
if(document.body.dataset.demo==='academy'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'guideRidge')
}

// Percorso museale. Le collezioni si ricavano dai dati del mondo, senza duplicare gli archivi.
function show47(){
 const s=galleryState47,frames=m.guide.frames,last=frames.length-1,stop=s.to<0?last:s.to
 const room=s.room,items=[],pick=$('pick47')
 $('date47').textContent='COLLEZIONI DELLA RISERVA  /  G'+m.t+'  /  SEME '+m.seed
 Array.from($('rooms47').children).forEach((el,k)=>{
  el.setAttribute('aria-pressed',String(room===k))
  el.onclick=()=>{pause();enter47(k)}
 })
 $('period47').hidden=room!==3
 if(room===0)for(const n of m.tree.nodes){
  const name=title42(m,n)
  items.push({key:'R'+(1+n.id),name,n,label:'R'+(1+n.id)+' · '+name+(n.n?'':' †')})
 }
 if(room===1)for(const n of m.herb.nodes){
  const name=m.herb.names[n.key]||n.name
  items.push({key:'V'+(n.id+1),name,n,label:'V'+(n.id+1)+' · '+name+(n.n?'':' †')})
 }
 if(room===2)for(const f of m.strata.bones)if(f.mature&&!f.lost){
  const name=m.eco.catalog[f.sp].name
  items.push({key:'F'+(f.n+1),name,label:'#'+f.id+' · '+name+' · G'+f.mature,f})
 }
 if(room===3){
  const dates=frames.map((a,i)=>[i,'G'+a.day])
  for(const [id,list,val] of [['from47',dates.slice(0,stop+1),s.from],['to47',dates.slice(s.from),stop]]){
   const el=$(id);el.replaceChildren(...list.map(([i,v])=>new Option(v,i)));el.value=val
   el.onchange=()=>{pause();if(id==='from47')s.from=+el.value;else s.to=+el.value===last?-1:+el.value;choose47(0)}
  }
  $('lost47').onchange=()=>{pause();choose47(0)}
  const key=s.from+'-'+stop
  if(s.sitesKey!==key){s.sitesKey=key;s.sites=sites47(m,s.from,stop)}
  for(const site of s.sites){
   if($('lost47').checked&&!site.loss)continue
   const name=habitats47[site.type]+' · '+site.x+', '+site.y
   items.push({site,key:'S'+site.key,name,label:name+(site.loss?' · scomparsa locale':site.changed?' · mutato':'')})
  }
 }
 if(s.key!=null){
  const k=items.findIndex(v=>v.key===s.key)
  if(k>=0){s.page=Math.floor(k/3);s.which=k%3}
 }
 const index=Math.max(0,Math.min(items.length-1,s.page*3+s.which))
 s.items=items;s.which=index%3;s.page=Math.floor(index/3);s.key=items[index]?.key
 if(s.goal==null)s.x=104+136*s.which
 s.pageItems=items.slice(3*s.page,3*s.page+3)
 if(!s.hall||s.previous!==room){
  s.hall=document.createElement('canvas');hall47(s.hall,room);s.previous=room
 }
 if(!s.visitor)s.visitor=document.createElement('canvas')
 for(const e of s.pageItems){
  e.cv=document.createElement('canvas')
  if(room===3)e.scenes=[scene47(m,e.site,s.from),scene47(m,e.site,stop)]
  paint47(e,e.cv,0,false)
 }
 pick.replaceChildren(...items.map((e,i)=>new Option(e.label,i)))
 pick.disabled=!items.length
 pick.onchange=()=>{pause();choose47(+pick.value)}
 detail47()
 draw47(0)
}
function choose47(index){
 const s=galleryState47
 s.page=Math.floor(index/3);s.which=index%3;s.key=null;s.flip=false
 s.x=104+s.which*136;s.goal=null;show47()
}
function enter47(room,back=false){
 const s=galleryState47
 s.room=(room+4)%4;s.flip=false;s.goal=null;s.key=null;s.page=0;s.which=0;s.x=104
 show47()
 if(back&&s.items.length)choose47(s.items.length-1)
}
function advance47(d){
 pause()
 const s=galleryState47,k=s.page*3+s.which+d
 if(k<0||k>=s.items.length)enter47(s.room+d,d<0)
 else if(Math.floor(k/3)!==s.page)choose47(k)
 else{s.goal=104+136*(k%3);s.face=d}
 $('hall47').focus({preventScroll:true})
}
function paint47(e,cv,f,flip){
 const {room}=galleryState47
 if(room===0){portrait23(cv,(flip?e.n.first:e.n.last).v,f);return}
 if(room===1){
  if(cv.width!==224||cv.height!==160){cv.width=224;cv.height=160}
  botanical43(cv,m.herb.records[e.n.rep],f,flip);return
 }
 if(room===2){
  const q=e.f
  e.v??={...phenotype(m,q,true,undefined,q.age),shape:q.shape*100,diet:q.diet*100}
  if(flip)portrait23(cv,e.v,f)
  else{
   if(cv.width!==176||cv.height!==112){cv.width=176;cv.height=112}
   slab37(cv,q,e.v,m.strata.layers[q.layer].rock)
  }
  return
 }
 landscape47(cv,e.scenes[+flip],f)
}
function detail47(){
 const s=galleryState47,room=s.room,e=s.pageItems[s.which],flip=!!s.flip
 const cv=$('object47'),k=s.page*3+s.which
 $('pick47').value=k
 $('place47').textContent='Sala '+['I','II','III','IV'][room]+' · '+(e?k+1:0)+' / '+s.items.length
 $('tag47').textContent=['FAUNA','COLLEZIONE BOTANICA','PALEONTOLOGIA','DIORAMA'][room]+(e?'   /   '+e.key:'')
 $('title47').textContent=e?.name||'In attesa di reperti'
 for(const key of ['inspect47','go47','flip47','png47'])$(key).disabled=!e
 cv.hidden=!e;cv.style.display=e?'block':'none'
 if(!e){
  $('facts47').textContent=room===2?'Nessun fossile maturo conservato. Avanza di 30 giorni per seguire sepoltura e fossilizzazione.':'Nessun settore soddisfa il filtro. Prova altre date o disattiva il filtro.'
  return
 }
 const n=e.n
 let text='',swap='',action=''
 if(room===0){
  const a=flip?n.first:n.last
  text=(flip?'Primo':'Ultimo')+' ritratto · G'+a.day+' · #'+a.id+'\n'+n.family+' · '+n.n+' viventi · picco '+n.peak+(n.end===null?'':' · assente dal G'+n.end)+'.'
  swap=flip?'Ultimo ritratto':'Primo ritratto';action='Genealogia'
 }else if(room===1){
  const r=m.herb.records[n.rep]
  text=n.common+' · #'+r.id+' · G'+r.seen+'\n'+(flip?'Fase osservata':'Ricostruzione adulta')+' · DNA '+r.dna+' · '+n.n+' viventi · '+n.seeds+' semi in attesa.'
  swap=flip?'Tavola adulta':'Fase osservata';action='Erbario'
 }else if(room===2){
  const f=e.f
  text=(flip?'Ricostruzione in vita':'Scheletro schematico')+' · #'+f.id+' · '+rocks37[m.strata.layers[f.layer].rock]+' · qualità '+f.quality+'%.\nMorte G'+f.day+' · sepoltura G'+f.buried+' · fossile G'+f.mature+' · sito '+f.i%W+', '+Math.floor(f.i/W)+'.'
  swap=flip?'Reperto':'In vita';action='Scavo'
 }else{
  const a=e.site,scene=e.scenes[+flip],codes=Object.entries(scene.counts).sort((a,b)=>b[1]-a[1])
  text='G'+scene.day+' · '+(a.loss?'Scomparsa locale':a.changed?'Copertura mutata':'Settore documentato')+'\n'+habitats47[a.type]+' · '+a.before[a.type]+' → '+a.after[a.type]+' celle fra G'+e.scenes[0].day+' e G'+e.scenes[1].day+'.\n'+(codes.length?codes.slice(0,4).map(([k,v])=>k+' × '+v).join(' · ')+(codes.length>4?' e altri '+(codes.length-4)+' rami':''):'Nessun ramo censito in questo settore.')
  if(a.absent.length)text+='\nNon ritrovati nel secondo rilievo · '+a.absent.slice(0,7).join(', ')+(a.absent.length>7?'…':'')
  swap='Mostra G'+e.scenes[+!flip].day;action='Localizza oggi'
  $('flip47').disabled=a.from===a.to
 }
 $('facts47').textContent=text;$('flip47').textContent=$('swap47').textContent=swap;$('swap47').disabled=$('flip47').disabled
 $('caption47').textContent=e.name;$('legend47').textContent=text;$('go47').textContent=action
 $('flip47').onclick=$('swap47').onclick=()=>{pause();s.flip=!s.flip;detail47()}
 $('go47').onclick=()=>{
  pause()
  if(room===0){selected42=n.id;birth42=flip;show42();$('lab42').scrollIntoView()}
  if(room===1){branchId43=n.id;specimen43=n.rep;$('field43').checked=flip;show43();$('lab43').scrollIntoView()}
  if(room===2){index37=e.f.n;site37=-1;layer37=e.f.layer;life37=flip;show37();$('lab37').scrollIntoView()}
  if(room===3){tracked=null;focus=e.site.key+W*5+5;centerOn(focus);$('views').firstElementChild.click();refresh();$('show21').click()}
 }
 paint47(e,cv,0,flip)
 zoom47()
}
function zoom47(){
 if(!$('lens47').open)return
 const b=$('big47'),c=$('object47')
 if(b.width!==c.width||b.height!==c.height){b.width=c.width;b.height=c.height}
 b.getContext('2d').drawImage(c,0,0)
}
function draw47(f){
 const s=galleryState47,canvas=$('hall47'),g=canvas.getContext('2d')
 g.imageSmoothingEnabled=false;g.drawImage(s.hall,0,0)
 for(let j=0;j<3;j++){
  const x=104+136*j,e=s.pageItems[j]
  if(e){
   g.drawImage(e.cv,x-52,71,104,70)
   g.fillStyle=j===s.which?'#fff4ca':'#cfa85c'
   g.fillRect(x-19,156,38,7)
   plaque47(g,x,157,e.key)
   if(j===s.which){
    const y=57+Math.round(Math.sin(.17*f)*2)
    g.fillStyle='#ffdf70'
    for(let i=0;i<6;i++)g.fillRect(x-5+i,y+i,11-2*i,1)
   }
  }else{
   g.fillStyle='#132d33';g.fillRect(x-52,71,104,70)
   g.fillStyle='#65533b'
   for(let z=0;z<4;z++){g.fillRect(x-36+z*2,76+z*2,72-z*4,1);g.fillRect(x-36+z*2,135-z*2,72-z*4,1)}
   g.fillStyle='#dbbf74'
   for(let i=0;i<16;i++){
    const a=i*Math.PI/8
    for(let h=3;h<(i%2?10:17);h++)g.fillRect(x+Math.round(Math.cos(a)*h),106+Math.round(Math.sin(a)*h),1,1)
   }
  }
 }
 for(const x of [40,172,308,440])for(const d of [-1,1]){
  g.fillStyle='#fff4ca';g.fillRect(x+d*10,53+hash(x+Math.floor(f/3))%3,1,3)
 }
 const x=Math.round(s.x)
 g.fillStyle='#302132';g.fillRect(x-12,222,25,2);g.fillRect(x-9,221,19,4)
 visitor47(s.visitor,s.walk,s.face);g.drawImage(s.visitor,x-17,178)
}
function animate47(f){
 const s=galleryState47,rect=$('hall47').getBoundingClientRect()
 if(!s.hall||(!$('lens47').open&&(rect.bottom<0||rect.top>innerHeight)))return
 if(s.goal!=null){
  const dx=s.goal-s.x
  s.x+=Math.sign(dx)*Math.min(Math.abs(dx),8);s.walk+=.78
  if(s.x===s.goal){
   s.goal=null;s.walk=0
   if(s.x<30||s.x>450){enter47(s.room+s.face,s.face<0);return}
   s.which=Math.round((s.x-104)/136);s.key=s.pageItems[s.which]?.key;s.flip=false;detail47()
  }
 }
 const e=s.pageItems[s.which]
 if(e&&!(f%2)){
  paint47(e,$('object47'),f,!!s.flip)
  if(!s.flip)e.cv.getContext('2d').drawImage($('object47'),0,0)
  zoom47()
 }
 draw47(f)
}
$('hall47').onclick=e=>{
 pause()
 const s=galleryState47,x=480*e.offsetX/e.currentTarget.clientWidth,j=Math.round((x-104)/136)
 if(x<41||x>439){s.goal=x<41?16:464;s.face=x<41?-1:1;return}
 if(!s.pageItems[j])return
 if(s.which===j&&s.goal==null){$('inspect47').click();return}
 s.goal=104+j*136;s.face=Math.sign(s.goal-s.x)||1
}
$('hall47').onkeydown=e=>{
 if(!['ArrowLeft','ArrowRight','Enter',' '].includes(e.key))return
 e.preventDefault();e.stopPropagation()
 if(e.repeat||galleryState47.goal!=null)return
 if(e.key==='ArrowLeft'||e.key==='ArrowRight')advance47(e.key==='ArrowLeft'?-1:1)
 else $('inspect47').click()
}
$('prev47').onclick=()=>advance47(-1)
$('next47').onclick=()=>advance47(1)
$('week47').onclick=()=>fastForward(6)
$('month47').onclick=()=>fastForward(30)
$('object47').onclick=$('inspect47').onclick=()=>{if(galleryState47.items.length){pause();$('lens47').showModal();zoom47()}}
$('close47').onclick=()=>$('lens47').close()
$('hallPNG47').onclick=()=>{pause();$('hall47').toBlob(blob=>file('sala-'+(galleryState47.room+1)+'-G'+m.t+'.png',blob,'image/png'))}
$('png47').onclick=$('save47').onclick=()=>{
 pause()
 const out=document.createElement('canvas'),cv=$('object47'),e=galleryState47.pageItems[galleryState47.which]
 out.width=896;out.height=Math.round(896*cv.height/cv.width)+164
 const g=out.getContext('2d');g.imageSmoothingEnabled=false;g.fillStyle='#10292e';g.fillRect(0,0,out.width,out.height)
 g.drawImage(cv,0,0,896,out.height-164)
 g.fillStyle='#ffdc91';g.font='italic 29px Georgia';g.fillText(e.key+' · '+e.name+' · seme '+m.seed,18,out.height-124,850)
 g.font='20px monospace';g.fillStyle='#cee1d8'
 $('facts47').textContent.split('\n').forEach((v,j)=>g.fillText(v,18,out.height-87+j*30,850))
 out.toBlob(blob=>file('museo-'+e.key+'-G'+m.t+'.png',blob,'image/png'))
}
if(document.body.dataset.demo==='gallery'){
 $('seed').value=6;$('map').selectedIndex=1;launchReserve(6,1,6,'guideRidge')
}
