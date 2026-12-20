let width=640,height=400,screen8=new Uint8Array(width*height)
const camera={x:0,y:0,zoom:1}
function resetScreen(){
 width=W*16;height=H*16
 if(screen8.length!==width*height){screen8=new Uint8Array(width*height);bank=new Int8Array(width*height)}
 terrainCache=null
}
function* visibleCells(){
 const x0=Math.max(0,(camera.x>>4)-2),x1=Math.min(W,Math.ceil((camera.x+640/camera.zoom)/16)+2)
 const y0=Math.max(0,(camera.y>>4)-1),y1=Math.min(H,Math.ceil((camera.y+400/camera.zoom)/16)+3)
 for(let y=y0;y<y1;y++)for(let x=x0;x<x1;x++)yield x+y*W
}
const palette=new Uint32Array(256)
const ramps=[
'15162a 383043 665048 987557 e3b36b f8df96 fff4ca fffff4',
'092d36 17413c 285943 407545 639346 8fac4a b8cb61 e2de7e',
'473637 65533b 937344 bb904e cfa85c dbbf74 eace8e ffe9a6',
'062841 0e4260 125577 166a87 218393 39a9ae 73d4c2 c7f4da',
'102938 164445 1c5750 25715b 419059 70aa57 a0c760 d4df76',
'29223a 493145 704343 945444 c0774a e49a56 fbbf69 ffea97',
'302132 592637 98372a cd4926 f36d2d ff9d3e fbd46c fffbdb',
'282139 584557 997b74 b6a293 d9c8ac f9edcb fff8dd fffffa',
'4b253e 8c3950 c24564 eb6972 ff9792 ffc9a0 fcefc5 ffffff',
'252246 514389 8266ad 957cd3 b199ec bdb8f6 eddafd ffffff',
'132d33 214434 3d633b 577f40 769341 93af45 b7c35d e1ec88',
'2e2942 4e4050 64575c 7a7370 969086 bbb69b dbd9bb f7edd2',
'222441 352c48 634047 964d38 bf6734 df973f f6bd4b ffdf70',
'123447 244a58 3b5f67 548181 78a297 a3c2b9 c6dcd0 e7f5de',
'15393b 20544d 2d7862 44a678 60bd82 7bd895 99eca8 d8ffd3',
'361c34 57213b 752743 9b2e47 bc4548 d56349 e68d58 febc83'
]
function setPalette(){
 ramps.forEach((s,j)=>s.split(' ').forEach((v,i)=>{
  let p=parseInt(v,16),r=p>>16,g=p>>8&255,b=p&255
  palette[j*8+i]=(0xff000000|b<<16|g<<8|r)>>>0
  palette[j*8+i+128]=(0xff000000|Math.min(255,Math.round(b*.8)+7)<<16|Math.round(g*.72)<<8|Math.round(r*.66))>>>0
 }))
}
setPalette()
const rand2=(x,y,n=0)=>hash(Math.imul(x,73856093)^Math.imul(y,19349663)^n)/4294967296
function dot(x,y,c){if(x>=0&&y>=0&&x<width&&y<height)screen8[x+y*width]=c}
function span(x,y,n,c){if(y>=0&&y<height&&x<width&&x+n>0)screen8.fill(c,width*y+Math.max(0,x),width*y+Math.min(width,x+n))}
function oval(x,y,rx,ry,c){for(let j=-ry;j<=ry;j++){let w=Math.floor(rx*Math.sqrt(1-j*j/(ry*ry)));span(x-w,y+j,2*w+1,c)}}
function shade(x,y,rx,ry){for(let j=-ry;j<=ry;j++){let w=Math.floor(rx*Math.sqrt(1-j*j/(ry*ry)));for(let a=Math.max(0,x-w);a<=Math.min(width-1,x+w);a++)if(y+j>=0&&y+j<height)screen8[a+width*(y+j)]|=128}}
const streams=[]
let coastalTiles
let bank=new Int8Array(width*height)
let terrainCache=null,revision38=-1
function coast(m){
 if(terrainCache!==m||revision38!==m.planet?.revision){revision38=m.planet?.revision;terrainCache=m;streams.length=0;coastalTiles=new Uint8Array(N)}
 for(const i of visibleCells()){
  if(coastalTiles[i])continue
  coastalTiles[i]=1
  const x0=i%W*16,y0=(i/W|0)*16
  if(!m.cells[i].water&&!m.cells[i].near){
   for(let y=y0;y<y0+16;y++)bank.fill(0,y*width+x0,y*width+x0+16)
   continue
  }
  for(let y=y0;y<y0+16;y++)for(let x=x0;x<x0+16;x++){
  let a=(x-8)/16,b=(y-8)/16,X=Math.floor(a),Y=Math.floor(b),f=a-X,g=b-Y
  const wet=(i,j)=>+m.cells[clip(i,0,W-1)+W*clip(j,0,H-1)].water
  let v=(1-g)*(wet(X,Y)*(1-f)+wet(X+1,Y)*f)+g*(wet(X,Y+1)*(1-f)+wet(X+1,Y+1)*f)
  let t=(x>>4)+(y>>4)*W
  v+=.05*Math.sin(.53*x+.66*y)+.06*(rand2(x,y)-.5)
  let c=v>.50?clip(Math.floor((v-.5)*12)+1,1,6):v>.17?-Math.ceil((.5-v)*10):0
  bank[y*width+x]=c
  if(c>=4&&rand2(x,y,32)<.009)streams.push([x,y,t])
  }
 }
}
function tree(x,y,seed,frame,autumn){
 let pine=seed%5<2,h=17+seed%9,base=autumn&&!pine?96:pine?32:seed%3?80:8
 shade(x+4,y,10,3);span(x-2,y-1,5,1);span(x-3,y,7,2)
 for(let j=2;j<h;j++){span(x-2,y-j,5,1);span(x-1,y-j,2,3);dot(x+1,y-j,2)}
 const swing=Math.round(Math.sin(frame*.10+seed)*.72)
 if(pine){
  for(let n=0;n<4;n++){
   let size=9-n*2,cy=y-5-n*5
   for(let j=0;j<size+4;j++){
    let w=Math.max(0,Math.floor(size-j*.72))
    for(let i=-w;i<=w;i++){
     let f=rand2(i,j,seed+n),shift=j>4?swing:0
     let tint=clip(Math.floor(2.1+j*.29-i*.17+f*2),1,7)
     dot(x+i+shift,cy-j+(Math.abs(i)%3==1?1:0),j<2?base:base+tint)
    }
   }
  }
 }else{
  for(let n=0;n<10;n++){
   let cx=x+Math.round(Math.sin(n*2.35+seed)*8*(1-n/13))+(n>5?swing:0),cy=y-h+9-n*2
   let r=5+((seed+n)%3)
   oval(cx,cy+1,r+1,5,base);oval(cx,cy,r,5,base+1)
   for(let v=-5;v<4;v++)for(let u=-r;u<=r;u++){
    let z=rand2(u>>1,v>>1,n+seed),l=u*u/(r*r)+v*v/25
    if(l<.78+.35*z){
     let tint=clip(Math.floor(2.8-v*.37-u*.20+z*2+n*.09),1,7)
     dot(cx+u,cy+v,base+tint)
    }
   }
  }
 }
}
const hare=['..........oo...','.........opo.o.','.........opooo.','..........eeo..','....ooooooeooo.','...ohheeheekeo.','..ohheeeeeeefoo','ffoeeedddeeeeo.','ffodeeeeeddfo..','..oddeeeffoo...','...oooooooo....']
const fox=['...........o..o..','..........oro.ro.','..........oyrryo.','oo...oooooorryroo','owooryyyyyrykyyyo','owrrryyyyrrrffwko','.orryrrrrrrwwwo..','..ooorrdddffoo...','.....oooooooo....']
const ink={o:0,p:68,h:62,e:60,d:58,f:63,k:0,w:55,r:50,y:52}
function animal(a,x,y,f,moving){
 let flip=a.face,k=a.k,s=k?fox:hare,cycle=moving?f%6:0,bob=moving?[0,1,2,2,1,0][cycle]:+(f%32===0)
 const young=a.age<10,graze=!k&&!moving&&f%65>=45
 shade(x,y+1,young?6:8,2)
 const legHeight=a.shape==null?0:Math.round(4*a.shape)-2
 const put=(u,v,c)=>dot(x+Math.round(u*(young?.76:1))*flip,y+Math.round((v-Math.max(-1,legHeight)*clip(-v/4))*(young?.78:1)),c)
 for(let leg of [-4,3]){
  let dx=moving?Math.round(Math.sin(cycle*1.047)*2)*(leg<0?-1:1):0
  for(let t=0;t<4;t++)put(leg+Math.round(dx*t/3),t-3-bob,k?0:58)
  put(leg+dx+1,-bob,k?1:61)
 }
 s.forEach((row,j)=>{for(let i=0;i<row.length;i++){
  let ch=row[i];if(ch=='.')continue
  let v=j-row.length-2-bob,u=i-(k?8:7)
  if(k&&i<5)v+=Math.round(Math.sin(f*.33)*(5-i)/2)
  if(!k&&j<3&&f%39<5)u-=3-j
  if(graze&&u>=2)v+=Math.round((u-1)*.52)+((f>>2)&1)
  let color=ch=='k'&&f%52==0?59:ink[ch]
  if(a.sp!=null){
   if(a.sp>1&&'ryehd'.includes(ch))color=[72,24,64,32][(a.sp-2)%4]+('ye'.includes(ch)?5:3)
   if(!k&&j<3&&a.shape<.33)v+=2
   if(k&&i>=14)u+=Math.round(3*a.diet)-1
   if(a.diet<.3&&j%2===0&&i%3===0&&'ey'.includes(ch))color=2
  }
  put(u,v,color)
 }})
}
function blossom(x,y,a,f,m){
 const sway=Math.round(Math.sin(.115*f+x*.04)),h=Math.min(10,3+Math.floor(a.age/2))
 const leaf=a.health<.35?16:m.herb&&a.bot?leaf43[+m.herb.records[a.bot].dna[1]]:8
 shade(x+1,y,5,1)
 for(let j=0;j<h;j++){
  const u=x+Math.round(sway*j/h)
  span(u-1,y-j,2,leaf+1);dot(u,y-j,leaf+5)
  if(j===2||j===5){
   const d=j===2?1:-1
   for(let q=1;q<=4;q++){
    dot(u+q*d,y-j-(q>>1),leaf+2)
    dot(u+q*d,y-j-(q>>1)-1,leaf+6)
   }
  }
 }
 if(m.pheno&&a.age>=12&&a.health>.45){
  const spanDays=a.duration??32,phase=m.t%120-startDay(m,a),u=x+sway,v=y-h
  if(phase>=-4&&phase<3){
   const g=m.herb&&a.bot?petals43[+m.herb.records[a.bot].dna[2]]:a.gene>=.5?16:72
   oval(u,v-1,2,3,leaf+2);oval(u,v-2,phase<0?1:2,2,g+4)
   dot(u-1,v-3,g+7);dot(u+1,v,leaf+6);return
  }
  if(phase>=spanDays-3&&phase<spanDays+4){
   oval(u,v,2,2,19);dot(u-1,v-1,54)
   for(let j=0;j<3;j++){
    const t=(f+17*j)%52
    dot(u+Math.round(3*Math.sin(t*.14+j)),v+1+(t>>3),a.gene>=.5?21:77)
   }
   return
  }
 }
 if(!a.bloom)return
 const u=x+sway,v=y-h,g=m.herb&&a.bot?petals43[+m.herb.records[a.bot].dna[2]]:a.gene>=.5?16:72
 for(const [dx,dy] of [[-2,-1],[0,-3],[2,-1],[-1,1],[1,1]]){
  oval(u+dx,v+dy,2,2,g+1);oval(u+dx,v+dy,1,1,g+5)
  dot(u+dx,v+dy-1,g+7)
 }
 if(a.pair&&((a.pair[0]|a.pair[1])&1)){
  dot(u-2,v-1,0);dot(u+2,v-1,0);dot(u,v-3,0);dot(u-1,v+1,0);dot(u+1,v+1,0)
 }
 span(u-1,v,3,2);span(u-1,v-1,3,54);dot(u,v-2,63)
 if(a.stock>0){
  const r=a.stock>=8?2:1
  oval(u+3,v+1,r,r,19);dot(u+3,v,55)
  if((f+x)%36<9)dot(u+3,v-1,63)
 }
}
function burrow(x,y,f,n){
 shade(x,y,5,2);oval(x,y-1,4,2,17);span(x-3,y-2,7,19);oval(x,y-1,3,1,1)
 const t=f%92
 if(t>54&&n<5)return
 const dir=(Math.floor(f/92)%2)?1:-1
 const step=Math.min(1,t/12,Math.max(0,(55-t)/12))
 const u=x+Math.round(dir*4*step),v=y-2-Math.round(step*3)
 if(t<55){
  span(u-dir*4-1,v+1,3,59);dot(u-dir*6,v+(f%8<4?0:1),59)
  oval(u,v,4,3,1);oval(u,v,3,2,3);span(u-2,v-1,4,4);span(u-2,v+2,5,59)
  dot(u+dir*4,v+1,68);dot(u+dir*2,v,0);dot(u+dir,v-2,1);dot(u+dir,v-3,69)
  dot(u-2,v+3,2);dot(u+2,v+3,2)
 }
 if(n>=5){oval(x-3*dir,y-2,2,2,2);span(x-3*dir-1,y-3,3,4);dot(x-3*dir,y-2,0)}
}
function bumblebee(b,frame,p,trail){
 const fx=i=>i%W*16+8,fy=i=>(i/W|0)*16+6
 const f=frame+b.id*7,u=fx(b.prev),v=fy(b.prev)
 const x=Math.round(u+(fx(b.i)-u)*p+Math.sin(f*.18)*1.3)
 const y=Math.round(v+(fy(b.i)-v)*p-3*Math.sin(p*Math.PI)+Math.sin(f*.31))
 if(trail)for(let k=1;k<b.trail.length;k++){
  const a=b.trail[k-1],z=b.trail[k]
  for(let n=0;n<16;n+=3){
   dot(fx(a)+(fx(z)-fx(a))*n/16,fy(a)+(fy(z)-fy(a))*n/16,k<4?28:31)
  }
 }
 const dir=fx(b.i)<u?-1:1
 shade(x+1,y+6,4,1)
 oval(x,y,5,3,0);oval(x-dir,y,3,2,53)
 span(x-2,y-2,4,55)
 for(let j=-2;j<=2;j++){dot(x,y+j,0);dot(x-dir*3,y+j,1)}
 dot(x+3*dir,y-1,63);dot(x+4*dir,y-3,0)
 const lift=[1,3,4,2][f%4]
 for(const d of [-1,1]){
  const cx=x-1+d*2,cy=y-1-lift
  oval(cx,cy,2,lift>2?2:1,26);span(cx-1,cy,3,30);dot(cx,cy-1,63)
 }
 if(trail&&b.bias){
  const c=b.bias>0?21:77
  span(x-2,y-7,5,c);dot(x,y-6,63)
  if(Math.abs(b.bias)===2)span(x-1,y-8,3,c)
 }
 if(b.load){span(x-2,y+2,2,54);dot(x-2,y+3,53);dot(x+2,y+3,55)}
}
function paint(m,canvas,frame,progress,mode,focus){
 coast(m)
 const C=m.cells,season=Math.floor(m.t/30)%4,seed=m.seed
 for(const i of visibleCells()){
  let c=C[i],x=(i%W)*16,y=(i/W|0)*16
  const zone=m.geo?region(c):-1,layer=m.geo&&mode>=8?climateColor(c,mode):0
  let value=mode==1?c.moist:c.food
  let dry=c.moist<.25||c.food<.12,base=c.ash?88:dry?16:season==3?104:80
  let tone=2+Math.floor(c.food*2+c.moist*1.2)
  for(let b=0;b<16;b++)for(let a=0;a<16;a++){
   let u=x+a,v=y+b,p=u+width*v,d=bank[p],q=rand2(u,v,seed),patch=rand2(u>>2,v>>2,seed)
   let color=base+clip(tone+Math.floor((patch+q)*1.5-.94),1,6)
   if(d<0)color=16+clip(6+d+Math.floor(q*2),1,7)
   if(d>0)color=24+clip(6-d+Math.floor(q*1.2+Math.sin(v*.45+u*.14)*.55),1,6)
   if(mode)color=d>0?25:(mode==1?104:8)+Math.floor(7*value)
   if(mode===3)color=d>0?25:m.voles[i]?16+Math.ceil(m.voles[i]*7/8):32
   if(mode===4){
    const plant=m.flora.plants[i]
    color=c.water?25:plant?(plant.gene>=.5?16:72)+2+Math.floor(plant.health*5):32
    if(plant?.pair&&((plant.pair[0]|plant.pair[1])&1)&&((a-4)**2+(b-4)**2<6||(a-11)**2+(b-11)**2<6))color=0
    if(m.flora.bank[i]&&a>=6&&a<=9&&b>=6&&b<=9)color=63
   }
   if(mode===4&&m.forest){
    const f=m.forest,oak=f.wood[i],d=Math.abs(a-8)+Math.abs(b-8)
    color=c.water?25:32
    if(oak&&d<(oak.age>=90?8:4))color=oak.age<90?30:oak.node==null?11:f.log[oak.node].distance>=4?54:15
    if(f.bank[i]!=null&&d<3)color=63
   }
   if(mode===5){
    const hits=m.flight.hits[i]
    color=c.water?25:hits?16+Math.min(7,2+Math.floor(Math.log2(hits))):32
    if(m.flora.plants[i]?.bloom){
     const d=Math.abs(a-8)+Math.abs(b-6),stock=m.flora.plants[i].stock
     if(d<3)color=77
     if(m.nectar&&stock&&d<=Math.ceil(stock/3))color=d===0?63:54
    }
   }
   if(mode===6)color=c.water?25:!m.soil.active?32:104+Math.min(7,Math.floor(c.mineral*7))
   if(mode===7){
    const plant=m.flora.plants[i],v=plant?.ancestry
    color=d>0?25:32+(patch>.75?1:0)
    if(plant){
     const ramp=v===0?16:v===1?24:64
     const dx=a-8,dy=b-8
     if(Math.abs(dx)+Math.abs(dy)<8)color=ramp+2+Math.floor(plant.health*2)
     if(dx*dx+dy*dy<19)color=ramp+5
     if(Math.abs(dx)+Math.abs(dy)<3)color=plant.bloom?63:ramp+3
    }
   }
   if(m.geo){
    if(mode>=8)color=layer
    else if(!mode&&!c.ash){
     if(c.sea&&d>=4)color=24+(d<6?2:1)+(q>.96?1:0)
     else if(d===0){
      const dx=a<8?-1:1,dy=b<8?-W:W
      const fx=Math.abs(a-7.5)/16,fy=Math.abs(b-7.5)/16
      const east=C[i+dx]||c,south=C[i+dy]||c,corner=C[i+dx+dy]||c
      const rough=patch*.65+q*.17+rand2(u>>3,v>>3,seed)*.18-.5
      const blend=(v,h,l,r)=>(1-fy)*(v+(h-v)*fx)+fy*(l+(r-l)*fx)
      const altitude=blend(c.z,east.z,south.z,corner.z)+rough*210
      const wet=blend(c.moist,east.moist,south.moist,corner.moist)+rough*.16
      const shade=blend(c.shade,east.shade,south.shade,corner.shade)
      const texture=Math.floor(q+patch*1.6+shade)
      const ice=blend(+(c.snow>.02||c.temp<0),+(east.snow>.02||east.temp<0),+(south.snow>.02||south.temp<0),+(corner.snow>.02||corner.temp<0))
      if(c.ice38>=.16||ice+rough*.85>.5)color=texture>=2?63:104+clip(5+texture,3,7)
      else if(altitude>2220)color=88+clip(2+texture,0,7)
      else if(zone===4)color=32+clip(2+texture,1,6)
      else if(wet<.19)color=16+clip(4+texture,2,7)
      else color=(season===3?104:80)+clip(Math.floor(1.7+wet*2+patch+q+shade),1,7)
     }
    }
   }
   screen8[p]=color
  }
  if(mode||m.geo&&(c.water||zone===2||zone===3||zone===5))continue
  for(let j=0;j<12;j++){
   let u=x+(hash(i*79+j+seed)%16),v=y+(hash(i*32+j+seed)%16)
   if(bank[u+v*width]>0)continue
   let q=rand2(u,v,seed)
   if(c.ash||q<.14){span(u,v,3,c.ash?89:base+2);dot(u,v-1,base+5);continue}
   if(c.food<q)continue
   let l=season==3?104:season==2?96:8,drift=+(Math.sin(u*.035+frame*.12+v*.025)>.65)
   span(u-1,v,4,l+2);span(u,v-1,2,l+4);dot(u-1,v-2,l+5);dot(u+2,v-2,l+6);dot(u+drift,v-3,l+6)
   if(!m.flora.planted&&j===1&&q<.42&&season!=3){let col=[67,77,6,54][i%4];span(u-1,v-4,3,col);dot(u,v-5,62);dot(u,v-4,5)}
  }
 }
 if(!mode){
  for(let [x,y,t] of streams){
   if(x<camera.x-10||y<camera.y-10||x>camera.x+640/camera.zoom||y>camera.y+400/camera.zoom)continue
   let q=(frame+hash(t+y))%28
   if(q<18){let a=x+(q>>2);span(a,y,2+(q%5),q<10?28:29);if(q<5)dot(a+2,y-1,31)}
  }
  for(const i of visibleCells()){
   let c=C[i],s=hash(i+seed),x=i%W*16+8,y=(i/W|0)*16+11
   if(m.geo&&!c.ash)alpineDetail(m,i,x,y,s,frame)
   if(c.tree){
    const u=x+(s%7)-3
    const form=m.herb&&m.herb.records[m.forest.wood[i]?.bot]?.dna
    tree(u,y,form?5*(s%199)+(+form[0]?2:0):m.geo&&c.z>1200?5*(s%199):m.forest?2+5*(s%199):s%997,frame,season==2)
    if(m.forest)fruitCrown(m,i,u,y,frame)
    else
    for(let n=0;n<Math.floor(m.config.berries*.05*c.food);n++){
     const px=u+[-4,3,-1,5,0][n],py=y-[8,12,16,7,10][n]
     span(px-1,py,3,65);span(px-1,py-1,2,67);dot(px,py-1,69)
    }
   }
   else if(c.water&&!c.sea&&s%13==0){oval(x,y,5,2,32);oval(x-1,y-1,4,2,37);dot(x,y-2,68);span(x-1,y-3,3,62)}
   else if(c.ash>15){let h=(frame+s)%5;oval(x,y-3,4,4,50);oval(x+1,y-4-h,2,3,53);dot(x,y-7-h,55)}
   else if(!c.water&&s%31==1){shade(x+1,y,6,2);oval(x,y-2,5,3,89);oval(x-1,y-3,4,3,91);span(x-3,y-5,4,94);dot(x-4,y-4,95)}
  }
 }
 if(!mode)for(const i of visibleCells())if(m.voles[i])burrow(i%W*16+8,(i/W|0)*16+12,frame+hash(i+seed)%184,m.voles[i])
 if(!mode&&m.flora.planted)for(const i of visibleCells()){
  const a=m.flora.plants[i]
  if(a&&(!m.geo||C[i].snow<.08&&C[i].temp>0))blossom(i%W*16+8,(i/W|0)*16+14,a,frame,m)
 }
 if(!mode&&m.niche)mapWorks32(m,frame,false)
 if(!mode&&m.archive)marks36(m,frame)
 if(!mode&&m.collective)for(const h of m.collective.dens)if(h?.hp>0){
  const x=h.i%W*16+8,y=Math.floor(h.i/W)*16+13
  if(x>=camera.x-10&&x<camera.x+650/camera.zoom+10&&y>=camera.y-4&&y<camera.y+410/camera.zoom+14){
   if(h.village&&m.morph.rules.village&&h.hp>=3){
    for(const dir of [-1,1])lodge28(x+dir*6,y-6,3,(u,v,c)=>dot(x+dir*6+Math.round((u-x-dir*6)/2),y-6+Math.round((v-y+6)/2),c))
    for(let i=-8;i<=8;i++)dot(x+i,y+2,2+(i&1))
   }
   lodge28(x,y,h.hp,dot)
  }
 }
 if(!mode&&m.niche)mapWorks32(m,frame,true)
 if(!mode&&m.mosaic)map34(m,frame,progress)
 const selected=m.book[tracked]
 if(mode<4)for(let a of m.animals){
  let x=(a.prev%W+(a.i%W-a.prev%W)*progress)*16+8,y=((a.prev/W|0)+((a.i/W|0)-(a.prev/W|0))*progress)*16+13
  if(x<camera.x-32||x>camera.x+640/camera.zoom+32||y<camera.y-32||y>camera.y+400/camera.zoom+32)continue
  x=Math.round(x);y=Math.round(y)
  if(selected&&a.root===selected.root){
   if(a.id===tracked){
    for(let side of [-1,1])for(let n=0;n<5;n++){
     let u=clip(x+side*10,1,width-2),v=clip(y-15,1,height-18)
     for(let j of [0,16]){
      let h=j===0?1:-1
      dot(u,v+j+h*n,55);dot(u-side*n,v+j,55)
      dot(u-side,v+j+h*n,52)
     }
    }
   }else{
    let h=clip(y-17+Math.round(Math.sin(frame*.22)),4,height-4)
    for(let j=-3;j<=3;j++)span(x-3+Math.abs(j),h+j,7-2*Math.abs(j),24)
    for(let j=-2;j<=2;j++)span(x-2+Math.abs(j),h+j,5-2*Math.abs(j),31)
   }
  }
  if(m.bio)fieldOrganism(m,a,x,y,frame+a.id,progress<1&&a.i!=a.prev)
  else animal(a,x,y,frame+a.id,progress<1&&a.i!=a.prev)
 }
 if(m.forest&&(mode===0||mode===4))woodLife(m,frame,progress,mode)
 if(m.rad&&mode===0)radFlight(m.rad,frame)
 if(m.arch&&mode===0)butterflies(m.arch,frame)
 if(m.hives&&(mode===0||mode===5))nestMap(m,mode,frame)
 if((mode===0||mode===5)&&m.t%120<65)for(const bee of m.flight.bees)bumblebee(bee,frame,progress,mode===5)
 if(m.split){
  for(let y=0;y<400;y++){
   if(m.split.closed){span(318,y,4,0);span(319,y,2,y%12<3?55:19)}
   else if(y%12<4)span(319,y,2,61)
  }
  if(m.selectedCell!=null){
   const x=m.selectedCell%W*16,y=(m.selectedCell/W|0)*16
   for(let j=0;j<16;j++){dot(x+j,y,55);dot(x+j,y+15,55);dot(x,y+j,55);dot(x+15,y+j,55)}
  }
 }
 if(m.eco&&ecoMask)for(const i of visibleCells())if(ecoMask[i]){
  const x=i%W*16,y=(i/W|0)*16
  span(x,y,5,55);span(x,y+1,2,55);span(x,y+2,2,55)
 }
 if(focus>=0){let x=focus%W*16,y=(focus/W|0)*16;for(let i=0;i<16;i++){dot(x+i,y,63);dot(x+i,y+15,63);dot(x,y+i,63);dot(x+15,y+i,63)}}
 let ctx=canvas.getContext('2d'),img=ctx.createImageData(640,400),buf=new Uint32Array(img.data.buffer)
 const {x,y,zoom}=camera
 for(let j=0;j<400;j++){
  const offset=x+(y+Math.floor(j/zoom))*width
  for(let k=0;k<640;k++)buf[j*640+k]=palette[screen8[offset+Math.floor(k/zoom)]]
 }
 ctx.putImageData(img,0,0)
}

