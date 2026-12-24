export function readNPC(data){
 const npc=typeof data==='string'?JSON.parse(data):data
 if(npc?.format!=='pokednd-npc-v1'||typeof npc.name!=='string'||npc.frameWidth!==32||npc.frameHeight!==32||!Array.isArray(npc.palette)||npc.palette.length>256||npc.palette[0]!==null||!npc.palette.slice(1).every(c=>typeof c==='string'&&/^#[a-f0-9]{6}$/i.test(c))||!Array.isArray(npc.frames)||npc.frames.length!==16||!npc.frames.every(a=>Array.isArray(a)&&a.length===1024&&a.every(i=>Number.isInteger(i)&&i>=0&&i<npc.palette.length)))throw Error('Invalid NPC sprite')
 return npc
}
export function drawNPC(ctx,npc,x,y,dir=0,pose=0,scale=1){
 const f=npc.frames[dir*4+pose]
 if(!f||!Number.isInteger(dir)||!Number.isInteger(pose)||pose<0||pose>3)throw Error('Invalid pose')
 ctx.save()
 for(let i=0;i<1024;i++)if(f[i]){ctx.fillStyle=npc.palette[f[i]];ctx.fillRect(x+(i%32)*scale,y+(i>>5)*scale,scale,scale)}
 ctx.restore()
}
export function connectWorkshop(iframe,save){
 const onMessage=e=>{if(e.origin===location.origin&&e.source===iframe.contentWindow&&e.data?.type==='pokednd:npc-saved')save(readNPC(e.data.npc))}
 window.addEventListener('message',onMessage)
 return ()=>window.removeEventListener('message',onMessage)
}
