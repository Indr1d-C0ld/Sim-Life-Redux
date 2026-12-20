if(typeof module!='undefined')var {newWorld,advance,intervene}=require('./modello.js')
const trials={controllo:[],imbuto:['imbuto'],siccita:['rain',35],senza_volpi:['escludi'],caccia:['attack',60],senza_mutazioni:['mutation',0]}
function trial(base,name,verify){
 const [action,value]=trials[name],w=structuredClone(base)
 if(action)intervene(w,action,null,value)
 let avgH=0,avgF=0
 for(let d=0;d<120;d++){
  const r=advance(w)
  avgH+=r.hares;avgF+=r.foxes
  if(verify)verify(w,r,name)
 }
 return {seed:w.seed,map:w.map,trial:name,...w.history.at(-1),meanHares:avgH/120,meanFoxes:avgF/120}
}
function prepare(seed,map=0){
 const m=newWorld(seed,map)
 for(let d=0;d<30;d++)advance(m)
 return m
}
const mean=xs=>xs.reduce((a,b)=>a+b,0)/xs.length
function summarize(results,name){
 const controls=results.filter(r=>r.trial=='controllo'),rs=results.filter(r=>r.trial==name)
 let delta=rs.map((r,i)=>r.meanHares-controls[i].meanHares)
 return {trial:name,repliche:rs.length,lepriFinali:mean(rs.map(r=>r.hares)).toFixed(2),famiglieFinali:mean(rs.map(r=>r.families)).toFixed(2),effettiveFinali:mean(rs.map(r=>r.effective)).toFixed(2),lepriMedie:mean(rs.map(r=>r.meanHares)).toFixed(2),volpiMedie:mean(rs.map(r=>r.meanFoxes)).toFixed(2),deltaLepri:mean(delta).toFixed(2),sdDelta:Math.sqrt(delta.reduce((s,x)=>s+(x-mean(delta))**2,0)/(delta.length-1)).toFixed(2),zeroLepri:rs.filter(r=>!r.hares).length,zeroVolpi:rs.filter(r=>!r.foxes).length}
}
function csvText(rs){return [Object.keys(rs[0]).join(','),...rs.map(r=>Object.values(r).join(','))].join('\n')+'\n'}

if(typeof module!='undefined')module.exports={trials,trial,prepare,summarize,csvText}
