const {out:bank,layers}=LIB, titles={FR:'FireRed',EM:'Emerald',HS:'Heart & Soul',SH:'Shattered'}
const pretty=x=>x.replaceAll('_',' ').replace(/\b\w/g,c=>c.toUpperCase())
const choices=k=>Object.keys(layers).filter(x=>x.startsWith(k+'/')).map(x=>x.split('/')[1])
for(let h of choices('hair'))bank['h/'+h]={key:'h/'+h,game:'SH',name:pretty(h),cut:22,only:'head'}
for(let c of choices('bottom'))bank['b/'+c]={key:'b/'+c,game:'SH',name:pretty(c),cut:22,only:'body'}
const directions=['South','North','West','East'],order=[[0,3,4],[1,5,6],[2,7,8],[2,7,8]]
const initial=()=>({head:'h/tousled',body:'b/survivalist',pants:'survivalist',name:'Rowan',dye:{},x:0,y:0,hc:0,bc:0,fit:true,step:true,fix:{}})
let S=initial()
function frame(a,i){
 if(!a.cache)a.cache=a.frames.map(x=>Uint8Array.from(atob(x),c=>c.charCodeAt(0)))
 return a.cache[i]||a.cache[i<3?i:(i-3)>>1]||a.cache[0]
}
function parts(a,role,s){
 if(a.game!='SH')return [[role,a]]
 return role=='head'?[['skin',layers.base],['hair',layers['hair/'+a.key.slice(2)]]]:[['coat',layers['top_rear/'+a.key.slice(2)]],['skin',layers.base],['pants',layers['bottom/'+s.pants]],['shirt',layers['top_front/'+a.key.slice(2)]]]
}
function layer(a,i,role,s){
 let grid=Array(1024).fill(null),list=parts(a,role,s)
 for(let [key,b] of list){
 let f=frame(b,i)
 for(let j=0;j<1024;j++)if(f[j])grid[j]=key+':'+f[j]
 }
 return grid
}
function palettes(s){
 let o={}
 for(let role of ['head','body'])for(let [k,b] of parts(bank[s[role]],role,s))b.pa.forEach((c,i)=>{if(i)o[k+':'+i]=s.dye[k+':'+i]||c})
 return o
}
function spriteTop(g){return Math.floor(g.findIndex(Boolean)/32)}
function neck(a,g,i,role,s){
 let shift=a.game==='SH'?+(i>=3):Math.max(-2,Math.min(2,spriteTop(g)-spriteTop(layer(a,0,role,s))))
 return Math.min(29,Math.max(14,a.cut+shift+(role==='head'?s.hc:s.bc)))
}
function compose(s,i){
 let h=bank[s.head],b=bank[s.body],H=layer(h,i,'head',s),B=layer(b,i,'body',s),u=neck(h,H,i,'head',s),v=neck(b,B,i,'body',s),g=B.slice(),same=h===b||h.game==='SH'&&b.game==='SH'
 let fallback=b.still&&s.step&&i>=3
 if(fallback){
 let d=(i-3)>>1,leg=i%2,src=layer(b,d,'body',s),end=Math.floor((1023-src.slice().reverse().findIndex(Boolean))/32)
 B=Array(1024).fill(null)
 src.forEach((c,j)=>{if(!c)return;let x=j%32,y=j>>5,foot=y>=end-2,forward=(x<16)==!!leg
 let dx=foot&&d===2?(x<16?-1:1):0,dy=foot?(forward?0:-1):y<end-4?1:0
 if(x+dx>=0&&x+dx<32&&y+dy<32)B[j+32*dy+dx]=c})
 v=Math.min(29,v+1)
 }
 let dy=v-u+s.y,dx=s.x
 if(s.fit&&!same){
 let mid=(a,y)=>{let l=32,r=0;for(let x=10;x<=21;x++)if(a[32*y+x]){l=Math.min(l,x);r=x}return r?Math.round((l+r)/2):16}
 dx+=Math.max(-2,Math.min(2,mid(B,v+1)-mid(H,u-1)))
 }
 g.fill(null)
 for(let j=0;j<1024;j++)if(B[j]&&((j>>5)>v||(!same&&(j>>5)===v&&Math.abs(j%32-15.5)>4.5&&B[j+32])))g[j]=B[j]
 if(s.fit&&(!same||s.x||s.y||s.bc||s.hc)){
 let line=H.slice(u*32,u*32+32),edge=line.findIndex(Boolean),right=line.findLastIndex(Boolean)
 for(let x=12;x<=19;x++){
 let hx=x-dx;if(hx<edge||hx>right)continue
 let k=(v+1)*32+x,c=g[k]||g[k+32]||g[k+64]
 if(!c)continue
 for(let y=Math.max(0,v+1+Math.min(0,s.y));y<=v+1;y++)if(!g[y*32+x])g[y*32+x]=c
 }
 }
 H.forEach((c,j)=>{if(!c)return;let x=j%32+dx,y=(j>>5)+dy
 if(!same&&(j>>5)==u&&Math.abs(j%32-15.5)>4.5&&!H[j-32])return; if(((j>>5)<=u||c.startsWith('hair:'))&&x>=0&&x<32&&y>=0&&y<32)g[y*32+x]=c})
 if(b.game==='SH'){
 let t=frame(layers['top_front/'+b.key.slice(2)],i),bot=frame(layers['bottom/'+s.pants],i)
 for(let j=0;j<1024;j++)if(t[j]&&(j>>5)>=v-1&&!g[j]?.startsWith('hair:'))g[j]='shirt:'+t[j]
 }
 for(let [key,val] of Object.entries(s.fix[i]||{}))g[+key]=val
 return g
}
function render(s){
 let p=palettes(s),grids=Array.from({length:9},(_,i)=>compose(s,i)),used=new Set(grids.flat().filter(Boolean))
 return {p,grids,used,colors:grids.map(g=>g.map(k=>p[k]||null))}
}
function sheet(colors,d,a){
 let f=colors[order[d][a===3?0:a]],out=Array(1024).fill(null)
 for(let j=0;j<1024;j++)if(f[j]){
 let x=d===3?31-j%32:j%32,y=j>>5
 if(a===3&&y<27){x+=[0,0,-2,2][d];y+=[1,-1,0,0][d]}
 if(x>=0&&x<32&&y>=0&&y<32)out[y*32+x]=f[j]
 }return out
}
function record(s){
 let {colors}=render(s),palette=[null,...new Set(colors.flat().filter(Boolean))]
 return {format:'pokednd-npc-v1',name:s.name,frameWidth:32,frameHeight:32,directions,poses:['idle','step_a','step_b','attack'],palette,frames:Array.from({length:16},(_,i)=>sheet(colors,i>>2,i%4).map(v=>palette.indexOf(v))),recipe:structuredClone(s)}
}
function nativeHeader(s){
 const r=record(s),slug='npc_'+s.name.toLowerCase().replace(/[^a-z0-9]+/g,'_').slice(0,34)
 const colors=r.palette.map(h=>h?[1,3,5].reduce((n,k,i)=>n|((parseInt(h.slice(k,k+2),16)>>3)<<(5*i)),0):0)
 let lines=['/* PokéDnD • '+slug+' • 32x32 • south, north, west, east • idle, A, B, attack */','#ifndef '+slug.toUpperCase()+'_H','#define '+slug.toUpperCase()+'_H','#include "pokednd_npc.h"','static const PdnNpcSprite '+slug+' = {','  .colors = {'+colors.join(',')+'},','  .frame = {']
 for(const f of r.frames){lines.push('    {');for(let y=0;y<32;y++)lines.push('      '+f.slice(y*32,y*32+32).join(',')+',');lines.push('    },')}
 return lines.concat(['  }','};','#endif','']).join('\n')
}