// Sezione schematica di una riga di celle, con la stessa palette del paesaggio.
function profile(m,canvas,frame,focus){
 const row=focus<0?Math.floor((camera.y+200/camera.zoom)/16):Math.floor(focus/W),left=clip(Math.floor((camera.x+320/camera.zoom)/16)-20,0,W-40),ctx=canvas.getContext('2d')
 const img=ctx.createImageData(640,78),buf=new Uint32Array(img.data.buffer)
 function px(x,y,col){if(x>=0&&x<640&&y>=0&&y<78)buf[x+y*640]=palette[col]}
 const top=x=>15+Math.round(1.6*Math.sin(x/11)+2*Math.sin(x/27))
 for(let i=0;i<40;i++){
  const n=row*W+left+i,c=m.cells[n],base=i*16
  for(let x=base;x<base+16;x++){
   const h=top(x),grain=rand2(x,3,n)
   for(let y=0;y<78;y++){
    const d=y-h,r=rand2(x,y,m.seed),v=rand2(x>>2,y>>2,n)
    let col=32
    if(d>=0){
     if(c.water&&d<19)col=d===0?30:24+Math.floor(4-d/6+r)
     else if(d<2&&!c.water)col=c.ash?89:9+Math.floor(c.food*5)
     else if(d<4+Math.min(11,7*c.litter)+2*v)col=16+Math.floor(1+v*2+r*2)
     else if(d<12+Math.min(27,20*c.humus)+3*v)col=40+Math.floor(v*2+r*2)
     else col=88+Math.floor(v*2+r*2)+(d>48?128:0)
     if(!c.water&&d>15&&r<Math.min(.06,c.mineral*.045))col=54
     if(d>20&&r>.995-c.moist*.013)col=28
    }
    px(x,y,col)
   }
   if(!c.water&&!c.ash&&grain<c.food)for(let l=0;l<2+grain*6;l++)px(x+Math.round(l*Math.sin(x*.2+frame*.12)*.2),h-l,12+(l>>1))
  }
 }
 for(let i=0;i<40;i++){
  const n=row*W+left+i,c=m.cells[n],x=i*16+8,h=top(x)
  if(c.water||c.ash)continue
  const depth=5+Math.floor(c.food*12)+(c.tree?21:0)
  for(let j=1;j<=depth;j++){
   const u=x+Math.round(2*Math.sin(j/4+n))
   px(u,h+j,4);px(u-1,h+j,2)
   if(j%5===1)for(let k=0;k<6;k++)px(u+(j%2?1:-1)*k,h+j+(k>>1),k<3?4:3)
  }
  if(m.config.decay&&c.litter>.35&&c.moist>.25){
   for(let j=0;j<13;j++){
    const u=x-6+j,v=h+6+Math.round(2*Math.sin(j*.55+n))
    px(u,v,60);if(j%3===0)px(u+1,v+1,59)
   }
   if(hash(n)%3===0){
    for(let j=1;j<7;j++){px(x,h-j,61);px(x+1,h-j,59)}
    for(let j=-4;j<=4;j++){px(x+j,h-6,49);px(x+j,h-7,51);if(Math.abs(j)<3)px(x+j,h-8,53)}
    px(x-1,h-8,63);px(x+2,h-7,63)
   }
  }
  if(focus===n)for(let j=0;j<78;j+=2){px(i*16,j,63);px(i*16+15,j,63)}
 }
 ctx.putImageData(img,0,0)
}
function flowerPortrait(canvas,kind,frame){
 const ctx=canvas.getContext('2d'),img=ctx.createImageData(32,32),buf=new Uint32Array(img.data.buffer)
 const sway=Math.round(Math.sin(frame*.10+kind)),base=kind&2?16:72
 function pixel(x,y,c){if(x>=0&&x<32&&y>=0&&y<32)buf[x+32*y]=palette[c]}
 function disk(x,y,r,c){
  for(let i=-r;i<=r;i++)for(let j=-r;j<=r;j++)if(i*i+j*j<=r*r)pixel(x+i,y+j,c)
 }
 for(let y=31;y>=12;y--){
  const x=16+Math.round(sway*(31-y)/19)
  pixel(x-1,y,9);pixel(x,y,12);pixel(x+1,y,11)
 }
 for(const d of [-1,1])for(let i=1;i<=9;i++){
  const h=Math.round(Math.sin(i*.34)*2)
  for(let j=-h;j<=h;j++)pixel(16+i*d,30-i+j,d===1?10+h-j:11+h-j)
 }
 for(let n=0;n<8;n++){
  const t=n*Math.PI/4,x=16+sway+Math.round(7*Math.cos(t)),y=12+Math.round(7*Math.sin(t))
  disk(x,y,4,base+1);disk(x,y,3,base+4);disk(x-1,y-1,2,base+6)
  if(kind&1)disk(x,y,1,0)
 }
 disk(16+sway,12,5,base+2);disk(16+sway,12,4,50);disk(16+sway,11,3,54)
 for(let i=-2;i<=2;i+=2){pixel(16+i+sway,11,5);pixel(16+i+sway,13,51)}
 ctx.putImageData(img,0,0)
}

function nestMap(m,mode,frame){
 m.hives.sites.forEach((s,j)=>{
  const x=s.i%W*16+8,y=(s.i/W|0)*16+11,tint=[54,30,69][j]
  if(mode===5&&nestFocus===j&&!s.ruined)for(let i=0;i<N;i++){
   if(!withinTerritory(m,j,i))continue
   const x0=i%W*16,y0=(i/W|0)*16
   for(const [dx,dy] of [[0,1],[0,-1],[1,0],[-1,0]]){
    const u=i%W+dx,v=(i/W|0)+dy
    if(u>=0&&u<W&&v>=0&&v<H&&withinTerritory(m,j,u+v*W))continue
    for(let k=0;k<16;k++)if((k+(frame>>2))%6<4)dot(x0+(dx?dx>0?15:0:k),y0+(dy?dy>0?15:0:k),tint)
   }
  }
  if(s.ruined){span(x-4,y,9,1);return}
  shade(x,y+1,9,2);oval(x,y-2,9,5,16);oval(x,y-4,8,4,18)
  for(let k=-6;k<7;k++)span(x+k,y-7+(k*k>>4),1,k%2?13:14)
  oval(x,y-1,4,3,1);oval(x,y,3,2,0)
  span(x+5,y-2,2,4);dot(x-6,y-2,20)
  for(let k=0;k<14;k++)dot(x-5,y-6-k,3)
  for(let k=0;k<7;k++)span(x-4+Math.round(Math.sin(frame*.2+k*.5)),y-19+k,11-k,tint-(k===6?2:0))
  const glyph=['010101111101101','110101110101110','111100100100111'][j]
  for(let k=0;k<15;k++)if(glyph[k]==='1')dot(x-2+k%3,y-18+(k/3|0),0)
  if(j===nestFocus)span(x-6,y+4,13,tint)
 })
}
function nestSection(m,canvas,f){
 const s=m.hives.sites[nestFocus],ctx=canvas.getContext('2d')
 const img=ctx.createImageData(176,88),buf=new Uint32Array(img.data.buffer)
 const px=(x,y,c)=>{if(x>=0&&x<176&&y>=0&&y<88)buf[x+176*y]=palette[c]}
 function egg(x,y,w,h,c){
  for(let v=-h;v<=h;v++)for(let u=-w;u<=w;u++)if(u*u*h*h+v*v*w*w<=w*w*h*h)px(x+u,y+v,c)
 }
 for(let x=0;x<176;x++){
  const top=12+Math.round(2*Math.sin(x/11))
  for(let y=0;y<88;y++){
   const d=y-top,r=rand2(x,y,s.i),v=rand2(x>>2,y>>2,s.i)
   px(x,y,d<0?26+Math.floor(y/5):d<3?11+Math.floor(r*4):d<10?17+Math.floor(v*3):40+Math.max(0,Math.floor(3.5-d/22+r+v)))
  }
  for(let y=0;y<rand2(x,7,s.i)*7;y++)px(x-(y>>2),top-y,12+(x%4))
 }
 for(let k=0;k<14;k++)for(let y=16;y<55;y++){
  const x=4+k*13+Math.round(3*Math.sin(k+y*.21))
  px(x,y,18);if((y+k)%8<3)px(x+1,y,19)
 }
 if(!s.ruined){
  for(let y=11;y<52;y++){
   const x=22+Math.round(28*Math.sin((y-11)*.04))
   for(let k=-7;k<=7;k++)px(x+k,y,Math.abs(k)>5?16:1)
  }
  egg(91,55,75,29,16);egg(91,54,71,26,1);egg(91,54,68,24,0)
  for(let k=0;k<110;k++){
   const x=30+(k*43)%122,y=77-Math.floor((x-91)**2/355)-k%5
   px(x,y,19+k%3);px(x+1,y-1,18)
  }
  for(let k=0;k<12;k++){
   const x=55+k%6*15+(k<6?5:0),y=k<6?51:65,fill=clip(s.store/24-k,0,1)
   egg(x,y,7,9,16);egg(x,y,6,8,19);egg(x,y-4,6,4,4);egg(x,y-4,5,3,1)
   if(fill){egg(x,y-2-Math.round(2*fill),4,2,53);px(x-2,y-5,55)}
   for(let u=0;u<Math.round(8*fill);u++)for(let v=-3;v<=3;v++)px(x+v,y+5-u,v===-2?54:51)
  }
  const atHome=m.flight.bees.filter(b=>b.home===nestFocus&&b.i===s.i)
  atHome.forEach((b,k)=>{
   const t=f+19*b.id,x=38+k*13+Math.round(4*Math.sin(t*.07)),y=37+k%3*13+Math.round(Math.sin(t*.12)*2)
   egg(x,y,5,3,1);egg(x,y,3,2,54);egg(x,y,1,2,0);px(x-4,y-1,63)
   egg(x+1,y-3,3,1+(t%6<3?1:0),30);px(x,y-4,63)
  })
 }
 ctx.putImageData(img,0,0)
}

