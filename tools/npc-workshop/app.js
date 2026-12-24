const $=id=>document.getElementById(id),make=t=>document.createElement(t)
let role='head',dir=0,turn=false,pose=3,brush=0,ink='',R,historyStack=[],tick=0,timer,placing=null,storeKey='pokednd.npcs.v1',saved={members:[],tiles:{}}
try{saved=JSON.parse(localStorage.getItem(storeKey))||saved}catch{}
function msg(t){$('toast').textContent=t;$('toast').hidden=false;clearTimeout(timer);timer=setTimeout(()=>$('toast').hidden=true,3400)}
function remember(){historyStack.push(structuredClone(S));if(historyStack.length>40)historyStack.shift()}
function mutate(fn,list=false){remember();fn();refresh(list)}
function writeStore(){
 try{localStorage.setItem(storeKey,JSON.stringify(saved));return true}catch{msg('Storage unavailable. Export your NPC as JSON before closing.');return false}
}
function blit(c,a,x=0,y=0){let ctx=c.getContext('2d');ctx.clearRect(x,y,32,32);for(let j=0;j<1024;j++)if(a[j]){ctx.fillStyle=a[j];ctx.fillRect(x+j%32,y+(j>>5),1,1)}}
function active(id,n){Array.from($(id).children).forEach((b,i)=>{b.classList.toggle('active',i===n);b.setAttribute('aria-pressed',String(i===n))})}
function tabs(id,fn){Array.from($(id).children).forEach((b,i)=>b.onclick=()=>{active(id,i);fn(i);draw()})}
function now(){let d=turn?Math.floor(tick/8)%4:dir,a=pose===3?[0,1,0,2][tick%4]:pose;return [d,a,order[d][a]]}
function draw(){
 let [d,a]=now();blit($('hero'),sheet(R.colors,d,a));$('badge').textContent=directions[d]
 for(let j=0;j<4;j++)blit($('strip'),sheet(R.colors,j,a),32*j)
 active('dirs',turn?4:dir);active('poses',pose);active('brush',brush)
}
function options(){return Object.values(bank).filter(a=>(!a.only||a.only===(role==='both'?'body':role))&&(!$('source').value||a.game===$('source').value)&&($('special').checked||!a.extra)&&[a.name,a.key,titles[a.game]].join(' ').toLowerCase().includes($('search').value.trim().toLowerCase()))}
function thumb(a){
 let c=make('canvas');c.width=c.height=32
 let s={...initial(),pants:a.only==='body'?a.key.slice(2):'survivalist'},part=role==='both'?'body':role
 if(a.only==='head')s.head=a.key
 if(a.only==='body')s.body=a.key
 let pixels
 if(a.game==='SH'){let p=palettes(s);pixels=compose(s,0).map(k=>p[k])}
 else pixels=Array.from(frame(a,0),v=>v?a.pa[v]:null)
 if(role!=='both')pixels=pixels.map((v,i)=>((i>>5)<=a.cut)===(role==='head')?v:null)
 blit(c,pixels);return c
}
function choose(a){mutate(()=>{
 if(role!=='body')S.head=a.only==='body'?'h/bald':a.key
 if(role!=='head'){S.body=a.key;if(a.only)S.pants=a.key.slice(2)}
 S.fix={};S.x=S.y=S.hc=S.bc=0
 for(let k in S.dye)if(role==='both'||(role==='head'?['head','hair']:['body','pants','shirt','coat']).includes(k.split(':')[0]))delete S.dye[k]
 },true)}
