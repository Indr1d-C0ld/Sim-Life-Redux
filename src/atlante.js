let marks=[],panning=null,miniDrag=false,quickRun=0
function resetCamera(view){
 resetScreen()
 camera.zoom=(W>40?[.5,1,2,4]:[1]).includes(view?.zoom)?view.zoom:1
 marks=(view?.marks||[]).filter(p=>Number.isFinite(p.x)&&Number.isFinite(p.y)&&(W>40?[.5,1,2,4]:[1]).includes(p.zoom)).slice(0,5)
 moveCamera(view?.x??(width-640)/2,view?.y??(height-400)/2)
 showMarks()
}
function moveCamera(x,y){
 camera.x=clip(Math.round(x),0,width-640/camera.zoom)
 camera.y=clip(Math.round(y),0,height-400/camera.zoom)
}
function centerOn(i){
 moveCamera((i%W+.5)*16-320/camera.zoom,((i/W|0)+.5)*16-200/camera.zoom)
}
function zoomMap(factor,x=.5,y=.5){
 const z=camera.zoom
 camera.zoom=clip(z*factor,.5,4)
 moveCamera(camera.x+x*640*(1/z-1/camera.zoom),camera.y+y*400*(1/z-1/camera.zoom))
}
function showMarks(){
 const bar=$('bookmarks');bar.replaceChildren()
 marks.forEach((p,k)=>{
  const b=document.createElement('button')
  b.textContent='⚑ '+(k+1);b.title='Vai al luogo '+(k+1)
  b.onclick=()=>{camera.zoom=p.zoom;moveCamera(p.x,p.y)}
  bar.append(b)
 })
}
function drawAtlas(){
 const ctx=$('mini').getContext('2d'),img=ctx.createImageData(W,H),buf=new Uint32Array(img.data.buffer)
 const {x,y,zoom:z}=camera
 let trees=0,local=0
 for(let i=0;i<N;i++){
  const c=m.cells[i]
  if(m.rad&&mode===0&&!c.water&&c.z>2200){
   const shade=clip(Math.round((c.z-2200)/300+c.shade),0,6)
   buf[i]=palette[(region(c)===2?104:88)+shade]
   continue
  }
  buf[i]=palette[m.geo?climateColor(c,mode):c.water?c.near?26:25:c.ash?90:c.tree?10:c.near?37:80+Math.round(3*c.moist+2*c.food)]
 }
 if(m.eco&&ecoMask)for(let i=0;i<N;i++)if(ecoMask[i])buf[i]=palette[54]
 const x0=x/16,y0=y/16,x1=x0+40/z,y1=y0+25/z
 for(let j=Math.floor(y0);j<Math.ceil(y1);j++)for(let i=Math.floor(x0);i<Math.ceil(x1);i++)if(m.cells[j*W+i]?.tree)trees++
 const temp=drawAtlas.buffer??=document.createElement('canvas')
 if(temp.width!==W||temp.height!==H){temp.width=W;temp.height=H}
 temp.getContext('2d').putImageData(img,0,0)
 ctx.imageSmoothingEnabled=false;ctx.drawImage(temp,0,0,320,200)
 const k=320/W
 for(const a of m.animals){
  const u=a.i%W,v=a.i/W|0
  if(u>=Math.floor(x0)&&u<x1&&v>=Math.floor(y0)&&v<y1)local++
  if(m.geo&&mode>=8)continue
  ctx.fillStyle=a.k?'#ff8b43':'#fff3c4'
  ctx.fillRect(u*k,v*k,a.k?(W>160?2:3):1,a.k?(W>160?2:3):1)
 }
 for(const p of marks){
  const u=(p.x+320/p.zoom)*320/width,v=(p.y+200/p.zoom)*200/height
  ctx.fillStyle='#ff91c1';ctx.fillRect(u-3,v-1,7,3);ctx.fillRect(u-1,v-3,3,7)
 }
 if(m.rad){
  ctx.font='bold 11px monospace'
  m.rad.patches.forEach((p,j)=>{
   const i=p.sites[0],x=Math.round(i%W*k),y=Math.round((i/W|0)*k)
   ctx.fillStyle=p.adults.length?'#f8d475':'#172a30';ctx.fillRect(x-8,y-7,17,14)
   ctx.fillStyle=p.adults.length?'#18212a':'#d5e5be';ctx.fillText(String(j+1),x-(j>=9?6:3),y+4)
  })
 }
 if(m.arch){
  ctx.font='bold 12px monospace'
  m.arch.pops.forEach((p,j)=>{
   const i=p.sites[0],x=Math.round(i%W*k),y=Math.round((i/W|0)*k)
   ctx.fillStyle='#102123';ctx.fillRect(x-9,y-7,18,14)
   ctx.fillStyle=isleColors[j];ctx.fillText(islands[j].slice(0,2),x-7,y+4)
  })
 }
 ctx.lineWidth=3;ctx.strokeStyle='#101e21';ctx.strokeRect(x0*k+1,y0*k+1,40*k/z-2,25*k/z-2)
 ctx.lineWidth=1.5;ctx.strokeStyle='#ffe786';ctx.strokeRect(x0*k+1,y0*k+1,40*k/z-2,25*k/z-2)
 $('coords').textContent='X '+Math.floor(x0)+'–'+(Math.ceil(x1)-1)+'  Y '+Math.floor(y0)+'–'+(Math.ceil(y1)-1)
 $('magnify').textContent=z+'×';$('minus').disabled=z===.5;$('plus').disabled=z===4
 $('localStats').textContent='Inquadratura · '+trees+' alberi · '+local+(m.eco?' erbivori e predatori':' lepri e volpi')
 $('seekFox').disabled=!m.history.at(-1).foxes
}
function mapPoint(e){
 const b=$('mini').getBoundingClientRect()
 moveCamera((e.clientX-b.left)*width/b.width-320/camera.zoom,(e.clientY-b.top)*height/b.height-200/camera.zoom)
}
function bindAtlas(){
 const scene=$('scene'),mini=$('mini')
 mini.onpointerdown=e=>{mini.setPointerCapture(e.pointerId);miniDrag=true;mapPoint(e)}
 mini.onpointermove=e=>{if(miniDrag)mapPoint(e)}
 mini.onlostpointercapture=()=>miniDrag=false
 scene.onpointerdown=e=>{
  scene.setPointerCapture(e.pointerId)
  if(W>40&&(tool==='osserva'||e.button===1)){
   panning={id:e.pointerId,x:e.clientX,y:e.clientY,...{left:camera.x,top:camera.y},moved:false};return
  }
  drag=true;point(e)
 }
 scene.onpointermove=e=>{
  if(!panning){point(e);return}
  if(e.pointerId!==panning.id)return
  const dx=e.clientX-panning.x,dy=e.clientY-panning.y
  if(!panning.moved&&Math.hypot(dx,dy)<4)return
  panning.moved=true
  const b=scene.getBoundingClientRect()
  moveCamera(panning.left-dx*640/b.width/camera.zoom,panning.top-dy*400/b.height/camera.zoom)
 }
 scene.onpointerup=e=>{
  if(panning&&!panning.moved&&tool==='osserva')point({type:'pointerdown',clientX:e.clientX,clientY:e.clientY})
  panning=null;drag=false
 }
 scene.onpointercancel=scene.onlostpointercapture=()=>{drag=false;panning=null}
 scene.addEventListener('wheel',e=>{
  if(W===40||e.ctrlKey)return
  e.preventDefault()
  const b=scene.getBoundingClientRect()
  zoomMap(e.deltaY<0?2:.5,(e.clientX-b.left)/b.width,(e.clientY-b.top)/b.height)
 },{passive:false})
 $('plus').onclick=()=>zoomMap(2);$('minus').onclick=()=>zoomMap(.5)
 $('homeMap').onclick=()=>{camera.zoom=1;moveCamera((width-640)/2,(height-400)/2)}
 $('markMap').onclick=()=>{if(marks.length>=5)marks.shift();marks.push({...camera});showMarks()}
 $('seekFox').onclick=()=>{
  const foxes=m.animals.filter(a=>a.k)
  if(!foxes.length)return
  const a=foxes[(foxes.findIndex(a=>a.id===tracked)+1)%foxes.length]
  tracked=a.id;focus=a.i;centerOn(focus);diary();inspect()
 }
 window.addEventListener('keydown',e=>{
  if(W===40||e.ctrlKey||e.altKey||e.metaKey||e.target.matches('input,select,textarea'))return
  const d={ArrowLeft:[-1,0],ArrowRight:[1,0],ArrowDown:[0,1],ArrowUp:[0,-1]}[e.key]
  if(!d)return
  e.preventDefault();const step=(e.shiftKey?160:32)/camera.zoom
  moveCamera(camera.x+d[0]*step,camera.y+d[1]*step)
 })
}
function atlasExperiment(scale=4){
 pause()
 const seed=clip(Math.trunc(+$('seed').value),0,4294967295)
 m=forestWorld(seed,$('map').selectedIndex,scale)
 intervene(m,'colonie');intervene(m,'fioritura');intervene(m,'bombi',24)
 start=copy(m);start.localSeed=true;control=copy(m);intervene(control,'disperse',null,false)
 $('metric').value='colonists';$('views').firstElementChild.click();$('tools').firstElementChild.click()
 reset();notice('Il tempo scorre in tutto il mondo. Il riquadro giallo indica la zona visibile.')
}
function fastForward(n){
 pause();quickRun=n;running=true;$('go').textContent='Ⅱ Pausa';$('one').disabled=true
}