function fruitCrown(m,i,x,y,frame){
 const a=m.forest.wood[i],age=m.t%120-40-hash(m.seed^Math.imul(i+1,99321))%18
 for(let k=0;k<a.fruit;k++){
  const u=x+[-5,4,-1,6,0][k]+Math.round(.7*Math.sin(frame*.1+i)),v=y-[10,13,18,8,11][k]
  const tint=age<6?12:age<12?52:66
  span(u,v-3,2,2);oval(u,v,2,2,tint-2);oval(u,v-1,2,1,tint)
  dot(u-1,v-1,tint+2);dot(u+1,v,age>=12?67:tint)
 }
}
function woodLife(m,f,progress,mode){
 const forest=m.forest
 if(!mode)for(const i of visibleCells()){
  const a=forest.wood[i]
  if(!a||a.age>=90)continue
  const x=i%W*16+8,y=(i/W|0)*16+13,h=3+Math.floor(a.age/7)
  shade(x,y,5,1)
  for(let j=0;j<h;j++){span(x-1,y-j,2,2);dot(x,y-j,4)}
  for(let j=0;j<1+Math.floor(h/3);j++){
   const u=x+Math.round(Math.sin(.09*f+i))+(j%2?1:-1)*2,v=y-h+j*2
   oval(u,v,3,2,9);oval(u,v-1,2,1,13);dot(u-1,v-2,15)
  }
 }
 const X=i=>i%W*16+8,Y=i=>(i/W|0)*16+8
 if(mode===4&&seedTrace!=null){
  let e=forest.log[seedTrace]
  for(let n=0;e&&n<20;n++,e=forest.log[e.parent]){
   const dx=X(e.i)-X(e.from),dy=Y(e.i)-Y(e.from),l=Math.max(1,Math.abs(dx),Math.abs(dy))
   for(let j=0;j<=l;j++)if((j+8000000-(f>>1))%8<5){
    const x=X(e.from)+Math.round(j*dx/l),y=Y(e.from)+Math.round(j*dy/l)
    dot(x,y,55);dot(x,y+1,52)
   }
   oval(X(e.from),Y(e.from),3,3,54)
  }
 }
 for(const b of forest.birds){
  const u=X(b.prev),v=Y(b.prev)
  const x=Math.round(u+(X(b.i)-u)*progress),y=Math.round(v+(Y(b.i)-v)*progress)
  const d=X(b.i)<u?-1:1,t=f+b.id*5
  if(mode===4)for(let k=1;k<b.trail.length;k++){
   const a=b.trail[k-1],z=b.trail[k]
   for(let j=0;j<16;j+=4)dot(X(a)+(X(z)-X(a))*j/16,Y(a)+(Y(z)-Y(a))*j/16,b.load?68:29)
  }
  shade(x+2,y+5,5,1)
  const h=y-4-Math.round(Math.sin(t*.25)*1.5)
  for(let j=0;j<6;j++)span(x-(5+j)*d,h-(j>>1),2,j%2?89:0)
  oval(x,h,6,3,0);oval(x+d,h+1,4,2,44);span(x-1,h+2,4,46)
  oval(x+4*d,h-2,3,3,89);dot(x+5*d,h-3,63);dot(x+5*d,h-2,0)
  for(let j=0;j<3;j++)dot(x+(7+j)*d,h-2,54)
  const lift=[-6,-3,1,4,2,-2][t%6]
  for(let j=0;j<7;j++){
   const a=x-j*d,q=h-1+Math.round(lift*j/6)
   span(a-2,q,5,0);span(a-1,q-1,3,91);dot(a-2,q-1,94)
  }
  if(b.load){oval(x+7*d,h,2,2,65);dot(x+7*d,h-1,69)}
 }
}

function climateColor(c,mode){
 if(c.sea)return 25
 if(mode===8)return c.water?29:c.z<500?12:c.z<1150?14:c.z<1850?20:c.z<2500?91:c.z<3000?93:63
 if(mode===9)return [75,30,29,37,85,54,51,67][clip(Math.floor((c.temp+10)/6),0,7)]
 if(mode===10)return c.flow>.2?clip(27+Math.floor(Math.log2(c.flow+1)),27,31):c.water?26:32+Math.round(c.moist*5)
 return [25,29,63,92,37,21,10,84][region(c)]
}
function alpineDetail(m,i,x,y,s,frame){
 const c=m.cells[i],zone=region(c)
 if(c.river){
  const u=c.down%W-i%W,v=(c.down/W|0)-(i/W|0),t=(frame+(s&15))%16
  if(c.flow>.01){span(x+u*t-1,y-4+v*t,3,30);dot(x+u*t,y-5+v*t,31)}
 }else if((zone===2||zone===3)&&s%4===0&&!c.tree){
  const h=7+s%9,base=zone===2?104:88
  shade(x+3,y,8,2)
  for(let j=0;j<h;j++){
   const w=Math.ceil(9*(1-j/h)),cx=x+(j>>2)
   for(let q=-w;q<=w;q++){
    const bright=q<Math.sin(j*.7)*1.6?4:1
    const cap=j>h*.55+Math.sin(q*2)*2&&zone===2
    dot(cx+q,y-j,cap?(bright===4?63:94):base+bright+Math.floor(rand2(q,j,s)*3))
   }
  }
 }else if(zone===5&&s%8===0&&!c.tree){
  for(let k=-6;k<=6;k++){
   const v=y+Math.round(Math.sin(k*.38)*2)
   dot(x+k,v,19);dot(x+k,v-1,22)
  }
 }else if(zone===4&&!c.tree){
  for(let k=0;k<4;k++){
   const u=x-6+k*3,v=y-(s>>k&3)-5
   for(let j=v;j<y;j++)dot(u,j,11+k%3)
   span(u+Math.round(Math.sin(frame*.08+i)),v-1,2,20)
  }
 }
}

function butterflies(a,f){
 for(const pop of a.pops)pop.sites.forEach((i,j)=>{
  const t=f+13*j,x=i%W*16+8+Math.round(Math.sin(t*.09)*6),y=(i/W|0)*16+3+Math.round(Math.cos(t*.17)*4)
  const w=[2,4,6,5,3,1][t%6],color=[54,76,29][wingCopies(pop.genes[j])]
  shade(x+2,y+7,3,1)
  for(const d of [-1,1]){
   for(let k=1;k<=w;k++){
    const u=x+d*k,h=Math.ceil(2*k/w)
    for(let b=-2-h;b<=h+1;b++)dot(u,y+b,k===w||b===-2-h||b===h+1||b===0?0:color)
    if(k===w-1)dot(u,y-2,pop.calls?[30,63,54,68][Math.min(3,Math.floor(callValue(pop.calls[j])/6))]:63)
    if(pop.calls&&k===2&&w>3)dot(u,y+1,callValue(pop.calls[j])>12?55:31)
   }
   dot(x+d,y-3,0)
  }
  for(let b=-2;b<=2;b++)dot(x,y+b,0)
  dot(x,y-1,55)
 })
}

// Una sola sagoma indicizzata per il vetrino e gli esemplari animati in campo.
function aurea(a,x,y,phase,put){
 const base=[50,100,52,54,30,75,66][a.tone],shine=[53,103,55,47,31,78,69][a.tone]
 const span=[7,9,10][a.wing],fold=[1,.82,.46,.24,.55,.88][phase%6]
 for(const d of [-1,1]){
  for(let k=span;k>=1;k--){
   const u=x+d*Math.max(1,Math.round(k*fold))
   const h=Math.round(Math.sin(Math.PI*k/(span+1))*[4,3,2][a.wing])
   const mid=-Math.round(k*[.36,.55,.83][a.wing])
   for(let b=-h;b<=h;b++){
    const edge=Math.abs(b)===h||k===span
    const mark=[false,k===span-3,k%3===0,Math.abs(b)===1][a.pattern]
    put(u,y+mid+b,edge?0:mark?63:b===0?base-2:b<0?shine:base)
   }
   if(k<=6){
    const l=1+Math.round(2*Math.sin(k*.5))
    for(let b=-l;b<=l;b++)put(u,y+2+Math.floor(k*.36)+b,Math.abs(b)===l?0:b===0&&k===4?63:base-1)
   }
  }
  put(x+d,y-4,0);put(x+2*d,y-5,23)
 }
 for(let b=-3;b<=4;b++)put(x,y+b,b%2?0:20)
 put(x,y-2,55)
}
function radFlight(r,f){
 for(const p of r.patches)p.adults.forEach((id,j)=>{
  const i=p.sites[j],t=f+j*37,x=i%W*16+8+Math.round(5*Math.sin(t*.1)),y=(i/W|0)*16+5+Math.round(4*Math.sin(t*.16))
  if(x<camera.x-16||y<camera.y-16||x>camera.x+640/camera.zoom+16||y>camera.y+400/camera.zoom+16)return
  shade(x+2,y+7,4,1);aurea(r.nodes[id],x,y,t,dot)
 })
}

// Atlante anatomico. Lo stesso disegno indicizzato è campionato per il campo e per il vetrino.
function drawOrganism(v,f,moving,shape,diet,put){
 const base=v.pigment*8,trim=v.accent*8,pi=Math.PI
 const step=moving?f*.52:0,bob=moving?Math.round(Math.abs(Math.cos(step))*2):Math.round(.7*Math.sin(f*.14))
 const stretch=2*((v.span??1)-1),high=3*((v.limbs??1)-1)+(v.feet===1?4:1)+Math.round(shape*3),y=-9-high-bob
 const fat=[5,7,6][v.body],length=(v.body===0?10:9)+stretch
 function oval(x,y,rx,ry,c){
  for(let b=-ry;b<=ry;b++){
   const h=Math.round(rx*Math.sqrt(1-b*b/(ry*ry)))
   for(let a=-h;a<=h;a++)put(x+a,y+b,c)
  }
 }
 function ball(x,y,rx,ry,c){
  oval(x,y,rx,ry,0);oval(x,y,rx-1,ry-1,c)
 }
 const angle=f*.12
 for(let layer=0;layer<2;layer++)for(let k=0;k<[5,13,16,12][v.tail];k++){
  const h=[2,Math.round(1.7+1.6*Math.sin(k*.28)),1,2][v.tail]+1-layer
  const ty=y-1-Math.round(Math.sin(k*.22+angle)*k*.27+(v.tail===1?k*.53:v.tail===3?k*.34:0))
  oval(-8-stretch-k,ty,h,h,layer?(k>9||v.tail===3&&k%4<2?trim+5:base+3):0)
 }
 function leg(side,near){
  const phase=step+pi*(near+(side===1?1:0)),swing=moving?Math.round(4*Math.sin(phase)):0
  const foot=moving?-Math.round(Math.max(0,Math.cos(phase))*3):0,x=side*(6+stretch)+near*2-1
  const top=y+2,hip=x-side*2,ankle=x+swing
  for(let pass=0;pass<2;pass++)for(let j=top;j<=foot;j++){
   const a=(j-top)/(foot-top),z=Math.round(hip+(ankle-hip)*a+Math.sin(pi*a)*(side>0?-2:2))
   const w=(a<.45?3:2)-pass
   for(let i=-w;i<=w;i++)put(z+i,j,pass?base+(near?i===-w?3:4:2):0)
  }
  ball(ankle+1,foot,3,1,near?trim+4:base+2)
  if(v.feet===2)put(ankle+4,foot,62)
 }
 leg(-1,0);leg(1,0)
 if(v.back)for(let k=-8;k<=6;k++){
  const n=v.back===1?2+((k+9)%3):v.back===2?6-((k+9)%4)*2:Math.round(7*Math.sin((k+9)*.19))
  for(let j=0;j<=n+2;j++)put(k,y-fat+2-j,j>=n+1?0:trim+3+(k&1))
 }
 for(let b=-fat;b<=fat;b++)for(let a=-length;a<=length;a++){
  const q=(a/length)**2+(b/fat)**2
  if(q>1.08)continue
  let c=b>fat*.52?trim+5:base+(b<-3?6:b<-1?5:b>2?2:b>0?3:4)
  if(v.coat===1&&hash(a*57+b*9)%6===0||v.coat===2&&(a+20+(b>>1))%5<2&&b<2||v.coat===3&&a*a+2*(b+5)**2<45)c=trim+2
  if(v.body===2&&b<2)c=base+2+((a+15+(b>>1))%4===0?0:2)
  put(a,y+b,q>.85?0:c)
 }
 leg(-1,1);leg(1,1)
 const hx=9+stretch,hy=y-4+(moving?0:Math.round(Math.sin(angle*.7)))
 for(const x of [hx+2,hx-3]){
  if(v.ears===3){
   for(let j=0;j<=8;j++){
    const u=x-(j>>1)
    put(u,hy-2-j,0);put(u+1,hy-2-j,22)
    if(j===5||j===7){put(u-1,hy-2-j,23);put(u-2,hy-3-j,22)}
   }
  }else{
   const h=[3,8,5][v.ears]
   for(let j=0;j<=h;j++){
    const w=v.ears===2?Math.ceil(3*(1-j/h)):j===h?1:2
    const u=x-(j>>2)+(f%45<4?-(j>>2):0)
    for(let i=-w;i<=w;i++)put(u+i,hy-2-j,j===h||Math.abs(i)===w?0:i===0?trim+5:base+3)
   }
  }
 }
 if(v.onto?.puberty>.45){
  if(v.onto.male)for(let k=0;k<6;k++)oval(hx-5,hy-3+k,3,2,trim+2+k%3)
  else oval(hx-5,hy+3,3,2,base+6)
 }
 ball(hx,hy,6,5,base+4);oval(hx-1,hy-2,4,1,base+5)
 oval(hx-2,hy+2,2,1,base+3);put(hx-4,hy,base+5)
 put(hx-3,hy+1,trim+5);put(hx-2,hy+1,trim+6)
 const snout=[2,5,4,3][v.head]+Math.round(diet*2)
 for(let j=0;j<=snout;j++){
  const w=v.head===2?Math.ceil((snout-j)*.55):j===snout?1:2
  for(let b=-w;b<=w;b++)put(hx+3+j,hy+1+b,Math.abs(b)===w?0:v.head===2?54:trim+5)
 }
 if(v.head===3)for(let j=0;j<3;j++)put(hx+5,hy+3+j,63)
 if(v.onto?.late>.5)oval(hx+3,hy+1,2,1,62)
 put(hx+3+snout,hy,0);put(hx+2,hy-1,0)
 if(f%72>3){oval(hx+1,hy-1,1,1,0);put(hx+1,hy-2,63);put(hx+2,hy-2,0);put(hx+1,hy,55)}
}
function fieldOrganism(w,a,x,y,f,moving){
 const v=phenotype(w,a,true),scale=.51*Math.sqrt(v.mass*.01)*(w.onto?1:a.age<10?.76:1)
 shade(x,y+1,Math.round(scale*14),2)
 drawOrganism(v,f,moving,a.shape,a.diet,(u,h,c)=>dot(x+a.face*Math.round(u*scale),y+Math.round(h*scale),c))
}
function organismPreview(canvas,v,f,moving){
 const ctx=canvas.getContext('2d'),img=ctx.createImageData(112,60),buf=new Uint32Array(img.data.buffer)
 function put(x,y,c){if(x>=0&&y>=0&&x<112&&y<60)buf[x+y*112]=palette[c]}
 const drift=moving?Math.floor(f*.9):0
 for(let x=0;x<112;x++){
  const ridge=20+Math.floor(4*Math.sin((x+drift*.15)/12)+2*Math.cos(x*.17+drift*.03))
  for(let y=0;y<60;y++){
   const k=hash((x+(y>40?drift:0))*923+y*3691)
   let c=y<ridge?24+(y>>3):y<ridge+7?33:y<39?34:9
   if(y>39)c=32+Math.max(1,5-Math.floor((y-39)/6)-(k%3))
   if(y<ridge&&k%166===0)c=31
   put(x,y,c)
  }
  if((x+Math.floor(drift*.4))%11===0){
   const h=7+hash(x+Math.floor(drift*.4))%12
   for(let j=0;j<h;j++)for(let dx=-(j>>2);dx<=j>>2;dx++)put(x+dx,39-h+j,8+(j%4===1?2:1))
  }
 }
 for(let j=-2;j<=2;j++)for(let i=-16;i<=16;i++)if(i*i+j*j*64<=256)put(56+i,46+j,8)
 const z=Math.min(v.limbs===undefined?2:1.28,1.16*Math.sqrt(v.mass*.01))
 drawOrganism(v,f,moving,v.shape*.01,v.diet*.01,(x,y,c)=>{
  for(let i=Math.round(z*x);i<Math.round(z*(x+1));i++)for(let j=Math.round(z*y);j<Math.round(z*(y+1));j++)put(56+i,45+j,c)
 })
 for(let i=0;i<112;i++)if(hash(i+drift)%8===0){
  const y=53+hash(i+drift)%7;put(i,y,12);put(i,y-1,14);put(i,y-2,hash(i+drift)%3?54:77)
 }
 ctx.putImageData(img,0,0)
}