function populate(){
 let a=options(),list=$('list'),was=list.scrollTop;list.replaceChildren();$('count').textContent=a.length+' options'
 for(let item of a){let b=make('button');b.className='card'+(item.key===S[role==='head'?'head':'body']?' chosen':'');b.title=titles[item.game]+' · '+item.key+(item.still?' · stationary':'')
 b.append(thumb(item),document.createTextNode(item.name));b.onclick=()=>choose(item);list.append(b)}
 if(!a.length)list.textContent='No matches. Try a different source or search.';list.scrollTop=was
}
function selectInk(k){
 if(!k||!R.p[k])return
 ink=k;$('colour').value=$('hex').value=R.p[k]
 for(let b of $('inks').querySelectorAll('button'))b.classList.toggle('sel',b.dataset.key===ink)
}
function swatches(){
 let box=$('inks');box.replaceChildren();let prev=''
 for(let k in R.p){if(!R.used.has(k))continue
 let [cat,slot]=k.split(':')
 if(cat!==prev){let l=make('div');l.className='swset';l.textContent=pretty(cat);box.append(l);prev=cat}
 let b=make('button');b.className='sw';b.style.background=R.p[k];b.dataset.key=k;b.title=pretty(cat)+' '+slot+' '+R.p[k];b.setAttribute('aria-label',b.title);b.onclick=()=>selectInk(k);box.append(b)}
 selectInk(R.used.has(ink)?ink:[...R.used][0])
}
function refresh(list=false){
 R=render(S);$('name').value=S.name;$('undo').disabled=!historyStack.length
 $('trousers').hidden=bank[S.body].game!=='SH';$('pants').value=S.pants
 for(let k of ['fit','step'])$(k).checked=S[k]
 for(let k of ['x','y','hc','bc']){$(k).value=S[k];$(k+'Val').textContent=S[k]}
 $('headName').textContent='Head · '+bank[S.head].name;$('bodyName').textContent='Body · '+bank[S.body].name
 $('notice').textContent=bank[S.body].still?(S.step?'Stationary source · simulated steps':'Stationary source · no native steps'):bank[S.body].extra||bank[S.head].extra?'Special pose · check all directions before saving.':''
 swatches();draw();if(list)populate()
}
tabs('parts',n=>{role=['head','body','both'][n];populate()})
tabs('dirs',n=>{turn=n===4;if(!turn)dir=n;else brush=0})
tabs('poses',n=>{pose=n;if(n===3)brush=0})
tabs('brush',n=>{let [d,a]=now();brush=n;if(n){turn=false;dir=d;pose=a}})
for(let k of ['source','special','search'])$(k).oninput=populate
$('random').onclick=()=>{let a=options();if(a.length)choose(a[Math.floor(Math.random()*a.length)])}
for(let c of choices('bottom'))$('pants').append(new Option(pretty(c),c))
$('pants').onchange=e=>mutate(()=>{S.pants=e.target.value;S.fix={}})
$('name').oninput=e=>S.name=e.target.value
$('undo').onclick=()=>{if(historyStack.length){S=historyStack.pop();refresh(true)}}
$('reset').onclick=()=>mutate(()=>S=initial(),true)
for(let [k,label] of Object.entries({x:'Head left / right',y:'Head up / down',hc:'Head cut',bc:'Body cut'})){
 let l=make('label');l.innerHTML=label+' <b id="'+k+'Val"></b><input type="range" id="'+k+'" min="-4" max="4" step="1">';$('sliders').append(l);$(k).oninput=e=>mutate(()=>S[k]=Number(e.target.value))
}
for(let k of ['fit','step'])$(k).onchange=e=>mutate(()=>S[k]=e.target.checked)
$('zero').onclick=()=>mutate(()=>{S.x=S.y=S.hc=S.bc=0;S.fit=true})
$('clear').onclick=()=>mutate(()=>S.dye={})
$('restore').onclick=()=>mutate(()=>delete S.dye[ink])
$('clean').onclick=()=>mutate(()=>delete S.fix[now()[2]])
$('hex').onchange=$('colour').onchange=e=>{let c=e.target.value.trim();if(/^#[a-f0-9]{6}$/i.test(c))mutate(()=>S.dye[ink]=c);else selectInk(ink)}
function coords(e){let b=e.currentTarget.getBoundingClientRect();return [Math.floor((e.clientX-b.left)*e.currentTarget.width/b.width),Math.floor((e.clientY-b.top)*e.currentTarget.height/b.height)]}
$('hero').onpointerdown=e=>{let [x,y]=coords(e),[d,a,i]=now(),j=y*32+(d===3?31-x:x)
 if(!brush)selectInk(R.grids[i][j]);else mutate(()=>{(S.fix[i]??={})[j]=brush===1?ink:null})}
$('strip').onclick=e=>{dir=coords(e)[0]>>5;turn=false;draw()}
function output(s,layout){
 let {colors}=render(s),c=make('canvas')
 if(layout==='r5'){c.width=c.height=128;for(let i=0;i<16;i++)blit(c,sheet(colors,i>>2,i%4),i%4*32,(i>>2)*32)}
 else{let w=layout==='gba'?16:32;c.width=w*9;c.height=32
 colors.forEach((f,i)=>{let ctx=c.getContext('2d');f.forEach((v,j)=>{if(!v)return;let x=j%32-(32-w)/2;if(x<0||x>=w)throw Error('This sprite is wider than 16 px. Use Walk strip to keep the full image.');ctx.fillStyle=v;ctx.fillRect(i*w+x,j>>5,1,1)})})}
 return c
}
function download(blob,ext){let a=make('a');a.href=URL.createObjectURL(blob);a.download=(S.name.trim().replace(/[^a-z0-9_-]+/gi,'-')||'NPC')+ext;document.body.append(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(a.href),60000)}
$('layout').onchange=()=>{$('hint').textContent=$('layout').value==='r5'?'Rows face south, north, west and east. Columns show idle, two steps and a simple attack lunge.':'Nine frames · south, north, west, then two steps per direction. East mirrors west.'}
$('layout').onchange()
$('png').onclick=()=>{try{let k=$('layout').value;output(S,k).toBlob(b=>download(b,'-'+k+'.png'),'image/png')}catch(e){msg(e.message)}}
$('json').onclick=()=>download(new Blob([JSON.stringify(record(S))],{type:'application/json'}),'.json')
$('open').onclick=()=>$('file').click()
$('file').onchange=async e=>{try{
 let f=e.target.files[0];if(!f)return;if(f.size>2000000)throw Error()
 let next=parseRecipe(JSON.parse(await f.text()))
 mutate(()=>S=next,true);msg('NPC loaded')
 }catch{msg('Choose a valid NPC JSON from this workshop.')}finally{e.target.value=''}}
function parseRecipe(r){
 let a=r.recipe
 if(r.format!=='pokednd-npc-v1'||!Object.hasOwn(bank,a.head)||!Object.hasOwn(bank,a.body)||bank[a.head].only==='body'||bank[a.body].only==='head'||!choices('bottom').includes(a.pants)||typeof a.name!=='string'||a.name.length>48)throw Error()
 let next=initial();for(let k of ['name','head','body','pants','step','fit','x','y','hc','bc']){if(typeof a[k]!==typeof next[k]||typeof a[k]==='number'&&(!Number.isInteger(a[k])||Math.abs(a[k])>4))throw Error();next[k]=a[k]}
 let p=palettes(next)
 for(let [k,v] of Object.entries(a.dye)){if(Object.hasOwn(p,k)&&/^#[a-f0-9]{6}$/i.test(v))next.dye[k]=v}
 for(let [i,row] of Object.entries(a.fix)){if(!/^[0-8]$/.test(i))throw Error();next.fix[i]={};for(let [j,v] of Object.entries(row)){if(!/^\d{1,4}$/.test(j)||+j>1023||v!==null&&!Object.hasOwn(p,v))throw Error();next.fix[i][j]=v}}
return next
}
// MAP EDITOR
function members(){
 let l=$('members');l.replaceChildren()
 if(!saved.members.length)l.textContent='Save your first NPC to place them on this map.'
 for(let n of saved.members){
 let d=make('div'),c=make('canvas'),label=make('b');d.className='row saved';c.width=c.height=32;blit(c,render(n.s).colors[0]);label.className='grow';label.textContent=n.s.name;d.append(c,label)
 for(let action of ['Edit','Place','Delete']){let b=make('button');b.textContent=action;d.append(b);b.onclick=()=>{
 if(action==='Edit'){mutate(()=>S=structuredClone(n.s),true);$('library').close()}
 if(action==='Place'){selectNPC(n.id);$('maps').scrollIntoView({block:'nearest'})}
 if(action==='Delete'&&confirm('Delete '+n.s.name+' from the roster?')){saved.members=saved.members.filter(m=>m.id!==n.id);for(let m of Object.values(saved.world))for(let k in m)if(m[k].id===n.id)delete m[k];selectNPC(null);writeStore();members()}
 }}l.append(d)}
 scene()
}
$('save').onclick=()=>{
 if(!S.name.trim())return msg('Name your NPC first.')
 let old=saved.members.find(n=>n.s.name===S.name)
 if(old&&!confirm('Update '+S.name+' in this roster?'))return
 let n={id:old?.id||String(Date.now()),s:structuredClone(S)}
 if(old)Object.assign(old,n);else saved.members.push(n)
 if(writeStore())msg('Saved '+S.name+' to Maps & NPCs')
 members();$('library').showModal();selectNPC(n.id)
 let npc=record(S);window.dispatchEvent(new CustomEvent('pokednd:npc-saved',{detail:npc}));if(parent!==window&&location.origin!=='null')parent.postMessage({type:'pokednd:npc-saved',npc},location.origin)
}
$('roster').onclick=()=>{selectNPC(null);members();$('library').showModal()}
$('close').onclick=()=>$('library').close()
refresh(true);setInterval(()=>{if(!$('library').open&&(turn||pose===3)){tick++;draw()}},155)
$('native').onclick=()=>download(new Blob([nativeHeader(S)],{type:'text/plain'}),'.h')
