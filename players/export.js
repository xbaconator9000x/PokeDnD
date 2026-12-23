function files(o){
let pal=palette(o),f={},table=new Uint8Array(32)
pal.forEach(([r,g,b],i)=>{let n=r+32*g+1024*b;table[i*2]=n;table[i*2+1]=n>>8})
f['player.gbapal']=table
f['player.json']=new TextEncoder().encode(JSON.stringify(o,null,2))
let sheet=Array(128*128).fill(0)
function frame(name,A,N){
let b=[];for(let y=0;y<N;y+=8)for(let x=0;x<N;x+=8)for(let v=0;v<8;v++)for(let u=0;u<8;u+=2){let i=(y+v)*N+x+u;b.push(A[i]+16*A[i+1])}
f[name+'.4bpp']=new Uint8Array(b);f[name+'.png']=png(A,N,pal)}
frame('front',render(o),64)
let walk=[]
for(let [j,d] of ['south','north','west','east'].entries()){
for(let [k,n] of ['idle','step_a','step_b','attack'].entries()){
let a=render(o,d,k);frame(d+'/'+n,a,32)
a.forEach((c,i)=>sheet[(j*32+(i>>5))*128+k*32+i%32]=c)}}
for(let path of ['south/idle','north/idle','west/idle','south/step_a','south/step_b','north/step_a','north/step_b','west/step_a','west/step_b'])walk.push(...f[path+'.4bpp'])
f['walk.4bpp']=new Uint8Array(walk)
f['sheet.png']=png(sheet,128,pal)
return f}
function crc(b){let c=-1;for(let x of b){c^=x;for(let t=0;t<8;t++)c=(c>>>1)^((c&1)?0xedb88320:0)}return(c^-1)>>>0}
const le=x=>[x&255,x>>>8&255],long=x=>[...le(x),...le(x>>>16)],be=x=>long(x).reverse(),ascii=s=>Array.from(new TextEncoder().encode(s))
function png(a,n,pal){
let chunk=(s,d)=>[...be(d.length),...ascii(s),...d,...be(crc([...ascii(s),...d]))],raw=[]
for(let y=0;y<n;y++){raw.push(0);for(let x=0;x<n;x+=2)raw.push(a[y*n+x]*16+a[y*n+x+1])}
let u=1,v=0;for(let c of raw){u=(u+c)%65521;v=(v+u)%65521}
return new Uint8Array([137,80,78,71,13,10,26,10,...chunk('IHDR',[...be(n),...be(n),4,3,0,0,0]),...chunk('PLTE',pal.flat().map(v=>Math.round(v*255/31))),...chunk('tRNS',[0]),...chunk('IDAT',[120,1,1,...le(raw.length),...le(~raw.length),...raw,...be(v*65536+u)]),...chunk('IEND',[])])}
function archive(f){
let a=[],b=[],n=0
for(let [key,data] of Object.entries(f)){let name=ascii(key),h=[20,0,0,8,0,0,0,0,33,0,...long(crc(data)),...long(data.length),...long(data.length),...le(name.length),0,0]
b.push(80,75,1,2,20,0,...h,0,0,0,0,0,0,0,0,0,0,...long(a.length),...name)
a.push(80,75,3,4,...h,...name,...data);n++}
return new Uint8Array([...a,...b,80,75,5,6,0,0,0,0,...le(n),...le(n),...long(b.length),...long(a.length),0,0])}