// Ritratto a risoluzione nativa, con piani di luce e arti articolati.
function portrait23(canvas,v,f){
 const w=176,h=112,ctx=canvas.getContext('2d')
 if(canvas.width!==w){canvas.width=w;canvas.height=h}
 const img=ctx.createImageData(w,h),buf=new Uint32Array(img.data.buffer)
 const B=v.pigment*8,A=v.accent*8,R=Math.round,S=Math.sin,C=Math.cos
 let scale=1
 function dot23(x,y,c){
  x=R(x);y=R(y)
  if(x>=0&&x<w&&y>=0&&y<h)buf[y*w+x]=palette[c]
 }
 function oval(x,y,a,b,c){
  for(let j=-b;j<=b;j++){
   const k=R(a*Math.sqrt(1-(j/b)**2))
   for(let i=-k;i<=k;i++)dot23(x+i,y+j,c)
  }
 }
 function line(x,y,u,t,c){
  const n=Math.max(1,Math.ceil(Math.hypot(u-x,t-y)))
  for(let j=0;j<=n;j++)dot23(x+(u-x)*j/n,y+(t-y)*j/n,c)
 }
 if(!portrait23.bg){
  for(let x=0;x<w;x++){
   const ridge=42+R(8*S(x/13)+4*C(x/5)+2*S(x/3))
   for(let y=0;y<h;y++){
    const z=hash(x+412*y)
    let c=y<ridge?25+Math.floor((y+z%4)/12):y<ridge+10?106:105
    if(y<ridge&&Math.hypot(x-138,y-24)<13)c=22
    if(y>70)c=33
    if(y>81)c=10+Math.max(0,4-((y-81)>>2))-z%2
    dot23(x,y,c)
   }
  }
  for(let layer=0;layer<3;layer++)for(let x=0;x<w;x+=5+layer*5){
   const z=hash(x+layer*211),bottom=71+layer*6,height=11+z%16+(Math.abs(x-90)>59?layer*14:0)
   for(let j=0;j<height;j++){
    const k=R(j*.21*(.65+(j%8)/12))
    for(let i=-k;i<=k;i++)dot23(x+i,bottom-height+j,35-layer+(i>k*.5?1:0))
   }
  }
  for(let j=0;j<380;j++){
   const x=hash(j)%w,y=80+hash(j+921)%32
   line(x,y,x+1,y-j%4,9+j%6)
   if(j%9===0)oval(x+1,y-4,1,1,[21,69,77][j%4%3])
  }
  portrait23.bg=buf.slice()
 }else buf.set(portrait23.bg)
 const o=v.onto,g=o?.g??1,late=o?.late??0,limb=o?.limb??1
 oval(88,93,R(28+18*g),5,9);oval(90,93,R(20+14*g),3,8)
 // La massa modifica le proporzioni del ritratto.
 scale=clip(Math.sqrt(v.mass*.01),o?.56:.81,1.14)
 const t=f*.32*(1-.36*late),bob=R((1+limb)*Math.abs(S(t))),L=R(26*scale)+4*(v.span-1),D=R([12,16,14][v.body]*scale)
 const y=91-R(((v.feet===1?34:29)+4*(v.limbs-1)+v.shape*.04)*(.61+.39*limb-.12*late))-bob
 const cx=84,hy=y-10+R(S(t+.5)+late*6+3*(1-g)),hx=cx+L+4
 function fur(x,y,a,b,coat=false){
  for(let j=-b;j<=b;j++)for(let i=-a;i<=a;i++){
   const q=(i/a)**2+(j/b)**2
   if(q>1.02)continue
   const z=hash(317*i+j*29),light=-j/b+i/a*.25
   let c=B+clip(3+R(1.7*light)+(z%11===1?1:0),1,6)
   if(coat){
    if(j>b*.42+S(i/4))c=B+(j>b*.8?3:5)
    else if(v.coat===1&&(i%10)**2+((j+R(3*S(i/6)))%8)**2<10||v.coat===2&&((i+40+R(S(j*.28)*2))%9)<3||v.coat===3&&q<.63&&j<1)c=A+3
    if(v.body===2&&j<4)c=B+((i+40+((j>>2)&1)*3)%7===0||j%5===0?2:4)
   }
   if(q>.88)c=j<0?B+5:B+1
   dot23(x+i,y+j,q>.94?0:c)
  }
 }
 const tail=R([10,28,37,29][v.tail]*(.53+.47*g))
 for(let pass=0;pass<2;pass++)for(let j=0;j<tail;j++){
  const q=j/tail,x=cx-L+5-j,u=y-2-R(12*S(q*2.7+t*.42)*q+q*[3,22,10,14][v.tail])
  const r=R([5,3+5*S(q*3),2,4][v.tail])+(1-pass)
  oval(x,u,r,r,pass?(q>.74||v.tail===3&&j%8<4?A+5:B+3):0)
  if(pass)dot23(x,u-r+1,B+5)
 }
 function leg(side,near){
  const x=cx+side*(L-10),phase=t+(near===+(side>0)?Math.PI:0),u=x+R((3+4*limb)*S(phase)),foot=91-R(Math.max(0,C(phase))*(3+3*limb))
  const knee=x-side*5+R(3*S(phase)),mid=R((foot+y)/2)+3
  for(let pass=0;pass<2;pass++)for(let j=y;j<=foot;j++){
   const a=j<mid?x+(knee-x)*(j-y)/(mid-y):knee+(u-knee)*(j-mid)/(foot-mid)
   const r=(j<mid?R(8-5*(j-y)/(mid-y)):3)-pass
   line(a-r,j,a+r,j,pass?B+(near?3:2):0)
   if(pass&&near)dot23(a+r,j,B+5)
  }
  oval(u+2,foot,6,3,0);oval(u+2,foot,5,2,near?A+4:B+2)
  for(let j=0;j<3;j++)dot23(u+3+j*2,foot+1,v.feet===2?62:B+1)
 }
 leg(-1,0);leg(1,0)
 if(v.back)for(let j=-L+6;j<L-3;j++){
  const n=R((o?.shield??1)*(v.back===1?6+j%4:v.back===2?13-2*((j+40)%7):14*C(j/L*1.5)))
  const top=y-D+R(7*(j/L)**2)
  line(cx+j,top+6,cx+j-4,top-n,0)
  if((j+40)%7)line(cx+j,top+6,cx+j-3,top-n+2,A+3+(j+40)%3)
 }
 fur(cx,y,L,D,true)
 for(let j=0;j<15;j++){
  const x=cx-16+j*2,u=y-D+R(3*((x-cx)/16)**2)+2
  if(Math.abs(x-cx)<L-3)line(x,u,x-3,u+1,late>.5?62:B+5)
 }
 leg(-1,1);leg(1,1)
 fur(cx-L+10,y+3,R(6+4*g),Math.max(3,D-3),true);fur(cx+L-6,y+2,R(5+3*g),R(6+4*g))
 if(o?.puberty>0){
  // Criniera e collare si sviluppano alla pubertà.
  const length=R(o.puberty*(o.male?12:8))
  for(let j=0;j<21;j++){
   const k=j-10,x=hx-8-R(4*C(k*.13)),z=hy+k+3
   const l=R(length*(.9+.1*S(j*1.9))*(o.male?1:j/20))
   if(l<1)continue
   line(x,z,x-l,z+R(k*.54),o.male?A+1:B+2)
   line(x,z,x-l+2,z+R(k*.54),o.male?A+2+j%3:B+5+j%2)
  }
 }
 for(const x of [hx+4,hx-7]){
  const n=R([9,23,14,20][v.ears]*(.43+.57*g))
  for(let j=0;j<n;j++){
   const a=x-R(j*(.24+.09*S(f*.1))),z=hy-6-j
   if(v.ears===3){
    line(a-1,z,a+1,z,0);dot23(a,z,22)
    if(j===8||j===14)line(a,z,a-5,z-5,21)
   }else{
    const k=R(v.ears===2?7*(1-j/n):5*S((j+2)/(n+2)*3.1))
    for(let i=-k;i<=k;i++)dot23(a+i,z,Math.abs(i)===k?0:Math.abs(i)<k-2?A+4:B+4)
   }
  }
 }
 fur(hx,hy,R(11+3*g),R(10+3*g))
 const end=hx+R(([16,23,22,19][v.head]+v.diet*.03)*(.74+.26*(o?.jaw??1)))
 for(let i=hx+4;i<=end;i++){
  const k=R(7-(i-hx-4)/(end-hx-4)*(v.head===2?7:4))
  line(i,hy+4-k,i,hy+4+k,0)
  if(k)line(i,hy+5-k,i,hy+3+k,late>.4?62:v.head===2?53:B+5)
 }
 line(hx+8,hy+6,end,hy+5,B+1);oval(end-1,hy+2,3,2,0);dot23(end,hy+1,62)
 if(v.head===3)for(let j=0;j<5;j++)line(end-7,hy+6+j,end-4-R(j*.7),hy+6+j,63)
 for(let j=0;j<3;j++)line(hx+6,hy+4+j,hx-6,hy+1+4*j,B+6)
 line(hx-3,hy-6,hx+7,hy-7,B+6)
 if(o&&v.cutaway){
  const w=L-3,h=D-1
  oval(cx,y,w+1,h+1,0);oval(cx,y,w,h,41)
  for(let j=0;j<2*w-6;j+=3)line(cx-w+4+j,y-R(h*.57),cx-w+5+j,y-R(h*.57),60)
  const pulse=Math.max(0,S(f*(.74-.25*g)))**3,breath=S(f*.19)
  const x=cx+R(w*.41),u=y-1
  const lungW=Math.max(3,R(w*.32*o.lungs)),lungH=Math.max(2,R((h*.67+breath)*o.lungs))
  line(x,hy+5,hx-6,hy+5,110);line(x,hy+5,x,u,109)
  for(const s of [-1,1]){
   oval(x+s*R(lungW*.8),u,lungW,lungH,26)
   oval(x+s*R(lungW*.8),u,lungW-1,lungH-1,29)
   line(x,u-2,x+s*lungW,u+1,31)
  }
  const belly=cx-R(w*.36),gut=Math.max(3,R(h*.65*o.stomach))
  oval(belly,y+1,gut+2,gut,43);oval(belly,y+1,gut+1,gut-1,52)
  oval(belly-1,y,gut-1,Math.max(1,gut-2),54)
  line(belly,y+1,belly+R(S(t)*2),y+2,43)
  const a=x-2,b=y+1,r=Math.max(2,R(h*.31*o.heart+pulse))
  line(a,b,cx-w+5,y-2,66);line(a,b,a,y-h+2,67)
  oval(a,b,r,r,65);oval(a,b-1,r-1,r-1,67)
  dot23(a-1,b-2,70);dot23(a,b-2,69)
 }
 if(o?.eyes<.05||f%83<3)line(hx,hy-2,hx+7,hy-3,0)
 else{oval(hx+4,hy-2,4,4,0);oval(hx+5,hy-2,2,3,51);oval(hx+5,hy-3,1,2,0);oval(hx+3,hy-4,1,1,63);dot23(hx+6,hy,55)}
 ctx.putImageData(img,0,0)
}

// Finestra locale di dodici per sette celle con pista, parentela e segnali.
function habitat25(w,r){
 const center=r.mind.path.at(-1),x0=center%W-6,y0=Math.floor(center/W)-3
 const canvas=$('scene25'),ctx=canvas.getContext('2d'),img=ctx.createImageData(192,112),pixels=new Uint32Array(img.data.buffer)
 function put(x,y,c){if(x>=0&&x<192&&y>=0&&y<112)pixels[x+192*y]=palette[c]}
 const X=i=>(i%W-x0)*16+8,Y=i=>(Math.floor(i/W)-y0)*16+8
 for(let y=0;y<112;y++)for(let x=0;x<192;x++){
  const u=x0+(x>>4),v=y0+(y>>4),i=u+v*W,c=u>=0&&u<W&&v>=0&&v<H?w.cells[i]:null
  const k=hash(i*3517+(x%16)+16*(y%16))
  let color=!c?0:c.water?26+k%3:c.rim?90+k%3:c.ash?1:c.tree?33+k%3:10+Math.floor(c.food*2)+k%2
  if(c&&!c.tree&&!c.rim&&!c.water&&k%103===0)color=22
  put(x,y,color)
 }
 for(let y=0;y<7;y++)for(let x=0;x<12;x++){
  const i=x0+x+(y0+y)*W
  if(x+x0<0||x+x0>=W||!w.cells[i]?.tree)continue
  const u=x*16+6,v=y*16+10
  for(let j=0;j<6;j++)put(u,v+j,2)
  for(let j=0;j<13;j++)for(let k=-(j>>1);k<=(j>>1);k++)put(u+k,v-11+j,9+(j%4===0?1:0)+(k>1?2:0))
 }
 const path=r.mind.path
 for(let n=1;n<path.length;n++){
  const i=path[n-1],j=path[n]
  for(let k=0;k<16;k++)if(k%4<3)put(X(i)+(X(j)-X(i))*k/16,Y(i)+(Y(j)-Y(i))*k/16,20+Math.floor(3*n/path.length))
 }
 const sprites=w.animals.filter(a=>X(a.i)>=0&&X(a.i)<192&&Y(a.i)>=0&&Y(a.i)<112)
 .sort((a,b)=>a.i-b.i).map(a=>{
  const q=w.book[a.id],related=q.parent===r.id||q.father===r.id||r.parent===a.id||r.father===a.id
  return {a,v:phenotype(w,a,true),x:X(a.i),y:Y(a.i),related}
 })
 const bg=pixels.slice()
 return f=>{
  pixels.set(bg)
  for(const {a,v,x,y,related} of sprites){
   const selected=a.id===r.id,z=clip(.43*Math.sqrt(v.mass*.01),.28,.56)
   for(let j=-7;j<=7;j++)put(x+j,y+5,8)
   if(related||selected)for(const d of [-1,1])for(let n=0;n<5;n++){
    put(x+d*(8-n),y+6,selected?55:30);put(x+8*d,y+6-n,selected?55:30)
   }
   drawOrganism(v,f+a.id,false,a.shape,a.diet,(u,h,c)=>put(x+a.face*Math.round(u*z),y+4+Math.round(h*z),c))
   const call=w.radio?.events[w.book[a.id].voice.sent]
   if(call?.day===w.t){
    const t=y-15+Math.round(Math.sin(f*.3)),color=[54,30,77][call.tone]
    for(let n=0;n<=call.tone;n++)for(let j=0;j<3;j++)put(x+n*2-1,t-j,color)
    continue
   }
   const event=w.book[a.id].mind.events[0]
   if(event?.[0]===w.t){
    const t=y-15+Math.round(Math.sin(f*.2)),col=/Nutre|Riceve/.test(event[1])?55:68
    for(const [k,l] of [[-1,0],[1,0],[-1,1],[0,1],[1,1],[0,2]])put(x+k,t+l,col)
   }
  }
  ctx.putImageData(img,0,0)
 }
}

