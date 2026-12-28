const fs=require('fs'),assert=require('assert'),old=fs.readFileSync('native/marches.bin'),b=Buffer.alloc(0x2000000,255),map=require('../town/map.json');old.copy(b);
let pos=0x1000000,p=x=>b.readUInt32LE(x)-0x8000000,ptr=(buf,o,v)=>buf.writeUInt32LE(v,o),u=(buf,o,v)=>buf.writeUInt16LE(v,o);
function put(d){pos=(pos+3)&~3;let a=pos;d.copy(b,a);pos+=d.length;assert(pos<=b.length);return a+0x8000000}
const header=(g,i)=>p(p(0x486578+4*g)+4*i),layout=(g,i)=>p(header(g,i)),all=[],lookup=fs.readdirSync('PokeDnD-Townsfolk-R5').filter(x=>/^\d\d-/.test(x));
function npc(id,x,y,move=7){let folder=lookup.find(v=>+v.slice(0,2)===id);assert(folder);return {id,folder,name:folder.slice(3).replaceAll('-',' '),x,y,move}}
const roles={27:"Welcome to the Round Chimney!",21:"Fancy a game of dice?",69:"The ale is good here.",13:"Welcome to Copperleaf Goods!",36:"I need leather for the road.",3:"Welcome to Lantern Rest.",10:"Rest easy, traveler.",24:"Welcome to Cinderwatch Guild.",5:"Magic requires discipline.",17:"The council meets upstairs.",23:"I mend clothes for the town.",8:"I look after the horses.",2:"Fresh bread this morning!",26:"The oven is still warm.",11:"A fine blade takes time.",12:"I work with leather.",56:"We tend the orchard together.",50:"Try the fresh apples.",22:"The river is calm today.",7:"I keep the boats ready.",15:"Herbs can mend many wounds.",49:"I prepare potions here.",51:"The rooms are quiet tonight.",64:"I am resting before my journey.",6:"The guild records are here.",19:"May your journey be safe.",18:"Keep your guard up.",14:"Practice before you travel.",58:"The trial maze is ahead.",67:"Stay to the marked paths."};
function textBytes(s){return Buffer.from([...s].map(c=>c===' '?0:c==='.'?0xad:c==='!'?0xab:c==='?'?0xac:c>='A'&&c<='Z'?0xbb+c.charCodeAt(0)-65:c>='a'&&c<='z'?0xd5+c.charCodeAt(0)-97:0).concat(255))}
function script(n){let t=put(textBytes(roles[n.id]||"Safe travels, adventurer.")),q=Buffer.alloc(9);q[0]=0x0f;q[1]=0;ptr(q,2,t);q[6]=0x09;q[7]=2;q[8]=2;return put(q)}
function events(g,i,people,warps){let h=header(g,i),e=Buffer.alloc(20),o=Buffer.alloc(24*people.length),w=Buffer.alloc(warps.length*8);for(let [j,n] of people.entries()){let k=j*24,idx=all.findIndex(a=>a.id===n.id);if(idx<0){idx=all.length;all.push(n)}o[k]=j+1;o[k+1]=7+idx;u(o,k+4,n.x);u(o,k+6,n.y);o[k+8]=n.elevation??3;o[k+9]=(n.move===7?8:n.move??8);o[k+10]=0x22;ptr(o,k+16,script(n))}
for(let [j,a] of warps.entries()){let k=j*8;u(w,k,a.x);u(w,k+2,a.y);w[k+4]=a.elevation??0;w[k+5]=a.index;w[k+6]=a.i;w[k+7]=a.g}
e[0]=people.length;e[1]=warps.length;if(o.length)ptr(e,4,put(o));if(w.length)ptr(e,8,put(w));ptr(b,h+4,put(e));ptr(b,h+8,put(Buffer.alloc(4)));ptr(b,h+12,0);b[h+0x16]=0;b[h+0x1a]=4}
function graphics(g,i,dir,m,borderCell=0){let l=layout(g,i),raw=fs.readFileSync(dir+'/tiles.bin'),tiles=Buffer.alloc(1024*32);raw.copy(tiles);let pal=put(fs.readFileSync(dir+'/pal.bin')),meta=put(fs.readFileSync(dir+'/metas.bin')),attr=put(fs.readFileSync(dir+'/attr.bin'));function ts(secondary){let x=Buffer.alloc(24);x[1]=secondary;ptr(x,4,put(tiles.subarray(secondary?512*32:0,secondary?1024*32:512*32)));ptr(x,8,pal);ptr(x,12,meta);ptr(x,16,attr);return put(x)}let a=ts(0),s=ts(1),border=Buffer.alloc(8),cell=fs.readFileSync(dir+'/cells.bin');for(let i=0;i<4;i++)u(border,i*2,(g===0?(cell.readUInt16LE(2*borderCell)&1023):511)|0x3c00);ptr(b,l,m.width);ptr(b,l+4,m.height);ptr(b,l+8,put(border));ptr(b,l+12,put(cell));ptr(b,l+16,a);ptr(b,l+20,s)}
const specs=[
{key:'Tavern',g:1,i:4,exit:[6,12],second:[7,12],people:[npc(27,5,3),npc(21,6,5,2),npc(4,8,9,2),npc(69,8,4)]},
{key:'Shop',g:2,i:4,exit:[3,7],second:[4,7],people:[npc(13,1,3),npc(36,4,3,2)]},
{key:'Inn',g:2,i:2,exit:[7,8],second:[6,8],people:[npc(3,7,2),npc(10,10,5,2)],extra:[{x:1,y:6,elevation:4,g:2,i:3,index:0}]},
{key:'Guild',g:8,i:1,exit:[4,7],people:[npc(24,4,3),npc(5,2,4),npc(17,6,4)],m:require('./rooms/GuildEntrance/map.json'),extra:[{x:1,y:1,g:3,i:0,index:0},{x:7,y:1,g:4,i:0,index:0}]},
...['Westgate','Hearth','Smith','Orchard','Ferryman','Herbalist'].map((key,j)=>{let m=require('./rooms/'+key+'/map.json');return {key,g:j<4?1:2,i:j<4?j:j-4,exit:[6,8],people:m.people.map(a=>npc(...a)),m}})
];
graphics(0,0,'native',map,2*map.width+13);
let outside=map.actors.filter(n=>![11,13,3,22,24,15,7,23,2,5].includes(n.id)).map(n=>({...n,move:2}));outside=outside.map(n=>n.id===10?npc(10,21,25,2):n.id===4?npc(52,n.x,n.y,2):n.id===12?npc(60,n.x,n.y,2):n);outside.push(npc(28,18,24,2),npc(44,39,16,2),npc(66,27,9,2),npc(62,6,25,2),npc(57,6,9,2));events(0,0,outside,map.warps.map((w,j)=>({...w,g:specs[j].g,i:specs[j].i,index:0})));
for(let [j,s] of specs.entries()){if(s.m)graphics(s.g,s.i,'native/rooms/'+(s.key==='Guild'?'GuildEntrance':s.key),s.m,0);let warps=[{x:s.exit[0],y:s.exit[1],g:0,i:0,index:j}];if(s.second)warps.push({...warps[0],x:s.second[0],y:s.second[1]});if(s.extra)warps.push(...s.extra);events(s.g,s.i,s.people,warps)}
// Preserve the inn stairs, remove old multiplayer room warp events. 
events(2,3,[npc(51,4,5,2),npc(64,11,5,2)],[{x:1,y:6,elevation:4,g:2,i:2,index:2}]);
const subrooms=[
{key:'Council',g:3,i:0,back:[8,1,1]},
{key:'Training',g:4,i:0,back:[8,1,2],extra:[{x:1,y:1,g:3,i:5,index:0},{x:7,y:1,g:11,i:3,index:0}]},
{key:'TrainingGreen',g:3,i:5,back:[4,0,1]},
{key:'Stone',g:11,i:3,back:[4,0,2]}];
for(let s of subrooms){let m=require('./rooms/'+s.key+'/map.json'),w=m.warps[0];graphics(s.g,s.i,'native/rooms/'+s.key,m,0);events(s.g,s.i,m.people.map(a=>npc(...a)),[{x:w.x,y:w.y,g:s.back[0],i:s.back[1],index:s.back[2]},...(s.extra||[])])}
require('./npcs.cjs')(b,put,all);
fs.writeFileSync('native/game.gba',b);fs.copyFileSync('native/Cinderford-R2.sav','native/town.sav');fs.writeFileSync('native/connections.json',JSON.stringify({townWarp:map.warps,specs,subrooms,outside,loft:{g:2,i:3,people:[51,64],return:2},npcCount:all.length},null,2));console.log('wrote',all.length,'NPC looks',pos.toString(16));
