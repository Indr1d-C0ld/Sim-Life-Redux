// Le righe di ogni pittogramma sono otto maschere di otto pixel.
const themes40=['Osservazione','Geologia','Rotte','Genetica','Etologia','Società','Economie','Tempo profondo']
const medals40=[
 ['Prima settimana','Osserva sette giorni.','7e5a7e425a427e00'],
 ['Lunazione','Raggiungi il giorno 30.','1c38606060381c00'],
 ['Giro delle stagioni','Completa 120 giorni.','185a3cffff3c5a18'],
 ['Secoli in miniatura','Segui una riserva per 300 giorni.','7e423c18183c427e'],
 ['Due destini','Porta avanti due rami di una prova per 6 giorni.','42665a4218181818'],
 ['Diario di campo','Conserva tre annotazioni.','7e425e425e427e60'],
 ['Cartografo','Registra dieci rilievi nella stessa riserva.','22558d959da95244'],
 ['Continente','Osserva per 30 giorni almeno 64.000 celle.','003c7eebf73c1800'],
 ['Orogenesi','Osserva un sollevamento tettonico.','0010183c5663ff00'],
 ['La frattura','Osserva una zona in distensione.','08102c5a24102000'],
 ['Banchi di ghiaccio','Raggiungi almeno 500 celle glaciali.','18995a3c3c5a9918'],
 ['Mare in ritirata','Registra un calo di almeno 100 m.','1010543810006db6'],
 ['Marea alta','Registra una risalita di almeno 100 m.','1038541010006db6'],
 ['Fuoco sotterraneo','Assisti a un’eruzione locale.','815a2418244266ff'],
 ['Arco vulcanico','Registra tre eruzioni locali.','442a00102a55ff00'],
 ['Quattro climi','Archivia tutte le fasi climatiche.','183c5a99995a3c18'],
 ['Istmo','Trova un ponte terrestre.','0081c3ffffc38100'],
 ['Oltre lo stretto','Registra un transito senza evacuazione.','000804fe040800ff'],
 ['Acque di ritorno','Registra la chiusura di un percorso.','81c3e7c3815aa500'],
 ['Oasi glaciale','Osserva venti animali nei rifugi.','183c7edb5a5a7e00'],
 ['Passo lungo','Registra dieci grandi spostamenti.','307070301c0e0e0c'],
 ['Stormo','Osserva un flusso di tre individui.','81422418815a2400'],
 ['Primo incontro','Registra un contatto fra origini materne.','0066ffbdff660000'],
 ['Crocevia','Raggiungi cinque primi contatti.','185aff3c3cff5a18'],
 ['Doppia elica','Osserva una nascita con ricombinazione.','427e241818247e42'],
 ['Lettera nuova','Registra una mutazione anatomica.','081c3e6bf9080800'],
 ['Linee lontane','Misura una distanza media di almeno 40% fra due gruppi di almeno tre individui.','c3c366242466c3c3'],
 ['Soglia','Osserva una barriera fra origini diverse.','245aff2424ff5a24'],
 ['Due antenati','Registra una nascita fra origini materne diverse.','66ff6618183c3c18'],
 ['Discendenza','Osserva un figlio di un individuo di origine mista.','18187e4242e7e742'],
 ['Fecondità ridotta','Osserva un tentativo fallito per ipofertilità.','183c7e6a54482000'],
 ['Biforcazione','Documenta una separazione candidata o una scissione teorica.','8142242424181818'],
 ['Il richiamo','Registra almeno 1.000 segnali.','0024088a8a082400'],
 ['Coro','Registra 12.000 segnali.','54385492aa543800'],
 ['Imitazione','Osserva 500 copie culturali.','783c247e42427e00'],
 ['Corteggiamento','Osserva 100 coppie accettate.','0066ffff7e3c1800'],
 ['In branco','Osserva un gruppo di almeno sessanta animali.','24995a243c7e5a00'],
 ['Caccia comune','Osserva 20 catture coordinate.','005a245a81422418'],
 ['La tana','Osserva 150 rifugi collettivi completi.','183c7ec39999ff00'],
 ['Sentinelle','Registra 200 pattugliamenti in un giorno.','3c24243c18187e00'],
 ['Doni','Osserva 50 doni tra gruppi in un giorno.','665aff817e5a5a7e'],
 ['Reciprocità','Osserva 30 restituzioni.','10427f42027e0800'],
 ['Alleanza','Registra 50 alleanze attive.','006c9292926c0000'],
 ['Contesa','Registra 100 conflitti in un giorno.','8142241818245aa5'],
 ['Nuova guida','Osserva 300 successioni.','81425a7e7e007e00'],
 ['Erede','Registra 30 successioni dinastiche.','245a7e00183c7e18'],
 ['Carovana','Osserva otto partenze in un giorno.','007e8199ff004242'],
 ['Pionieri','Osserva 100 fondazioni.','407c7e7c404040fe'],
 ['Scintilla','Registra 20 invenzioni in un giorno.','3c429981423c183c'],
 ['Maestri','Registra 300 lezioni tecniche.','00669999bd994200'],
 ['Mercato','Registra 100 scambi.','7e5aff81427e4200'],
 ['Mani esperte','Osserva 150 specialisti insieme.','085c5e7e7e3c1800'],
 ['Campi','Registra 100 coltivazioni.','02864c38187e2400'],
 ['Canali','Registra 50 canalizzazioni.','c38199bdbd9981c3'],
 ['Allevatori','Registra la decima generazione in allevamento.','81663c7e5a3c1800'],
 ['Impollinatori','Registra 1.000 visite ai campi.','66995a3c7e3c1808'],
 ['Sepoltura','Osserva cento sepolture.','183c007e00ff007e'],
 ['Ammonite','Osserva il primo fossile.','3c42819d95997200'],
 ['Museo','Conserva 250 fossili contemporaneamente.','183c7eff5a5aff00'],
 ['Lacuna','Registra la distruzione di un fossile per erosione.','ff1024ff0810ff00'],
 ['Strato guida','Trova un fossile di una vittima di una catastrofe globale.','244218ff3c18ff00'],
 ['Rovine','Registra dieci insediamenti in rovina.','a0a4e4aeaeffff00'],
 ['Seconda vita','Registra il recupero di una rovina.','10387c10103c7e00'],
 ['Ritorno selvatico','Osserva la fuga di melari.','8142245a3c7e2400']
]
function earned40(w,ref,initial){
 const p=w.planet,h=w.range,d=w.divergence,s=w.strata,last=k=>w[k].history.at(-1)||{},e=p.events.at(-1)||{},q=last('range')
 const guild=last('guild'),soc=last('society'),cl=last('clans'),pack=last('collective'),b=last('beh')
 const sum=(k,field)=>{
  let state=totals40.get(w)
  if(!state){state={};totals40.set(w,state)}
  const data=state[k+field]??={pos:0,n:0},rows=w[k].history
  while(data.pos<rows.length)data.n+=rows[data.pos++][field]||0
  return data.n
 }
 const recent=d.trials.slice(d.trials.findLastIndex(x=>x.day!==w.t)+1),kids=w.animals.filter(a=>w.book[a.id].day===w.t).map(a=>w.book[a.id])
 return [
  w.t>=7,w.t>=30,w.t>=120,w.t>=300,ref&&w.t-initial.t>=6,p.notes.length>=3,p.frames.length>=10,w.cells.length>=64000&&w.t>=30,
  e.raised,e.rift,p.frames.at(-1).ice>=500,e.delta<=-100,e.delta>=100,p.vents.length,p.vents.length>=3,new Set(p.frames.map(f=>f.era)).size===4,
  h.links.length,h.journeys.some(x=>x.path&&!x.forced),h.links.some(x=>x.end),q.sheltered>=20,h.journeys.filter(x=>x.span).length>=10,w.t%6===0&&waves39(w).length,h.contacts.length,h.contacts.length>=5,
  kids.some(x=>x.origin?.some(g=>/01|10/.test(g.slice(0,5))||/01|10/.test(g.slice(5,10))||/01|10/.test(g.slice(10)))),kids.some(x=>x.locus!=null),
  d.history.at(-1).pairs.some(x=>Math.min(x.n,x.k)>=3&&x.gap>=.4),recent.some(x=>x.u!==x.v&&x.u>=0&&x.v>=0&&x.result==='barriera'),h.mix.length,
  kids.some(x=>x.parent&&h.mix.some(y=>y.id===x.parent||y.id===x.father)),recent.some(x=>x.result==='ipofertilità'),d.candidates.length||d.splits.length,
  w.radio.events.length>=1000,w.radio.events.length>=12000,sum('culture','copies')>=500,sum('beh','pairs')>=100,b.largest>=60,sum('collective','caught')>=20,pack.complete>=150,pack.patrol>=200,
  soc.gifts>=50,sum('society','returns')>=30,soc.pacts>=50,soc.fights>=100,sum('society','changes')>=300,sum('clans','heirs')>=30,cl.departures>=8,sum('clans','settled')>=100,
  guild.invent>=20,sum('guild','teach')>=300,sum('guild','trade')>=100,guild.specialists>=150,w.niche.events.filter(x=>x.key==='farm').length>=100,w.niche.events.filter(x=>x.key==='ditch').length>=50,last('herd').gen>=10,sum('mosaic','visits')>=1000,
  s.bones.length>=100,last('strata').visible,last('strata').visible>=250,last('strata').destroyed,s.events.length&&s.bones.some(x=>x.mature&&x.cause==='catastrofe'),w.archive.ruins.length>=10,w.archive.events.length,w.archive.wild.length
 ]
}
const totals40=new WeakMap(),trophies40={},queue40=[]
let toastTimer40=0,durable40=true
function medal40(id,open){
 const canvas=document.createElement('canvas'),ctx=canvas.getContext('2d')
 canvas.width=canvas.height=32
 const theme=id>>3,colors=open?[['#684526','#ecad47','#fff2a1'],['#773128','#ff7047','#ffdb81'],['#166560','#44d9b6','#c7fff2'],['#563887','#b58aff','#f8dbff'],['#2c5979','#52b2e0','#c8f1ff'],['#883859','#ec7592','#ffddb5'],['#47682c','#9cdb65','#f5ffbf'],['#856044','#d8b27f','#fff4d2']][theme]:['#203338','#486062','#77908b']
 const rect=(x,y,w,h,c)=>{ctx.fillStyle=c;ctx.fillRect(x,y,w,h)}
 for(let y=1;y<31;y++){
  const t=Math.max(0,7-Math.min(y,31-y))
  rect(1+t,y,30-t*2,1,'#09171d')
  if(y>1&&y<30)rect(2+t,y,28-t*2,1,colors[y<16?1:0])
  if(y>3&&y<28)rect(4+t,y,24-t*2,1,'#142a31')
 }
 for(const x of [6,24])for(const y of [6,24])rect(x,y,2,2,colors[2])
 const bits=open?medals40[id][2]:'3c42420408180018'
 for(let y=0;y<8;y++)for(let x=0;x<8;x++)if(parseInt(bits.slice(y*2,y*2+2),16)&(128>>x)){
  const a=8+2*x,b=8+2*y
  rect(a,b+1,2,2,colors[0]);rect(a,b,2,2,colors[1]);rect(a,b,1,1,colors[2])
 }
 return canvas
}
function merge40(data){
 if(data)medals40.forEach((_,i)=>{
  const t=data[i]
  if(!trophies40[i]&&Number.isInteger(t?.day)&&Number.isInteger(t.seed))trophies40[i]={day:t.day,seed:t.seed}
 })
}
function store40(){
 try{localStorage.setItem('ecotono.medaglie.1',JSON.stringify(trophies40))}catch{durable40=false}
}
function tally40(){
 const total=Object.keys(trophies40).length
 $('open40').textContent='Traguardi · '+total+'/64'
 $('total40').textContent=total+' di 64 · '+(durable40?'Progressi nel browser e nei salvataggi':'Progressi in memoria e nei salvataggi')
 $('progress40').value=total
}
function toast40(){
 if(toastTimer40||!queue40.length)return
 const panel=$('toast40'),k=queue40.shift(),text=document.createElement('span')
 text.textContent='Traguardo sbloccato · '+medals40[k][0]+(queue40.length?'  (+'+queue40.length+')':'')
 panel.replaceChildren(medal40(k,true),text);panel.hidden=false
 toastTimer40=setTimeout(()=>{panel.hidden=true;toastTimer40=0;toast40()},2600)
}
function award40(w){
 if(!w.divergence)return
 const earned=earned40(w,control,start)
 let dirty=false
 earned.forEach((ok,k)=>{
  if(!ok||trophies40[k])return
  trophies40[k]={day:w.t,seed:w.seed};queue40.push(k);dirty=true
 })
 if(dirty){store40();tally40();toast40()}
}
function gallery40(){
 const grid=$('gallery40'),group=$('theme40').selectedIndex-1,show=$('unlocked40').checked
 grid.replaceChildren()
 const sorted=medals40.map((_,k)=>k).sort((a,b)=>+!!trophies40[b]-+!!trophies40[a])
 for(const k of sorted){
  const r=trophies40[k],theme=k>>3
  if(group>=0&&theme!==group||show&&!r)continue
  const el=document.createElement('article'),title=document.createElement('b'),sub=document.createElement('small'),caption=document.createElement('div')
  title.textContent=r?medals40[k][0]:'Segreto '+String(k+1).padStart(2,'0')
  sub.textContent=themes40[theme]+(r?' · G'+r.day+' · seme '+r.seed:'')
  if(r)caption.textContent=medals40[k][1]
  else el.className='locked'
  el.append(medal40(k,!!r),sub,title,caption);grid.append(el)
 }
 if(!grid.children.length)grid.textContent='Nessun traguardo sbloccato in questa selezione.'
}
function initGallery40(){
 try{merge40(JSON.parse(localStorage.getItem('ecotono.medaglie.1')))}catch{durable40=false}
 for(const s of themes40)$('theme40').add(new Option(s))
 $('open40').onclick=$('toast40').onclick=()=>{
  pause();queue40.length=0;$('toast40').hidden=true
  gallery40();$('museum40').showModal()
 }
 $('close40').onclick=()=>$('museum40').close()
 $('theme40').onchange=$('unlocked40').onchange=gallery40
 tally40()
}