function lodge28(x,y,level,put){
 for(let u=-8;u<=8;u++)put(x+u,y+1,8)
 for(let j=0;j<Math.min(11,Math.ceil(level*3));j++){
  const w=Math.round(8*Math.sqrt(1-(j/11)**2))
  for(let i=-w;i<=w;i++){
   const k=hash(i+j*37)%7
   let c=j>=7?10+k%4:2+(j%3===0?0:1)+(k===0?1:0)
   if(Math.abs(i)===w)c=1
   if(level>=3&&i*i+(j-1)**2*.45<8)c=j<1?2:0
   put(x+i,y-j,c)
  }
 }
 if(level>=3)for(let i=-4;i<=4;i++)put(x+i,y-11+(i&1),12+Math.abs(i)%3)
}
function scene28(w,hunt,hut){
 const canvas=$('play28'),ctx=canvas.getContext('2d'),img=ctx.createImageData(192,112),p=new Uint32Array(img.data.buffer)
 function put(x,y,c){x=Math.round(x);y=Math.round(y);if(x>=0&&x<192&&y>=0&&y<112)p[192*y+x]=palette[c]}
 function stroke(x,y,u,v,c){
  const n=Math.max(1,Math.ceil(Math.hypot(u-x,v-y)))
  for(let i=0;i<=n;i++)put(x+(u-x)*i/n,y+(v-y)*i/n,c)
 }
 const seed=hunt?.p??hut?.i??w.seed
 for(let y=0;y<112;y++)for(let x=0;x<192;x++){
  const q=hash(x+417*y+seed),edge=Math.min(x,191-x,y,111-y)
  let c=edge<5+q%6?33+q%3:10+Math.round(Math.sin(x*.08+y*.14))+q%2
  if(q%83===0)c=14
  put(x,y,c)
 }
 for(let n=0;n<115;n++){
  const x=hash(n+seed)%192,y=hash(n*7+seed)%112
  stroke(x,y,x-1,y-3,13);stroke(x,y,x+1,y-2,14)
  if(n%4===0)put(x-1,y-4,n%3?22:70)
 }
 for(let n=0;n<22;n++){
  const x=hash(n*13+seed)%192,y=(n%2?7:109)+hash(seed+n)%8
  for(let j=0;j<18;j++)for(let k=-(j>>1);k<=j>>1;k++)put(x+k,y-17+j,8+(j%5===1?2:1)+(k>1?2:0))
 }
 const bg=p.slice()
 const members=hunt?[hunt.leader,hunt.helper,hunt.prey]:hut?Object.keys(hut.builders).slice(0,3):[]
 const actors=members.map((id,j)=>{
  const a=w.book[id],v=phenotype(w,a,true,a.dna,hunt?.ages[j])
  return {a,v}
 })
 return f=>{
  p.set(bg)
  const t=(f%96)/96
  if(!hunt&&hut){
   lodge28(96,65,hut.hp,(x,y,c)=>{
    for(let i=0;i<3;i++)for(let j=0;j<3;j++)put(96+(x-96)*3+i,65+(y-65)*3+j,c)
   })
   if(hut.hp>=3){
    for(let i=-22;i<24;i++){
     const y=43-Math.round(10*Math.cos(i/17)),z=hash(i+seed)
     stroke(97+i,y,97+i-2,y+z%8+3,9+z%4)
     stroke(97+i,y,98+i,y-1-z%4,11+z%4)
     if(z%7===1)put(98+i,y-4,22)
    }
    for(const dir of [-1,1]){
     for(let j=0;j<5;j++)stroke(97+dir*11,66-j*3,97+dir*(21+j),65-j*3,2)
     stroke(97+dir*10,66,97+dir*8,54,4)
     stroke(97+dir*8,54,97,51,3)
     stroke(97+dir*9,66,97+dir*7,55,1)
    }
   }
   for(let j=0;j<8;j++)stroke(78+5*j,71,86+j*4,74+(j%2),j%2?3:4)
  }
  for(const [k,{a,v}] of actors.entries()){
   let x,y,face,walking=true
   if(hunt){
    const i=[hunt.from,hunt.block,hunt.p][k],dx=i%W-hunt.p%W,dy=Math.floor(i/W)-Math.floor(hunt.p/W)
    const phase=Math.min(1,t*1.7)
    x=96+dx*(68-26*phase);y=68+dy*(35-10*phase)
    if(k===2){
     const u=clip((t-.58)*3)
     if(hunt.success&&u>.65)continue
     x+=hunt.success?0:60*u;y+=hunt.success?0:16*u
    }
    face=dx>0?-1:1;walking=t<.6||k===2
    const color=[54,30,68][k]
    stroke(x-9,y+3,x+9,y+3,color)
    if(k===0&&hunt.guided)for(let j=0;j<3;j++)stroke(x+j*3,y-28,x+j*3,y-30-2*Math.sin(f*.33+j),54)
   }else{
    face=k===1?-1:1
    x=[36,156,62][k]+face*12*Math.sin(f*.09);y=[65,71,92][k]
    if(Math.cos(f*.09)<0)face=-face
    stroke(x+face*13,y-8,x+face*20,y-12,20)
   }
   drawOrganism(v,f+k*5,walking,a.shape,a.diet,(u,h,c)=>put(x+u*face,y+h,c))
  }
  ctx.putImageData(img,0,0)
 }
}
function claims28(w,hut){
 const c=w.collective,el=$('atlas28'),ctx=el.getContext('2d')
 el.width=W*2;el.height=H*2
 const img=ctx.createImageData(el.width,el.height),buf=new Uint32Array(img.data.buffer)
 function tile(i,color){
  const k=2*(i%W)+4*W*Math.floor(i/W)
  buf[k]=buf[k+1]=buf[k+2*W]=buf[k+2*W+1]=palette[color]
 }
 w.cells.forEach((v,i)=>tile(i,v.water?26:v.rim?90:v.tree?33:10))
 for(const [i,v] of Object.entries(c.claims))tile(+i,v.home===hut?.id?54:[29,68,76,44,21,109,52][hash(v.home)%7])
 for(const b of c.dens)if(b?.hp>=3)tile(b.i,63)
 ctx.putImageData(img,0,0)
 if(hut){
  ctx.strokeStyle='#ffdc78';ctx.lineWidth=2
  ctx.strokeRect(2*(hut.i%W)-6,2*Math.floor(hut.i/W)-6,14,14)
 }
}

// Daily observations are replayed over the present terrain.
function scene30(w,event,trip){
 const canvas=$('play30'),ctx=canvas.getContext('2d'),img=ctx.createImageData(240,144),p=new Uint32Array(img.data.buffer)
 function put(x,y,c){x=Math.round(x);y=Math.round(y);if(x>=0&&x<240&&y>=0&&y<144)p[y*240+x]=palette[c]}
 const hut=w.collective.dens[event?.home],goal=trip?.goal??hut?.i??Math.floor(H/2)*W+Math.floor(W/2)
 const points=[goal,hut?.i??goal,...(trip?.tracks.flat().map(a=>a[1])||[])]
 const bounds=f=>[Math.min(...points.map(f)),Math.max(...points.map(f))]
 const [l,r]=bounds(i=>i%W),[u,d]=bounds(i=>Math.floor(i/W))
 const scale=Math.min(19,Math.floor(190/Math.max(1,r-l)),Math.floor(96/Math.max(1,d-u)))
 const xx=i=>120+Math.round(scale*(i%W-(l+r)/2)),yy=i=>80+Math.round(scale*(Math.floor(i/W)-(u+d)/2))
 for(let y=0;y<144;y++)for(let x=0;x<240;x++){
  const a=Math.round((x-120)/scale+(l+r)/2),b=Math.round((y-80)/scale+(u+d)/2)
  const v=a>=0&&a<W&&w.cells[a+b*W],q=hash(x+y*313+goal)
  const base=!v?0:v.rim?89:v.water?25:v.ash?1:v.tree?32:9
  put(x,y,base+q%3)
  if(v&&!v.water&&!v.rim&&!v.ash&&q%113===0){
   put(x,y-1,13);put(x-1,y-2,12);put(x+1,y-2,14)
   if(q%3===0)put(x,y-3,22)
  }
 }
 for(const h of w.collective.dens)if(h?.hp>0&&h.id!==trip?.to&&h!==hut&&Math.abs(xx(h.i)-120)<128&&Math.abs(yy(h.i)-72)<80)lodge28(xx(h.i),yy(h.i),h.hp,put)
 if(hut){
  const x=xx(hut.i),y=yy(hut.i)
  if(hut.village&&w.morph.rules.village){
   lodge28(x-16,y-9,3,put);lodge28(x+16,y-10,3,put)
   for(let j=-22;j<=22;j++)put(x+j,y+4+(j&1),3)
  }
  lodge28(x,y,3,put)
 }
 if(trip)for(let k=-8;k<=8;k++)for(const dir of [-1,1]){
  put(xx(goal)+k,yy(goal)+dir*8,54);put(xx(goal)+dir*8,yy(goal)+k,54)
 }
 const bg=p.slice()
 const actors=(event?.ids||[]).slice(0,4).map((id,k)=>{
  const a=w.book[id],path=trip?.tracks.map(row=>row.find(v=>v[0]===id)?.[1])||[]
  return {a,v:phenotype(w,a,true,a.dna,a.age),path,k}
 })
 return f=>{
  p.set(bg)
  const last=(trip?.tracks.length||1)-1,t=Math.min(last,(f/11)%(last+3)),n=Math.floor(t)
  for(const {a,v,path,k} of actors){
   let x=xx(goal)+[-32,32,-14,14][k],y=yy(goal)+[9,11,30,30][k],face=k%2?-1:1
   if(trip){
    const i=path[n],j=path[n+1]??i
    if(i==null)continue
    for(let b=0;b<=n;b++)if(path[b]!=null){
     const x=xx(path[b]),y=yy(path[b])+k*3
     for(let q=-1;q<=1;q++){put(x+q,y,k?30:54);put(x,y+q,k?30:54)}
    }
    x=xx(i)+(xx(j)-xx(i))*(t-n);y=yy(i)+(yy(j)-yy(i))*(t-n)
    face=xx(j)<xx(i)?-1:1
   }else x+=5*Math.sin(f*.08+k)
   drawOrganism(v,f+k*7,!trip||t<last,a.shape,a.diet,(u,h,c)=>put(x+u*face,y+h,c))
   for(let z=-5;z<=5;z++)put(x+z,y+2,k?30:54)
  }
  if(trip?.to&&n===last)lodge28(xx(goal),yy(goal),2,put)
  ctx.putImageData(img,0,0)
  $('time30').textContent=trip?'G'+(trip.start+n)+' · viaggio '+trip.id+' · '+(n+1)+' / '+trip.tracks.length:event?'G'+event.day+' · scena illustrativa':'In attesa dei primi rifugi'
 }
}

function market31(w,e){
 const canvas=$('play31'),ctx=canvas.getContext('2d'),img=ctx.createImageData(240,128),p=new Uint32Array(img.data.buffer)
 function put(x,y,c){x=Math.round(x);y=Math.round(y);if(x>=0&&x<240&&y>=0&&y<128)p[y*240+x]=palette[c]}
 function bar(x,y,u,v,c){for(let j=y;j<y+v;j++)for(let i=x;i<x+u;i++)put(i,j,c)}
 const seed=e?.home??w.seed
 for(let x=0;x<240;x++){
  const z=hash(x+seed),h=46+Math.round(7*Math.sin(x/22)+4*Math.cos(x/9))
  for(let y=0;y<128;y++){
   const q=hash(x+y*253+seed)
   const path=Math.abs(y-92-4*Math.sin(x/22))<10
   let c=y<50?104+Math.floor(y/10):33
   if((x-120)**2+(y-25)**2<170)c=6
   if(y>h-9)c=35
   if(y>h-z%6)c=33
   if(y>69)c=path?17+q%3:10+q%3
   put(x,y,c)
  }
 }
 for(let k=0;k<23;k++){
  const x=hash(k+seed)%240,y=62+hash(k+seed+8)%12
  bar(x-1,y-22,3,23,16)
  for(let j=0;j<30;j++){
   const width=2+Math.floor(j*.33)-j%7*.4
   for(let u=-Math.floor(width);u<=width;u++)put(x+u,y-39+j,8+(u>0?1:0)+(j%7===6?0:1)+hash(x+u+j*23)%2)
  }
 }
 for(let k=0;k<300;k++){
  const x=hash(seed+3*k)%240,y=104+hash(seed+k)%25
  bar(x,y-3,1,4,10);put(x+1,y-3,14)
  if(k%6===0)put(x,y-4,k%5?22:69)
 }
 function shelter(x){
  for(let j=0;j<34;j++){
   const r=Math.floor(35*Math.sqrt(1-(j/34)**2))
   for(let i=-r;i<=r;i++){
    const q=hash(i+37*j+x)
    put(x+i,82-j,i*i+j*j*.45<110?0:j>22?10+q%4:j%6===0?16:17+q%3)
   }
  }
  for(const dir of [-1,1]){
   bar(x+dir*14,63,3,21,16);bar(x+dir*14,65,1,18,20)
   for(let j=0;j<16;j++)bar(x+dir*j,58+Math.floor(j/2),2,3,19)
  }
  for(let j=-21;j<=21;j++)bar(x+j,48+Math.floor(j*j/80),1,3+hash(j+x)%5,11+hash(x+j)%4)
 }
 shelter(38);shelter(202)
 function cargo(x,y,fiber){
  if(fiber){
   for(let j=0;j<7;j++)bar(x-6+j%2,y-j,12,1,9+j%4)
   bar(x-3,y-7,1,8,21);bar(x+3,y-7,1,8,21)
  }else{
   for(let j=0;j<5;j++)bar(x-5-j%2,y-j,11+j%2*2,1,17+j%3)
   for(let j=-5;j<=5;j++)bar(x+j,y-6+Math.floor(j*j/12),1,2,21+hash(x+j)%3)
  }
 }
 for(const [x,id] of [[11,e?.home],[228,e?.target||e?.home]]){
  const s=w.guild.stores[id]
  if(s)for(let k=0;k<Math.min(6,x===11?s.food:s.fiber);k++)cargo(x+(x===11?1:-1)*13*(k%2),94-8*(k>>1),x!==11)
 }
 const bg=p.slice(),actors=[e?.a,e?.b].filter(Boolean).map(id=>{
  const r=w.book[id];return {r,v:phenotype(w,r,true,r.dna,r.age)}
 })
 return f=>{
  p.set(bg)
  const t=(f%130)/130,walk=clip(Math.min(t,1-t)*2.65)
  actors.forEach(({r,v},k)=>{
   const dir=k?-1:1,face=t<.63?dir:-dir
   const x=(k?194:46)+dir*53*walk,y=97+k*6
   drawOrganism(v,f+k*7,walk<1,r.shape,r.diet,(u,h,c)=>put(x+face*u,y+h,c))
   if(e.type==='trade')cargo(Math.round(x+dir*17),y-2,t<.5?!!k:!k)
   else if(walk===1)for(let j=0;j<3;j++)bar(Math.round(x)+j*4-4,y-31-Math.round(Math.sin(f*.28+j)*2),2,4,54)
  })
  ctx.putImageData(img,0,0)
 }
}

function land32(m,f,put,xy,inside,tiles,front){
 const n=m.niche,g=m.morph.rules
 function line(x,y,u,v,c){
  const count=Math.max(1,Math.abs(u-x),Math.abs(y-v))
  for(let k=0;k<=count;k++)put(Math.round(x+(u-x)*k/count),Math.round(y+(v-y)*k/count),c)
 }
 if(!front&&g.trail)for(const i of tiles){
  if(!(n.paths[i]?.wear>=9))continue
  const [x,y]=xy(i)
  for(let j=-3;j<=3;j++)line(x-4,y+j,x+4,y+j,17+hash(i+j)%3)
  for(const j of vicini[i])if(n.paths[j]?.wear>=9){
   const [u,v]=xy(j)
   for(let q=-2;q<=2;q++)line(x+q,y-q,u+q,v-q,17+hash(i+q)%3)
  }
 }
 for(const [id,s] of Object.entries(n.sites)){
  const hut=m.collective.dens[id]
  if(!inside(hut.i))continue
  const [x,y]=xy(hut.i)
  if(!front&&s.farm&&g.farm){
   const [a,b]=xy(s.farm.i),cell=m.cells[s.farm.i]
   for(let j=-7;j<=7;j++)for(let k=-7;k<=7;k++)put(a+j,b+k,Math.abs(j)===7||Math.abs(k)===7?16:17+(k%4===0?0:1)+hash(j+17*k)%2)
   for(let j=-5;j<=5;j+=5)for(let k=-3;k<=5;k+=4){
    const h=1+Math.round(4*cell.food),wind=Math.round(Math.sin(f*.14+j+k))
    line(a+j,b+k,a+j+wind,b+k-h,11)
    put(a+j-1,b+k-1,13);put(a+j+1,b+k-2,14)
    put(a+j+wind,b+k-h,cell.food>.55?22:14)
   }
   const managed=m.mosaic?.sites[id]
   if(managed?.bees&&m.morph.rules.apiary){
    for(let k=0;k<6;k++){
     const radius=4-Math.floor(k/2)
     line(a-radius,b-4-k,a+radius,b-4-k,k%2?21:18)
    }
    put(a,b-5,0);put(a+1,b-5,0)
   }
   const colony=m.herd?.pens[id]
   if(colony)for(let k=0;k<Math.min(3,colony.ids.length);k++){
    const z=m.herd.stock[colony.ids[k]]
    const x=a-5+5*k,y=b-4+4*(k%2)+Math.round(Math.sin(f*.14+k))
    put(x,y,0);put(x+1,y,z.traits[0]>.55?54:20);put(x,y-1,(f+k)%6<3?30:28)
   }
   if(s.ditch&&g.ditch){
    const [u,v]=xy(s.ditch.i),wet=s.ditch.flow>0
    for(let k=-2;k<=2;k++){
     const dx=k*Math.sign(b-v),dy=k*Math.sign(u-a)
     line(u+dx,v+dy,a+dx,b+dy,Math.abs(k)===2?16:wet?27:18)
    }
    if(wet)for(let k=0;k<3;k++){
     const t=((f+10*k)%30)/30
     put(Math.round(u+(a-u)*t),Math.round(v+(b-v)*t),31)
    }
   }
  }
  if(front&&s.depot&&g.depot){
   for(let k=-4;k<=4;k++){
    line(x+6+k,y-4,x+6+k,y+3,k%3?18:16)
    line(x+6+k,y-9+Math.abs(k),x+6+k,y-5+Math.abs(k),20+Math.abs(k)%3)
   }
   line(x+2,y-2,x+10,y-2,16);line(x+2,y+2,x+10,y+2,16)
  }
  if(front&&s.fence&&g.fence){
   for(let k=-10;k<=10;k+=2)if(Math.abs(k)>2){
    line(x+k,y+4,x+k,y+9,16);line(x+k+1,y+5,x+k+1,y+9,19);put(x+k,y+3,21)
   }
   for(const dir of [-1,1])line(x+dir*4,y+7,x+dir*10,y+7,17)
  }
 }
}
function scene32(w,i){
 const el=$('play32'),ctx=el.getContext('2d'),img=ctx.createImageData(176,112),p=new Uint32Array(img.data.buffer)
 function put(x,y,c){if(x>=0&&x<176&&y>=0&&y<112)p[176*y+x]=palette[c]}
 const xy=j=>[88+16*(j%W-i%W),56+16*(Math.floor(j/W)-Math.floor(i/W))]
 const inside=j=>Math.abs(j%W-i%W)<=7&&Math.abs(Math.floor(j/W)-Math.floor(i/W))<=5
 const tiles=[]
 for(let b=-3;b<=3;b++)for(let a=-5;a<=5;a++){
  const j=i+b*W+a,v=w.cells[j]
  if(!v||i%W+a<0||i%W+a>=W)continue
  tiles.push(j)
  const [x,y]=xy(j)
  for(let k=-8;k<8;k++)for(let u=-8;u<8;u++){
   const q=hash((x+k)*313+y+u+w.seed)
   const base=v.water?25:v.rim?89:v.ash?1:v.tree?33:v.moist<.3?82:10
   put(x+k,y+u,base+q%2)
   if(!v.water&&!v.rim&&!v.ash&&q%53===0){put(x+k,y+u,13);put(x+k+1,y+u-1,q%5?14:22)}
  }
  if(v.tree){
   for(let k=-10;k<=4;k++)put(x,y+k,16)
   for(let k=-7;k<=7;k++)for(let u=-7;u<=7;u++)if(u*u+k*k<38+hash(u+k*17)%14)put(x+u,y-6+k,8+Math.floor((7-k)*.24)+hash(j+u+k)%2)
  }
 }
 const bg=p.slice(),near=w.collective.dens.filter(h=>h?.hp>0&&inside(h.i))
 const actors=w.animals.filter(a=>inside(a.i)).map(a=>[a,phenotype(w,a)])
 return f=>{
  p.set(bg)
  land32(w,f,put,xy,inside,tiles,false)
  for(const h of near){const [x,y]=xy(h.i);lodge28(x,y+5,h.hp,put)}
  land32(w,f,put,xy,inside,tiles,true)
  for(const [a,v] of actors){
   const [x,y]=xy(a.i)
   drawOrganism(v,f+a.id,false,a.shape,a.diet,(u,k,c)=>put(Math.round(x+u*a.face*.6),Math.round(y+6+k*.6),c))
  }
  for(const dir of [-1,1])for(const side of [-1,1])for(let q=6;q<=10;q++){
   put(88+dir*q,56+side*10,54);put(88+dir*10,56+side*q,54)
  }
  ctx.putImageData(img,0,0)
 }
}
function mapWorks32(m,f,front){
 const xy=i=>[i%W*16+8,Math.floor(i/W)*16+8]
 land32(m,f,dot,xy,i=>{
  const [x,y]=xy(i)
  return x>=camera.x-48&&x<camera.x+650/camera.zoom+48&&y>=camera.y-48&&y<camera.y+410/camera.zoom+48
 },visibleCells(),front)
}

