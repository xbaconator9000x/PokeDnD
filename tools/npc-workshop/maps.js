const picker=$('maps'),canvas=$('scene'),face=$('facing')
let selected=null,background=null,ready=false
saved.world??={}
for(const name of [...Object.keys(MAPS),'Practice'])picker.append(new Option(name,name))
picker.value=Object.hasOwn(MAPS,saved.map)?saved.map:Object.hasOwn(MAPS,'Tavern')?'Tavern':'Practice'
const occupants=()=>saved.world[picker.value]??={}
const member=id=>saved.members.find(n=>n.id===id)
function selectNPC(id,key=null){
 placing=id;selected=key
 $('remove').disabled=!key
 if(key)face.selectedIndex=occupants()[key].dir
 $('status').textContent=id?member(id).s.name+(key?' · Tap a free tile to move or change facing above.':' · Tap a free tile to place.'):'Choose Place below or tap an NPC to edit.'
 scene()
}
function changeMap(){
 saved.map=picker.value
 ready=false;background=null;selectNPC(selected?null:placing)
 const src=MAPS[picker.value]
 if(!src){canvas.width=224;canvas.height=128;ready=true;scene();return}
 const img=new Image()
 img.onload=()=>{
  if(img!==background)return
  canvas.width=img.width;canvas.height=img.height
  ready=true;scene()
  canvas.parentElement.scrollTo(0,0)
 }
 background=img;img.src=src
}
picker.onchange=()=>{changeMap();writeStore()}
$('zoom').onchange=()=>scene()
function scene(clean=false){
 const ctx=canvas.getContext('2d')
 ctx.clearRect(0,0,canvas.width,canvas.height)
 if(!ready)return
 canvas.style.width=canvas.width*(+$('zoom').value||1)+'px'
 if(background)ctx.drawImage(background,0,0)
 else for(let i=0;i<112;i++){ctx.fillStyle=(i+(i/14|0))%2?'#b7d595':'#acce8a';ctx.fillRect(i%14*16,(i/14|0)*16,16,16)}
 for(const [key,p] of Object.entries(occupants()).sort((a,b)=>a[1].y-b[1].y)){
  const x=p.x*16,y=p.y*16
  const sprite=make('canvas');sprite.width=sprite.height=32
  blit(sprite,sheet(render(member(p.id).s).colors,p.dir,0))
  ctx.drawImage(sprite,x-8,y-16)
  if(!clean&&selected===key){ctx.strokeStyle='#ffdb57';ctx.strokeRect(x+.5,y+.5,15,15)}
 }
}
canvas.onclick=e=>{
 if(!ready)return
 let [u,v]=coords(e),x=u>>4,y=v>>4,key=x+','+y,m=occupants()
 if(m[key])return selectNPC(m[key].id,key)
 if(!placing&&m[x+','+(y+1)])return selectNPC(m[x+','+(y+1)].id,x+','+(y+1))
 if(placing&&y===0){$('status').textContent='Leave one tile above the feet for the head.';return}
 if(!placing||x<0||y<0||(x+1)*16>canvas.width||(y+1)*16>canvas.height)return
 if(selected)delete m[selected]
 m[key]={x,y,id:placing,dir:Math.max(0,face.selectedIndex)}
 selectNPC(null);persist()
}
function persist(){
 if(!writeStore())$('status').textContent='Storage full or unavailable. Save map JSON before closing.'
}
face.onchange=()=>{if(selected){occupants()[selected].dir=face.selectedIndex;scene();persist()}}
$('remove').onclick=()=>{if(selected)delete occupants()[selected];selectNPC(null);persist()}
$('cancel').onclick=()=>selectNPC(null)
function project(){
 const actors=Object.values(occupants())
 return {format:'pokednd-map-v1',map:picker.value,tile:16,actors,npcs:saved.members.filter(n=>actors.some(p=>p.id===n.id)).map(n=>({id:n.id,npc:record(n.s)}))}
}
$('project').onclick=()=>download(new Blob([JSON.stringify(project())],{type:'application/json'}),'-map.json')
$('openMap').onclick=()=>$('mapfile').click()
$('mapfile').onchange=async e=>{
 try{
  const f=e.target.files[0];if(!f)return
  if(f.size>32000000)throw Error()
  const data=JSON.parse(await f.text())
  if(data.format!=='pokednd-map-v1'||data.tile!==16||data.map!==picker.value||!ready)throw Error()
  const roster=structuredClone(saved.members),ids=new Map(),map={}
  for(const n of data.npcs){
   const s=parseRecipe(n.npc)
   if(ids.has(n.id)||!s.name.trim())throw Error()
   let existing=roster.find(r=>JSON.stringify(r.s)===JSON.stringify(s))
   if(!existing){
    let i=1,base=s.name.slice(0,40)
    while(roster.some(r=>r.s.name===s.name))s.name=base+' '+(++i)
    existing={s,id:Date.now()+'-'+roster.length};roster.push(existing)
   }
   ids.set(n.id,existing.id)
  }
  for(const {x,y,id,dir} of data.actors){
   const key=x+','+y
   if(!ids.has(id)||![x,y,dir].every(Number.isInteger)||x<0||y<0||dir<0||dir>3||(x+1)*16>canvas.width||(y+1)*16>canvas.height||map[key])throw Error()
   map[key]={x,y,id:ids.get(id),dir}
  }
  if(!confirm('Replace placements on '+picker.value+'?'))return
  saved.members=roster;saved.world[picker.value]=map;selectNPC(null);members();persist()
 }catch{$('status').textContent='Select the matching map and open a valid map JSON.'}finally{e.target.value=''}
}
$('picture').onclick=()=>{if(ready){scene(true);canvas.toBlob(b=>download(b,'-map.png'));scene()}}
function sceneHeader(){
 scene(true)
 const {width:w,height:h}=canvas,rgba=canvas.getContext('2d').getImageData(0,0,w,h).data
 scene()
 let rows=[]
 for(let y=0;y<h;y++){
  const row=[]
  for(let i=y*w*4;i<(y+1)*w*4;i+=4)row.push((rgba[i]>>3)|((rgba[i+1]>>3)<<5)|((rgba[i+2]>>3)<<10))
  rows.push(row.join(','))
 }
 const actors=Object.values(occupants()).map(p=>'{'+[p.x*16+8,p.y*16+8,'"'+member(p.id).s.name.toUpperCase().replace(/[^A-Z0-9 ]/g,' ').slice(0,44)+'"'].join(',')+'}')
 return '#define SCENE_W '+w+'\n#define SCENE_H '+h+'\nstatic const uint16_t pixels[SCENE_W*SCENE_H]={\n'+rows.join(',\n')+'};\nstatic const struct Actor actors[]={'+actors.concat('{0,0,0}').join(',')+'};\n'
}
$('game').onclick=()=>{if(ready)download(new Blob([sceneHeader()]),'-scene.h')}
changeMap()