// Macro view of the selected fictional sap feeder. The abdominal sac reflects yield.
function portrait33(z,home){
 const el=$('play33'),ctx=el.getContext('2d'),img=ctx.createImageData(208,120),p=new Uint32Array(img.data.buffer)
 function put(x,y,c){x=Math.round(x);y=Math.round(y);if(x>=0&&x<208&&y>=0&&y<120)p[x+y*208]=palette[c]}
 function line(x,y,a,b,c){
  const n=Math.ceil(Math.max(1,Math.abs(a-x),Math.abs(b-y)))
  for(let i=0;i<=n;i++)put(x+(a-x)*i/n,y+(b-y)*i/n,c)
 }
 function oval(x,y,rx,ry,c){
  for(let j=-ry;j<=ry;j++){
   const w=Math.round(rx*Math.sqrt(1-(j/ry)**2))
   line(x-w,y+j,x+w,y+j,c)
  }
 }
 const seed=home||1
 for(let y=0;y<120;y++)for(let x=0;x<208;x++)put(x,y,104+Math.floor(Math.min(5,y/14)))
 oval(166,28,16,16,6)
 for(let i=0;i<208;i++){
  const y=55+Math.round(9*Math.cos(i*.04))+hash(i)%4
  line(i,y,i,120,34)
  line(i,77+6*Math.sin(i*.07),i,120,9)
 }
 for(let k=0;k<34;k++){
  const x=hash(k+seed)%208,y=42+hash(k+9)%73,dir=k%2?1:-1
  line(x,120,x+dir*11,y,11)
  for(let j=0;j<4;j++)oval(x+dir*11+dir*j,y+6*j,4+j,3,10+(j+k)%3)
  if(k%3===0){oval(x+dir*11,y,4,3,69);oval(x+dir*11,y-1,2,2,22)}
 }
 for(let x=0;x<208;x++){
  const y=92+Math.round(8*Math.sin(x/46)),q=hash(x+seed)
  line(x,y,x,120,8);line(x,y+1,x,y+11+q%5,11);line(x,y+1,x,y+3,14)
  if(x%12===0)line(x,y+3,x+10,y+13,12)
 }
 for(const x of [18,37,177,192]){
  const y=94+Math.round(8*Math.sin(x/46))
  oval(x,y,4,3,27);oval(x,y-1,3,2,30);put(x-1,y-2,7)
 }
 const bg=p.slice()
 return f=>{
  p.set(bg)
  if(z){
   const [sweet,calm]=z.traits,t=f*.12,dy=Math.round(1.5*Math.sin(t)),rx=22+Math.round(16*sweet)
   const amber=calm>.55?16:96
   oval(105,94,50,4,8)
   function legs(side){
    for(let k=0;k<3;k++){
     const x=86+12*k,y=77+dy,dx=(k-1)*15+side*5,foot=x+dx*2
     for(let w=0;w<=2;w++){
      line(x+w,y,x+dx+w,70+dy,side<0?1:16+w)
      line(x+dx+w,70+dy,foot+w,94,side<0?1:16+w)
     }
     line(foot-3,94,foot+3,94,0);oval(x+dx,70+dy,3,3,1);oval(x+dx,69+dy,2,1,20)
    }
   }
   legs(-1)
   const x=125,y=60+dy
   oval(x,y,rx+2,25,0)
   for(let j=-23;j<=23;j++){
    const width=Math.round(rx*Math.sqrt(1-j*j/529))
    for(let i=-width;i<=width;i++){
     const band=(i+Math.round(.016*j*j)+50)%12
     put(x+i,y+j,amber+Math.max(0,Math.min(7,Math.floor((23-j)/8)+(band<3?-2:1))))
    }
   }
   oval(x+10,y-14,6,2,23);oval(x+18,y-10,2,1,7)
   const drop=Math.round(2+sweet*5+Math.sin(t))
   oval(x+rx+3,y+6,drop,drop+1,19);oval(x+rx+3,y+5,drop-1,drop,54);put(x+rx+2,y+2,7)
   oval(89,66+dy,23,20,0);oval(89,65+dy,21,18,33);oval(88,60+dy,18,11,36)
   legs(1)
   for(let side of [-1,1]){
    const dx=Math.round(6*Math.sin(t*(1.9-calm)+side)),tip=43+side*13+dx
    line(65,57+dy,tip+6,40+side*5,0);line(tip+6,40+side*5,tip,31+side*5+dx,0)
    oval(tip,31+side*5+dx,3,3,0);oval(tip,30+side*5+dx,2,2,22)
   }
   oval(63,67+dy,18,17,0);oval(63,66+dy,16,15,34);oval(61,62+dy,13,10,37)
   oval(57,65+dy,7,8,1);oval(55,62+dy,3,3,7);put(59,68+dy,30)
   line(57,80+dy,46,97,0);line(58,80+dy,47,97,18)
   const wing=30+Math.round((4-3*calm)*Math.sin(t*2))
   for(let j=0;j<50;j++){
    const w=Math.round(10*Math.sin(Math.PI*j/49)),v=55+dy-Math.round(wing*j/50)
    for(let k=-w;k<=w;k++)if(Math.abs(k)===w||(k+j)%3!==0)put(86+j,v+k,Math.abs(k)===w?25:k<0?30:29)
    put(86+j,v,31)
   }
  }
  ctx.putImageData(img,0,0)
 }
}

// Dorsello, quadrupede da soma. Le due coppie di zampe sfasate portano il carico.
function packAnimal34(x,y,f,dir,fiber,put){
 function px(u,v,c){put(Math.round(x+u*dir),Math.round(y+v),c)}
 function line(a,b,u,v,c){
  const n=Math.max(Math.abs(u-a),Math.abs(v-b),1)
  for(let i=0;i<=n;i++)px(a+(u-a)*i/n,b+(v-b)*i/n,c)
 }
 function oval(a,b,w,h,c){for(let j=-h;j<=h;j++){
  const r=Math.round(w*Math.sqrt(1-j*j/(h*h)));line(a-r,b+j,a+r,b+j,c)
 }}
 const t=f*.21,bob=Math.round(Math.cos(2*t))
 oval(0,0,23,2,8)
 for(let k=0;k<4;k++){
  const side=k%2?1:-1,z=t+Math.PI*(k%2)+Math.floor(k/2)*1.6
  const hip=side*12,foot=hip+Math.round(6*Math.cos(z)),lift=Math.max(0,Math.round(4*Math.sin(z)))
  const knee=hip+Math.round((foot-hip)/2)-side*2
  for(let j=-2;j<=2;j++){
   const c=k<2?16:j===-2?1:18
   line(hip+j,-17+bob,knee+j,-9-lift,c)
   line(knee+j,-9-lift,foot+j,-2-lift,c)
   px(foot+j,-1-lift,0)
  }
 }
 for(let k=0;k<3;k++)line(-17,-25+k,-26,-16+k+Math.round(3*Math.sin(t)),17+k)
 y+=bob
 oval(0,-23,21,11,0);oval(0,-23,20,10,18);oval(1,-20,17,6,20)
 for(let k=0;k<12;k++)line(14+k,-21,18+k,-34,k===11?0:k<5?17:19)
 oval(26,-35,9,7,0);oval(26,-35,8,6,19)
 for(let j=0;j<5;j++)line(21+j,-39,18+j,-48+j,16+j%3)
 line(28,-40,30,-46,16);line(29,-40,31,-45,20)
 oval(32,-32,6,4,16);oval(32,-33,5,3,21);px(36,-34,1)
 oval(27,-37,2,2,0);px(28,-38,7)
 for(let i=-13;i<=11;i++){
  const k=hash(i+63)
  line(i,-36,i,-18,Math.abs(i)%5===0?16:26+(k%3))
  px(i,-20,30)
  line(i,-36,i,-44+k%4,fiber?10+k%4:19+k%4)
  if(i===-10||i===8)line(i,-43,i,-19,17)
 }
 for(let i=-12;i<=10;i++)px(i,-37,4)
}
function scene34(v,trip,flight){
 const canvas=$('play34'),ctx=canvas.getContext('2d'),img=ctx.createImageData(224,128),p=new Uint32Array(img.data.buffer)
 function put(x,y,c){x=Math.round(x);y=Math.round(y);if(x>=0&&x<224&&y>=0&&y<128)p[224*y+x]=palette[c]}
 function bar(x,y,w,h,c){for(let i=0;i<w;i++)for(let j=0;j<h;j++)put(x+i,y+j,c)}
 function oval(x,y,w,h,c){for(let j=-h;j<=h;j++){
  const u=Math.round(w*Math.sqrt(1-j*j/(h*h)));bar(x-u,y+j,u*2+1,1,c)
 }}
 const seed=v?.id??6,[grain,dry,nectar]=v?.traits||[.4,.4,.5]
 for(let x=0;x<224;x++){
  const h=65+Math.round(9*Math.sin(x/22)+5*Math.sin(x/8))
  for(let y=0;y<128;y++){
   let c=104+Math.min(5,Math.floor(y/12)),k=hash(x+241*y+seed)
   if((x-169)**2+(y-28)**2<196)c=6
   if(y>h-15)c=35
   if(y>h-k%6)c=33
   if(y>76)c=11+k%3
   if(y>94&&y<111)c=17+k%3
   put(x,y,c)
  }
 }
 for(let j=0;j<25;j++){
  const x=hash(seed+j)%224,y=72+hash(seed+j)%10
  bar(x,y-20,2,20,16)
  for(let i=0;i<24;i++){
   const w=Math.floor(i*.29)+i%3
   bar(x-w,y-32+i,w*2+1,1,8+(i%4?1:2))
   bar(x-w,y-32+i,w,1,11+i%2)
  }
 }
 for(let n=0;n<160;n++){
  const x=hash(seed+5*n)%224,y=112+hash(n+seed)%18
  bar(x,y-3,1,4,10);put(x+1,y-2,14)
  if(n%7===0)bar(x-1,y-4,2,2,n%2?69:23)
 }
 function plant(x,y,h,t){
  const bend=3*Math.sin(t+x)
  for(let j=0;j<h;j++){
   const a=x+bend*j/h
   bar(a,y-j,2,1,10);put(a+1,y-j,14)
   if(j%11===5)for(let k=0;k<12;k++)bar(a+(j%2?1:-1)*k,y-j-k/2,2,3,k<6?11:dry>.55?20:13)
  }
  const r=2+Math.round(nectar*3)
  for(let j=0;j<6;j++)oval(x+bend+Math.cos(j*1.047)*r,y-h+Math.sin(j*1.047)*r,r,r,j%2?69:70)
  oval(x+bend,y-h,r,r,22)
  for(let j=0;j<2+Math.floor(grain*6);j++)oval(x+bend+(j%2?3:-3),y-h+7+j*2,2,2,19+j%4)
 }
 if(!trip){
  bar(19,70,42,19,16)
  for(let j=0;j<5;j++){bar(20+j*2,66-j*6,39-4*j,6,19);bar(20+j*2,66-j*6,39-4*j,2,22)}
  bar(33,67,13,5,0);bar(17,72,46,3,17)
 }
 const bg=p.slice()
 return f=>{
  p.set(bg)
  for(let j=0;j<6;j++)plant(83+j*25,89-j%3*3,27+(hash(seed+j)%28),f*.06)
  if(trip){
   const phase=f%200/200,dir=phase<.5?1:-1
   packAnimal34(35+Math.min(phase,1-phase)*292,106,f,dir,dir<0,put)
  }else if(v){
   for(let j=0;j<(flight?4:2);j++){
    const t=f*.048+j*2.7,x=109+64*Math.cos(t),y=43+16*Math.sin(t*2)+j*3
    oval(x-2,y-5,4,2+Math.round(Math.sin(2*f+j)),30);oval(x,y,7,4,0)
    for(let k=-4;k<=2;k+=4)bar(x+k,y-3,2,7,54)
    put(x+(Math.sin(t)>0?-5:5),y-1,7);bar(x-2,y+4,2,2,20)
   }
  }
  ctx.putImageData(img,0,0)
 }
}
function map34(w,f,progress){
 const q=w.mosaic
 const xy=(i,j,t)=>[Math.round(8+16*(i%W+(j%W-i%W)*t)),Math.round(9+16*(Math.floor(i/W)+(Math.floor(j/W)-Math.floor(i/W))*t))]
 for(const v of q.routes)if(!v.end){
  const u=w.collective.dens[v.from].i,b=w.collective.dens[v.to].i
  const t=Math.max(0,(w.t-v.start-(v.delay||0)-1+progress)/v.leg)
  const [x,y]=xy(u,b,Math.min(t,2-t))
  if(x<camera.x-22||x>camera.x+640/camera.zoom+22||y<camera.y-22||y>camera.y+400/camera.zoom+22)continue
  packAnimal34(0,0,f+v.id,(u%W>b%W?-1:1)*(t>1?-1:1),t>1,(a,b,c)=>dot(x+Math.round(.42*a),y+Math.round(.42*b),c))
 }
 if(w.morph.rules.apiary)for(let k=q.visits.length-1;k>=0&&q.visits[k].day===w.t;k--){
  const v=q.visits[k],t=(1-Math.cos(f*.073+v.from))*.5
  const [x,y]=xy(v.source,v.target,t)
  const h=y-6-Math.round(Math.sin(3.14*t)*9)
  span(x-2,h,5,0);span(x-1,h-1,3,54);dot(x,h,54);dot(x,h-2,30);dot(x+1,h-2-f%2,31)
 }
}

// Ricostruzione illustrativa del sito. La scena usa la stessa tavolozza del terreno.
function ruins36(r,phase,swarm,patch){
 const el=$('play36'),ctx=el.getContext('2d'),img=ctx.createImageData(224,128),p=new Uint32Array(img.data.buffer)
 const seed=r?.home||patch?.home||swarm?.home||16,old=phase===1,age=r?100-r.integrity:46
 function put(x,y,c){x=Math.round(x);y=Math.round(y);if(x>=0&&x<224&&y>=0&&y<128)p[224*y+x]=palette[c]}
 function rect(x,y,w,h,c){for(let j=0;j<h;j++)for(let i=0;i<w;i++)put(x+i,y+j,c)}
 function ray(x,y,a,b,c){
  const n=Math.max(Math.abs(x-a),Math.abs(y-b),1)
  for(let k=0;k<=n;k++)put(x+(a-x)*k/n,y+(b-y)*k/n,c)
 }
 function oval(x,y,w,h,c){
  for(let j=-h;j<=h;j++){const u=Math.round(w*Math.sqrt(1-j*j/(h*h)));rect(x-u,y+j,u*2+1,1,c)}
 }
 for(let x=0;x<224;x++){
  const h=55+10*Math.cos(x*.054)+5*Math.sin(x*.09)
  for(let y=0;y<128;y++){
   const k=hash(seed+x+271*y)
   let c=y<50?104+Math.floor(y/10):109
   if((x-148)**2+(y-28)**2<190)c=6
   if(y>h-9)c=106
   if(y>h-4-k%5)c=35
   if(y>h+6-k%8)c=33
   if(y>82)c=10+k%3
   if(y>94&&Math.abs(x-105-12*Math.sin(y*.12))<(y-75)*.6)c=17+k%3
   put(x,y,c)
  }
 }
 for(let k=0;k<34;k++){
  const x=hash(seed+k)%224,y=75+hash(seed+k*17)%10
  rect(x-1,y-29,3,29,16)
  for(let j=0;j<29;j++){
   const w=Math.round(j*.25+j%7*.6)
   rect(x-w,y-36+j,2*w+1,1,8+(j%4?1:0));rect(x-w,y-36+j,w,1,10+j%3)
  }
 }
 for(const s of [-1,1]){
  const x=112+92*s
  for(let j=0;j<20;j++){
   ray(x+j-10,0,x+j-10-s*5,101,16+hash(j+seed)%3)
   ray(x-s*4,80+j,x-s*32,103,16+j%3)
   ray(x,55+j,x-41*s,7+j,16+j%2)
  }
  for(let k=0;k<65;k++){
   const q=hash(k+seed),u=x+(q%86-35)*-s,y=q%28-6
   oval(u,y,8+k%8,7,8+k%4);oval(u,y-5,6,3,10+k%4)
  }
 }
 function block(x,y,w,h){
  rect(x,y,w,h,88);rect(x+1,y+1,w-2,h-2,90);rect(x+1,y+1,w-3,2,92)
  for(let k=0;k<8;k++)put(x+hash(x+y+k)%(w-2)+1,y+1+hash(y+k)%(h-2),89+k%4)
  if(old){rect(x,y,w-2,1,12);rect(x+2,y,4,2,11)}
 }
 oval(109,99,66,5,8)
 if(r){
  if(!old)oval(110,83,27,19,0)
  for(const s of [-1,1]){
   const x=110+s*24
   for(let j=0;j<(old?(s>0?3:5):5);j++)block(x-8+(j%2),90-j*8,17,9)
   for(let k=0;k<(old?5:12);k++)block(x+s*(13+k%3*12)-6,92-7*Math.floor(k/3),13,8)
  }
  if(!old){
   for(let j=0;j<36;j++){
    const w=66-Math.round(j*1.65)
    for(let i=-w;i<=w;i++)put(110+i,66-j,(phase===2?16:80)+2+hash((i>>1)+j*3)%3)
   }
   for(let j=0;j<100;j++){
    const x=hash(seed+j)%124-62,y=66-Math.round((62-Math.abs(x))*.56)
    ray(110+x,y,110+x+Math.sign(x)*6,y+5,21)
   }
   rect(85,62,50,5,16);rect(87,63,46,2,19)
  }else{
   for(let j=0;j<6;j++){ray(78,57+j,123,74+j,16+j%3);ray(128,96+j,155,64+j,16+j%4)}
   for(let j=0;j<24;j++)block(53+hash(j+seed)%117,94+hash(seed+2*j)%12,7+j%6,5+j%3)
   for(let j=0;j<12+age*.3;j++){
    const x=79+hash(j+seed)%19,y=57+hash(j)%30
    ray(x,y,x-2,y+8,9);oval(x-2,y+6,3,2,11+j%3)
   }
  }
 }
 for(let k=0;k<230;k++){
  const x=hash(seed+k*2)%224,y=94+hash(seed+k)%35
  if(Math.abs(x-110)<29&&!old)continue
  const h=3+hash(k)%9
  ray(x,y,x+2,y-h,9+k%5);ray(x,y,x-3,y-3,13)
  if(k%7===0){oval(x+2,y-h,2,2,k%2?70:21);put(x+2,y-h,6)}
 }
 const bg=p.slice()
 return f=>{
  p.set(bg)
  for(let k=0;k<(patch?16:5);k++){
   const x=28+hash(k+seed)%43,y=108+hash(k)%15,t=x+3*Math.sin(f*.09+k)
   ray(x,y,t,y-22,13);ray(x,y-7,x+7,y-14,12)
   for(let j=0;j<5;j++)oval(t+(j%2?1:-1),y-23+j*2,1,2,20+j%3)
  }
  if(swarm)for(let k=0;k<Math.min(7,swarm.ids.length);k++){
   const t=f*.046+2*k,x=98+52*Math.cos(t),y=66+20*Math.sin(t*2)+k*3
   oval(x,y,5,3,0);oval(x+1,y,3,2,20);oval(x-1,y-3,3,1+f%2,30);put(x-4,y-1,7)
  }
  for(let k=0;k<12;k++)put((hash(k+seed)+Math.floor(f/3))%224,54+hash(k)%50+Math.sin(k+f*.08)*3,22)
  ctx.putImageData(img,0,0)
 }
}
function marks36(m,f){
 const xy=i=>[i%W*16+8,Math.floor(i/W)*16+10]
 for(const r of m.archive.ruins)if(!r.reused&&r.integrity){
  const [x,y]=xy(r.i)
  for(let k=0;k<6;k++){
   const u=x-7+5*(k%3),v=y-Math.floor(k/3)*4
   if(k===4||r.integrity<30&&k>2)continue
   span(u,v,5,88);span(u,v-1,4,90);span(u,v-2,4,92);span(u,v-3,3,12)
  }
 }
 for(const p of m.archive.seeds)if(!p.end){
  const [x,y]=xy(p.i)
  for(let j=-4;j<=4;j+=4){span(x+j,y,2,11);dot(x+j,y-1,14);span(x+j,y-2,2,22)}
 }
 for(const p of m.archive.wild)if(!p.end){
  const [x,y]=xy(p.i),u=Math.round(x+4*Math.cos(f*.13+p.id)),v=Math.round(y-5+3*Math.sin(f*.18))
  span(u-2,v,5,0);span(u,v,2,21);span(u-1,v-1-f%2,3,30)
 }
}

// Tavola interpretativa, con lacune riproducibili per esemplare.
function slab37(canvas,f,v,rock){
 const ctx=canvas.getContext('2d'),img=ctx.createImageData(176,112),b=new Uint32Array(img.data.buffer)
 const seed=f?.id||0,base=[16,16,40,0][rock],rand=i=>hash(i^seed)%100
 for(let y=0;y<112;y++)for(let x=0;x<176;x++){
  const i=y*176+x,z=y+.065*x+2*Math.sin(x/22+y/14),k=Math.floor(z/6)
  const stripe=rand(k)<36?1:0,grain=rand(i)
  b[i]=palette[base+Math.max(0,1+stripe+(grain<5?1:grain>91?-1:0)-(z%6<.8?1:0))]
 }
 function dot(x,y,c){x=Math.round(x);y=Math.round(y);if(x>=0&&x<176&&y>=0&&y<112)b[176*y+x]=palette[c]}
 for(let k=0;k<8;k++){
  let x=rand(k+12)*1.76,y=rand(k+53)
  for(let j=0;j<21;j++){dot(x,y,base);dot(x+1,y,base+2);x+=rand(j+k*31)%3-1;y++}
 }
 if(f){
  let part=0
  function bone(x,y,X,Y,r=1){
   if(rand(++part*587)>f.quality+8)return
   const n=Math.ceil(Math.hypot(X-x,Y-y))||1
   for(let p=0;p<3;p++)for(let j=0;j<=n;j++){
    const u=x+(X-x)*j/n,w=y+(Y-y)*j/n
    const a=r+(j===0||j===n?.6:0)
    for(let i=-3;i<=3;i++)for(let h=-3;h<=3;h++)if(i*i+h*h<=a*a)dot(u+i,w+h+1-p,[0,3,rand(j+part)>30?5:21][p])
   }
  }
  const hunter=!!m.book[f.id].k,d=hunter?9:0
  for(let i=0;i<17;i++){
   const x=52+i*4,y=43-9*Math.sin(i/6)
   bone(x,y,x+2,y,1.3);bone(x,y-2,x-1,y-6+i*.12,.65)
   if(i>=5&&i<=13){
    const l=15+8*Math.sin((i-5)/3)
    bone(x,y+3,x-5,y+l*.55,.8);bone(x-5,y+l*.55,x-3,y+l,.7);bone(x-3,y+l,x+2,y+l+3,.6)
   }
  }
  for(let i=0;i<(hunter?16:5);i++){
   const x=51-i*2.7,y=45+i*1.6+6*Math.sin(i*.32)
   bone(x,y,x-1,y+1,1-i*.035)
  }
  bone(44,40,60,46,2);bone(46,45,57,51);bone(57,51,60,46)
  for(const a of [-1,1]){
   const k=a*5
   bone(55,48,73+k,64,1.6);bone(73+k,64,40+k+d,79+k,1.3)
   bone(40+k+d,79+k,63+k,90+k)
   bone(101,39,110+k,53,1.6);bone(110+k,53,98+k,67);bone(98+k,67,108+k*2,83+k)
   for(let t=-1;t<=1;t++){bone(63+k,90+k,73+k,90+k+t*2,.55);bone(108+k*2,83+k,115+k*2,83+k+t*2,.55)}
  }
  bone(117,39,125,35,1.5)
  for(let y=-13;y<=13;y++)for(let x=-15;x<=24+d;x++){
   const r=(x/15)**2+(y/12)**2
   if((r<1||x>4&&x<22+d&&Math.abs(y-x*.2)<8-x*.16)&&rand((x+15)*127+y)>95-f.quality){
    const hole=(x-4)**2+(y+1)**2<21||(x-16-d)**2+(y-2)**2<5
    dot(136+x,34+y,hole?0:y>5?3:r>.8?20:rand(x+y*37)>70?6:5)
   }
  }
  bone(131,44,144,51,1.5);bone(144,51,156+d,48)
  for(let x=146;x<157+d;x+=3)bone(x,43,x,45+(hunter&&x>160?3:0),.55)
 }
 ctx.putImageData(img,0,0)
}

function tile38(f,i){
 const n=f.data.charCodeAt(i)-256
 return {type:n&7,plate:(n>>3)&7,z:(n>>6)*10}
}
function chart38(canvas,f,base,mode,point,vents){
 canvas.width=W;canvas.height=H
 const ctx=canvas.getContext('2d'),img=ctx.createImageData(W,H),pix=new Uint32Array(img.data.buffer)
 for(let i=0;i<N;i++){
  const {type:t,plate,z}=tile38(f,i),j=i%W?i-1:i,west=tile38(f,j),north=tile38(f,Math.max(0,i-W))
  const shade=clip(Math.round((west.z+north.z-z*2)/100),-2,2),grain=hash(i)%3-1
  let k=t===0?(west.type>=2||north.type>=2?28:25+(grain>0)):t===1?29:t===7?52:
   t===2?109:t===3?110:z>2100?91:t===4?10:t===5?19:z<200?14:84
  if(t>1)k=clip(k+shade+grain,(k>>3)*8,(k>>3)*8+7)
  if(mode===1)k=plate!==west.plate||plate!==north.plate?6:[40,72,16,112,64,80][plate]+(t<2?1:4+shade)
  if(mode===2){
   const dz=z-tile38(base,i).z
   k=Math.abs(dz)<10?t<2?24:89:(dz>0?48:24)+clip(2+Math.floor(Math.abs(dz)/80),2,7)
  }
  if(mode===3)k=t<2?25:t===2?30:t===3?7:89+shade
  pix[i]=palette[k]
 }
 function mark(x,y,k){if(x>=0&&y>=0&&x<W&&y<H)pix[Math.round(y)*W+Math.round(x)]=palette[k]}
 function line(x,y,a,b,k){
  const n=Math.ceil(Math.hypot(a-x,b-y))||1
  for(let j=0;j<=n;j++)mark(x+(a-x)*j/n,y+(b-y)*j/n,k)
 }
 if(mode===1)for(const {x,y,dx,dy} of f.plates){
  const a=x+dx*H*.079,b=y+dy*H*.079
  for(const off of [1,0]){
   line(x,y+off,a,b+off,off?0:7)
   for(const s of [-1,1])line(a,b+off,a-3*dx+s*dy*2,b-3*dy-s*dx*2+off,off?0:7)
  }
 }
 for(const v of vents)if(v.day<=f.day){
  const x=v.i%W,y=v.i/W|0
  for(let b=0;b<=4;b++)for(let a=-b;a<=b;a++)mark(x+a,y+b-3,b<2?54:a<0?50:0)
 }
 const x=point%W,y=point/W|0
 for(let r=3;r<=7;r++)for(const d of [-1,1]){
  mark(x+d*r,y+1,0);mark(x+1,y+d*r,0);mark(x+d*r,y,6);mark(x,y+d*r,6)
 }
 ctx.putImageData(img,0,0)
}
function section38(canvas,a,b,i){
 const ctx=canvas.getContext('2d'),row=Math.floor(i/W)*W
 ctx.fillStyle='#101e29';ctx.fillRect(0,0,270,76)
 for(let y=12;y<76;y+=15){ctx.fillStyle='#284042';ctx.fillRect(0,y,270,1)}
 for(const f of [b,a]){
  ctx.beginPath()
  for(let x=0;x<W;x++){
   const h=tile38(f,row+x).z,y=73-h/80
   if(f===b){ctx.fillStyle=h?'#205751':'#17618b';ctx.fillRect(x*270/W,y,Math.ceil(270/W),76-y)}
   ctx.lineTo(x*269/(W-1),y)
  }
  ctx.strokeStyle=f===a?'#ffcd70':'#5defdf';ctx.stroke()
 }
 ctx.fillStyle='#fff4ca';ctx.fillRect(i%W*269/(W-1),0,1,76)
}

// Tavola in 256 colori. Riquadri a destra sempre allo stadio adulto.
function botanical43(canvas,r,frame,field){
 const ctx=canvas.getContext('2d'),img=ctx.createImageData(224,160),p=new Uint32Array(img.data.buffer)
 const [habit,shape,hue,size]=Array.from(r.dna,Number),green=leaf43[shape],red=petals43[hue],wood=r.k>=4
 const wind=Math.sin(frame*.075+r.id)*1.7,pi=Math.PI
 let s=hash(r.id),random=()=>((s=Math.imul(s,1664525)+1013904223>>>0)/4294967296)
 function dot(x,y,c){x=Math.round(x);y=Math.round(y);if(x>=0&&x<224&&y>=0&&y<160)p[224*y+x]=palette[c]}
 function disc(x,y,w,c){for(let j=-w;j<=w;j++)for(let i=-w;i<=w;i++)if(i*i+j*j<=w*w+.5)dot(x+i,y+j,c)}
 function line(x,y,u,v,c,w=0){
  const n=Math.ceil(Math.hypot(u-x,v-y))||1
  for(let j=0;j<=n;j++)disc(x+(u-x)*j/n,y+(v-y)*j/n,w,c)
 }
 for(let j=0;j<p.length;j++)p[j]=palette[random()<.024?60:random()<.08?6:61]
 for(const x of [4,146,219])line(x,4,x,155,19)
 for(const y of [4,155])line(4,y,219,y,19)
 line(146,81,219,81,20)
 for(const x of [4,146,219])for(const y of [4,155]){disc(x,y,3,17);disc(x,y,1,22)}
 for(let j=0;j<21;j++)line(10,25+5*j,j%5?12:16,25+5*j,58)
 function blade(x,y,angle,len,w,flower=false){
  const a=Math.cos(angle),b=Math.sin(angle),g=flower?red:green
  function at(i,j,c){dot(x+i*a-j*b,y+i*b+j*a,c)}
  for(let i=0;i<len;i+=.55){
   const t=i/len,v=Math.sin(pi*t),lobe=shape===3?1-.22*Math.sin(32*t)**2:shape===2?.82+.18*Math.cos(23*t):1
   const radius=flower?w*Math.sqrt(v)*(.47+.73*t):w*v**[.95,.57,.72,.68][shape]*lobe
   for(let j=-radius;j<=radius;j+=.55){
    const vein=flower?Math.abs(j)<.7:Math.abs(j)<.72||Math.abs((i-Math.abs(j)*.8)%5)<.65
    at(i,j,g+(radius-Math.abs(j)<.8?1:vein?6:flower?2+Math.floor(t*3)+(j<0?1:0):j<0?4:2))
   }
  }
 }
 function flower(x,y,len){
  const n=5+size+habit
  for(let i=0;i<n;i++)blade(x,y,2*pi*i/n+.16,len,len*2.7/n,true)
  disc(x,y,Math.ceil(len*.29),40)
  for(let i=0;i<len*2;i++){
   const a=i*2.4,t=Math.sqrt(i/(len*2))*len*.24
   dot(x+t*Math.sin(a),y+t*Math.cos(a),[54,46,19,53][i%4])
  }
 }
 function fruit(x,y,q){
  line(x,y,x+q*.5,y-q*1.6,17,1)
  disc(x,y,q,red);disc(x,y-1,q-1,red+2);disc(x-1,y-2,Math.max(1,q-3),red+4)
  disc(x-q*.4,y-q*.5,Math.floor(q/4),red+7)
 }
 if(wood){blade(192,24,.34,21,6);fruit(174,49,13);fruit(195,56,10)}
 else flower(183,42,30)
 line(158,144,168,134,green+1,1);blade(166,136,-.83,54,9+shape*2)
 for(let j=-5;j<=5;j++){
  const u=76+j*6,v=135+random()*14
  line(76,121,u,v,17,Math.abs(j)<3?1:0);line(76,120,u,v-1,19)
  line(u,v,u+j*2,v+3,18);line(u-j*2,v-5,u+j,v-2,18)
 }
 const growth=field?Math.min(1,.21+r.age/(wood?110:18)):1,H=(82+size*5)*growth
 function stem(x,y,u,v,w){
  const g=wood?16:green
  line(x,y,u,v,g,w);line(x-1,y,u-1,v,g+2,Math.max(0,w-1));line(x-1,y,u-1,v,g+5)
 }
 if(wood){
  stem(76,122,76+wind,121-H,4)
  for(let j=0;j<13;j++){
   const t=j/13,d=j%2?1:-1,x=76+t*wind,y=120-H*(.25+.69*t)
   const u=x+d*(habit===0?37*(1-t):19+18*Math.sin(t*pi))*growth,v=y-(habit===0?-7:14)*growth
   stem(x,y,u,v,2)
   for(let k=0;k<8;k++){
    const a=u+(random()-.5)*23*growth,b=v-random()*13*growth
    line(u,v,a,b,17)
    for(let i=0;i<32;i++){
     const dx=random()*14-7,dy=random()*14-7
     if(dx*dx+dy*dy<49)disc(a+dx,b+dy,1,green+clip(Math.floor(3+random()*2-.23*(dx+dy)),0,7))
    }
    if(habit===2)blade(a,b,1.5,12+random()*13,2)
   }
   if((!field||r.fruit)&&j%3===0)fruit(u,v,3)
  }
 }else{
  const x=76+wind,y=121-H
  stem(76,121,x,y,2)
  for(let j=0;j<7+habit;j++){
   const d=j%2?-1:1,t=.07+j*.072,a=76+wind*t,b=121-H*t
   blade(a,b,d===1?-.56:pi+.62,(44-j*2)*growth,(7+shape)*growth)
  }
  for(let j=0;j<2+habit;j++){
   const d=j%2?-1:1,a=x+d*(28+j*3)*growth,b=y+(16+j*10)*growth
   stem(x,b+22*growth,a,b+7*growth,1);stem(a,b+7*growth,a,b,1)
   if(!field||r.bloom)flower(a,b,12-j)
   else blade(a,b,-1.47,10*growth,4)
  }
  if(!field||r.bloom)flower(x,y,19+size)
  else blade(x,y,-1.5,13*growth,5)
 }
 ctx.putImageData(img,0,0)
}

// Miniature del collegio, 52 × 54 pixel nella tavolozza del paesaggio.
function scholar46(cv,k){
 cv.width=52;cv.height=54
 const g=cv.getContext('2d'),im=g.createImageData(52,54),buf=new Uint32Array(im.data.buffer)
 const coat=[24,8,72,96,32][k],hair=[40,0,88,16,56][k]
 const face=[[41,42,43,44,45,46],[40,41,42,43,44,45],[57,58,59,60,61,62],[41,42,44,45,46,47],[41,42,43,44,45,46]][k]
 function p(x,y,c){if(x>=0&&x<52&&y>=0&&y<54)buf[y*52+x]=palette[c]}
 function rect(x,y,w,h,c){for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c)}
 function oval(x,y,w,h,c){for(let j=-h;j<=h;j++)for(let i=-w;i<=w;i++)if(i*i*h*h+j*j*w*w<=w*w*h*h)p(x+i,y+j,c)}
 function shade(x,y,w,h,a,b,c){oval(x,y,w,h,a);oval(x-1,y-1,w-1,h-1,b);oval(x-2,y-2,w-3,h-3,c)}
 rect(0,0,52,54,24)
 for(let y=1;y<53;y++)for(let x=1;x<51;x++)p(x,y,coat+1+(hash(x*2721+y+k)%6===1?1:0))
 oval(25,27,23,25,19);oval(25,27,22,24,coat+3);oval(25,27,20,22,coat+2)
 for(let j=0;j<14;j++){const h=hash(j*721+k);p(6+h%40,6+(h>>8&31),22)}
 const long=k===0||k===2
 if(long)shade(26,26,15,20,0,hair+1,hair+2)
 if(k===4)shade(37,13,7,8,1,58,60)
 shade(26,54,23,14,0,coat+2,coat+3)
 rect(21,32,11,12,face[1]);rect(22,35,7,9,face[2])
 for(let i=0;i<11;i++){
  rect(14+i,40+i,5,1,coat+5);rect(33-i,40+i,5,1,coat+1)
  rect(18+Math.floor(i*.7),40+i,Math.max(1,16-Math.floor(i*1.4)),1,i<3?59:61)
 }
 rect(24,44,4,9,coat+1);rect(25,45,2,7,coat+5);oval(26,44,3,2,18);p(25,43,6)
 const x=25+(k===1?1:0)
 for(const d of [-1,1]){oval(x+d*11,25,3,5,face[1]);oval(x+d*11,25,2,3,face[3])}
 oval(x,22,12,16,0);oval(x,23,11,15,face[1]);oval(x-1,24,10,13,face[3])
 oval(x-2,24,8,12,face[4]);oval(x+6,30,3,4,face[2])
 rect(x-9,24,18,3,face[3]);rect(x-1,24,2,5,face[4])
 rect(x-1,26,1,3,face[5]);rect(x-2,29,4,1,face[2])
 for(const d of [-1,1]){
  const u=x+d*5
  rect(u-3,20,6,2,hair+1);rect(u-2,23,5,2,61);rect(u-1,23,2,3,0);p(u-1,23,6)
  if([0,2,4].includes(k)){
   for(const z of [-1,1]){rect(u-3,24+z*3,7,1,1);rect(u+z*4,22,1,5,1)}
   rect(u-3,22,3,1,22);p(u-3,23,6)
  }
 }
 rect(x-3,32,7,1,41);rect(x-2,33,4,1,k===0?66:face[2]);p(x-4,31,42)
 if(k===1||k===3){
  for(let i=-9;i<=9;i++){
   const h=Math.floor(Math.abs(i)*.78)
   rect(x+i,35-h,1,5,hair+1);rect(x+i,35-h,1,hash(i)%4,hair+2)
  }
  rect(x-5,30,11,2,hair+1)
 }
 oval(x,13,13,9,hair+1);oval(x-1,11,11,6,hair+2)
 for(let i=0;i<20;i++){
  const u=i-10
  const y=13+Math.floor(Math.abs(u)*.6)-(k===0?Math.floor(u*.34):0)
  oval(x+u,y-2,2,2,hair+(hash(i*79+k)%3)+1)
 }
 if(k===1)for(let i=0;i<12;i++)oval(15+i*2,9+hash(i)%4,3,4,hash(i)%2)
 if(k===3){rect(14,7,24,8,18);rect(14,12,24,3,41);rect(8,15,36,2,16);rect(11,14,29,1,21)}
 if(k===0||k===4){oval(36,29,1,2,21);p(36,28,6)}
 for(const x of [0,51])rect(x,0,1,54,18)
 for(const y of [0,53])rect(0,y,52,1,18)
 for(const x of [2,49])for(const y of [2,51])p(x,y,5)
 g.putImageData(im,0,0)
}

// Museo. Tutti i tratti del salone e dei plastici sono indici della tavolozza VGA.
function pen47(cv,w,h){
 cv.width=w;cv.height=h
 const g=cv.getContext('2d'),im=g.createImageData(w,h),pixels=new Uint32Array(im.data.buffer)
 function dot(x,y,c){x=Math.round(x);y=Math.round(y);if(x>=0&&y>=0&&x<w&&y<h)pixels[y*w+x]=palette[c]}
 function rect(x,y,a,b,c){
  x=Math.round(x);y=Math.round(y)
  for(let j=Math.max(0,y);j<Math.min(h,y+b);j++)pixels.fill(palette[c],j*w+Math.max(0,x),j*w+Math.min(w,x+a))
 }
 function line(x,y,u,v,c){
  const n=Math.max(1,Math.ceil(Math.hypot(u-x,v-y)))
  for(let j=0;j<=n;j++)dot(x+(u-x)*j/n,y+(v-y)*j/n,c)
 }
 function oval(x,y,a,b,c){
  for(let j=-b;j<=b;j++){
   const k=Math.round(a*Math.sqrt(1-(j/b)**2))
   rect(x-k,y+j,2*k+1,1,c)
  }
 }
 return {dot,rect,line,oval,finish:()=>g.putImageData(im,0,0)}
}
function hall47(cv,room){
 const {rect:r,dot:p,line:l,oval:o,finish}=pen47(cv,480,246)
 const wall=[24,32,96,72][room],wood=40
 r(0,0,480,246,0)
 for(let y=0;y<177;y++)for(let x=0;x<480;x++){
  const t=hash(y*480+x)%100
  p(x,y,wall+1+(y<98?1:0)+(t<7?1:0)+(x%8===0?128:0))
 }
 for(let y=177;y<246;y++)for(let x=0;x<480;x++){
  const j=y-177,u=Math.floor((x-240)*110/(110+j)),v=Math.floor(350*Math.log(1+j/110))
  const a=(u+v+600)%32,b=(u-v+600)%32
  p(x,y,a<2||b<2?1:((a<16)===(b<16)?18:17)+(hash(x*719+y)%13===0?1:0))
 }
 // Tappeto annodato e bordi a losanghe.
 for(let y=196;y<235;y++)for(let x=0;x<480;x++){
  const d=Math.min(y-196,234-y),q=Math.abs(x%32-16)+Math.abs(y-215)
  p(x,y,d<1?0:d===2||d===6?20:d<7?(x%5===0?21:41):q===10||q===5?124:q<3?19:(x+y)%5?122:123)
 }
 function trim(x,y,w){
  ;[0,18,22,19,17,1,0].forEach((c,j)=>r(x,y+j,w,1,c))
 }
 trim(0,0,480);trim(0,16,480);trim(0,170,480)
 for(let x=0;x<480;x+=12){
  r(x,7,10,9,17);r(x+1,7,7,7,19);r(x+2,8,4,4,18);r(x+3,9,2,2,22)
 }
 function fern(x,y){
  o(x+1,y+1,14,3,0)
  for(let j=0;j<21;j++){
   const u=hash(x*129+j),dx=u%37-18,h=13+u%21
   for(let z=0;z<16;z++){
    const a=x+dx*z/16,b=y-12-h*z/16+Math.abs(dx)*z*z/325
    r(a-1,b,3,3,9);p(a,b,11+j%4)
   }
  }
  for(let j=0;j<13;j++){
   const w=9-(j>>2);r(x-w,y-13+j,2*w,1,41);r(x-w+1,y-13+j,w,1,43);p(x-3,y-13+j,45)
  }
  r(x-10,y-14,21,3,42);r(x-10,y-14,20,1,21)
 }
 for(const x of [104,240,376]){
  for(let j=0;j<6;j++){
   const a=63-j
   o(x,86,a,a,[0,18,20,17,0,1][j])
  }
  for(let i=-56;i<=56;i++){
   const top=86-Math.floor(Math.sqrt(56*56-i*i))
   for(let y=top;y<87;y++){
    let c=y<41?26:y<53?28:y<62?30:110
    if(y>59+6*Math.sin(i/9)+hash(i+x)%5)c=106
    if(y>68+4*Math.sin(i/5)+hash(i+1)%7)c=33
    if(i%18===0||y===55||y===76)c=1
    if(i%18===1||y===56)c=20
    p(i+x,y,c)
   }
  }
  for(let j=-2;j<=2;j++){
   const a=Math.PI*j/6
   l(x,85,x+56*Math.sin(a),85-56*Math.cos(a),1)
  }
  o(x,32,8,8,17);o(x,32,6,6,21);o(x,32,5,5,wall+1);r(x-1,29,3,7,21);r(x-3,31,7,3,22)
  r(x-59,65,119,84,0);r(x-57,66,114,80,19);r(x-56,67,112,78,22);r(x-55,68,110,76,17);r(x-54,69,108,74,0)
  for(const d of [-1,1])for(const y of [70,142])o(x+d*54,y,2,2,21)
  r(x-54,149,109,21,41)
  for(let j=-2;j<=2;j++){
   const a=x+j*21
   r(a-9,151,19,17,17);r(a-8,152,17,14,42);r(a-6,153,13,12,41)
   p(a,160,20);r(a-2,157,5,1,19)
  }
  trim(x-61,145,123);r(x-23,153,47,14,0);r(x-22,154,45,11,20);r(x-21,155,43,9,17)
  for(let i=-15;i<=15;i+=3)r(x+i,158,2,3,(i*7+x)%4?21:18)
  o(x,183,52,4,1)
  for(const d of [-1,1]){
   r(x+d*49-2,170,5,12,17);r(x+d*49,171,2,11,20)
   o(x+d*49,182,4,2,18)
  }
 }
 for(const x of [18,461]){
  o(x,99,21,24,17);o(x,99,18,21,0);r(x-17,98,35,80,0)
  for(let j=0;j<7;j++){r(x-16+j*5,100,4,74,41);r(x-16+j*5,100,1,74,42)}
  for(const y of [104,137,165])r(x-17,y,35,3,1)
  o(x,121,11,11,17);o(x,121,10,10,0)
  const d=x<100?-1:1
  for(let j=-5;j<=5;j++)r(x+d*(3-Math.abs(j))-1,121+j,3,1,5)
  r(x-6,185,13,1,18);fern(x,194)
 }
 for(const x of [40,172,308,440]){
  for(let i=-8;i<=8;i++)r(x+i,40,1,127,[1,2,3,19,21,3,2,3,20,3,2,19,3,2,17,1,0][8+i])
  for(const y of [27,35,158,166,174])trim(x-12,y,25)
  r(x-5,24,11,4,18)
  r(x-1,53,3,20,17);o(x,68,6,7,17)
  for(const d of [-1,1]){
   l(x,67,x+d*10,62,20);r(x+d*10-2,58,5,4,19);o(x+d*10,56,2,4,46);r(x+d*10,55,1,3,7)
  }
  o(x,69,3,4,45);p(x-1,67,6)
 }
 for(const x of [55,425])fern(x,185)
 finish()
}
function visitor47(cv,walk,face){
 const {rect,dot,line,finish}=pen47(cv,34,48)
 const r=(x,y,w,h,c)=>rect(face>0?x:34-x-w,y,w,h,c)
 const stride=Math.round(4*Math.sin(walk)),lift=Math.abs(stride)>2?1:0
 for(const d of [-1,1]){
  const x=14+d*3
  for(let j=0;j<12;j++)r(x+Math.round(stride*d*j/12),30+j-lift,5,3,d===1?26:24)
  r(x+stride*d,42-lift,8,3,0);r(x+stride*d+1,42-lift,6,1,18)
 }
 r(8,19-lift,16,16,0);r(9,20-lift,14,13,10);r(11,20-lift,9,12,12)
 r(5,20-lift,7,13,17);r(6,21-lift,5,7,19);r(6,22-lift,5,2,21)
 r(14,17-lift,9,6,42);r(13,20-lift,12,3,51);r(11,22-lift,5,3,52)
 r(11,8-lift,15,12,1);r(15,9-lift,11,10,44);r(17,11-lift,9,6,46)
 r(23,12-lift,2,3,0);r(25,15-lift,3,2,45);r(16,18-lift,7,2,43)
 r(9,4-lift,15,7,17);r(10,4-lift,14,5,21);r(11,3-lift,11,2,22);r(9,8-lift,16,2,42);r(5,10-lift,25,2,19)
 r(14-stride,24-lift,5,10,9);r(15-stride,24-lift,4,8,13);r(15-stride,32-lift,5,3,45)
 r(21-stride,30-lift,8,7,1);r(22-stride,31-lift,6,5,19);r(23-stride,31-lift,4,1,6)
 finish()
}
function landscape47(cv,scene,f){
 const {rect:r,dot:p,line:l,oval:o,finish}=pen47(cv,224,144)
 const {width,map,site,points,types}=scene
 for(let y=0;y<144;y++)r(0,y,224,1,y<10?25:y<19?26:y<30?27:y<45?28:y<56?30:24)
 o(169,22,11,11,22);o(169,22,9,9,6)
 for(let j=0;j<7;j++){
  const x=(j*67+Math.floor(f/9))%272-24,y=6+j%4*6
  o(x,y,14,1,110);o(x+3,y-1,7,2,111)
 }
 for(let x=0;x<224;x++){
  const y=31+Math.floor(5*Math.sin(x/11)+7*Math.cos(x/23))+hash(x)%3
  r(x,y,1,42,106);if(y<26)r(x,y,1,27-y,110)
  r(x,46+Math.floor(5*Math.sin(x/29))-hash(x)%6,1,48,33)
  r(x,57,1,87,24)
 }
 // Dieci file oblique. Una tessera per cella, senza interpolare la copertura.
 for(let z=0;z<=18;z++)for(let a=Math.max(0,z-9);a<=Math.min(z,9);a++){
  const b=z-a,i=site.key+a+b*width,x=112+10*(a-b),y=40+5*z-Math.min(18,Math.floor(tile38(map,i).z/135))
  const {type:t}=tile38(map,i),seed=hash(i),base=[25,27,107,108,9,18,11,41][t]
  for(let j=-5;j<=5;j++){
   const h=10-2*Math.abs(j)
   r(x-h,y+j+6,2*h+1,8,a>b?17:2)
   r(x-h,y+j+2,2*h+1,5,t<2?25:a>b?18:17)
  }
  for(let j=-5;j<=5;j++){
   const h=10-2*Math.abs(j)
   for(let u=-h;u<=h;u++){
    const grain=hash(seed+u+j*21)%12
    p(x+u,y+j,base+(grain<3?2:grain<9?1:0))
   }
  }
  if(t<2)r(x-4+Math.round(2*Math.sin(f*.14+i)),y,5,1,30)
  if(t===2||t===3){
   l(x-6,y,x,y-3,111);l(x,y-3,x+5,y,109)
   if(seed%5===0){o(x+1,y-1,4,2,90);o(x,y-2,3,1,93)}
  }
  if(t===6||t===5)for(let k=0;k<3;k++){
   const u=x-6+hash(i+k)%12,v=y-hash(i+k+71)%3
   l(u,v,u-1,v-2,t===6?10:17);p(u+1,v-1,t===6?15:23)
  }
  if(t===4){
   r(x-1,y-9,3,10,1);r(x,y-8,1,8,19)
   for(let j=0;j<6;j++){
    const u=x+hash(seed+j)%11-5,v=y-8-hash(seed+71+j)%9
    o(u,v,5,4,8);o(u-1,v-1,4,3,10+j%3);p(u-2,v-2,14)
   }
  }
  let off=-5
  for(const k of points[i]||[]){
   if(k[0]==='V'){
    if(types[k].wood){
     if(t!==4){r(x+off,y-5,1,6,1);o(x+off,y-5,3,3,10);o(x+off-1,y-6,2,2,13)}
     else p(x-2,y-9,petals43[types[k].hue]+5)
    }else{
     r(x+off,y-3,1,4,9);o(x+off,y-4,2,1,petals43[types[k].hue]+4);p(x+off,y-4,54)
    }
   }else{
    const v=y-2+(Math.sin(f*.15+i)>.75?1:0)
    const tone=types[k].hunter?51:21
    r(x+off-2,v,5,3,0);r(x+off-1,v-1,4,3,tone);r(x+off+2,v-3,3,3,types[k].hunter?53:6);p(x+off+4,v-2,0)
    if(types[k].hunter)l(x+off-2,v,x+off-6,v-2,52)
    else r(x+off+2,v-5,1,3,6)
   }
   off+=5
  }
 }
 finish()
}

// Lettere incise 3 × 5. Nessun colore intermedio dovuto all'antialiasing.
function plaque47(g,x,y,text){
 const glyphs={'0':'75557','1':'26227','2':'71747','3':'71717','4':'55711','5':'74717','6':'74757','7':'71122','8':'75757','9':'75717',R:'65755',V:'55552',S:'74717',F:'74644'}
 g.fillStyle='#473637'
 for(let i=0;i<text.length;i++)for(let row=0;row<5;row++)for(let j=0;j<3;j++)
  if(glyphs[text[i]][row]&(4>>j))g.fillRect(x-2*text.length+4*i+j,y+row,1,1)
}
