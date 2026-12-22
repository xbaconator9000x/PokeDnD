const fs=require('fs')
process.chdir(__dirname)
function save(base,idx,pal,N=32){
let bin=[],p=Buffer.alloc(32)
pal.forEach(([r,g,b],k)=>p.writeUInt16LE(r+32*g+1024*b,k*2))
for(let y=0;y<N;y+=8)for(let x=0;x<N;x+=8)for(let v=0;v<8;v++)for(let u=0;u<8;u+=2){let k=(y+v)*N+x+u;bin.push(idx[k]+16*idx[k+1])}
fs.writeFileSync(base+'.4bpp',Buffer.from(bin));fs.writeFileSync(base+'.gbapal',p)
let crc=b=>{let c=-1;for(let x of b){c^=x;for(let t=0;t<8;t++)c=(c>>>1)^((c&1)?0xedb88320:0)}return (c^-1)>>>0}
function num(x){let b=Buffer.alloc(4);b.writeUInt32BE(x);return b}
function chunk(type,data){let b=Buffer.concat([Buffer.from(type),data]);return Buffer.concat([num(data.length),b,num(crc(b))])}
let raw=[];for(let y=0;y<N;y++){raw.push(0);for(let x=0;x<N;x+=2)raw.push(16*idx[y*N+x]+idx[y*N+x+1])}
fs.writeFileSync(base+'.png',Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',Buffer.concat([num(N),num(N),Buffer.from([4,3,0,0,0])])),chunk('PLTE',Buffer.from(pal.flat().map(v=>Math.round(v*255/31)))),chunk('tRNS',Buffer.from([0])),chunk('IDAT',require('zlib').deflateSync(Buffer.from(raw))),chunk('IEND',Buffer.alloc(0))]))
}
const cast={
goblin:['ears','395532 80ae46 c4df68','74362d bb5431 ffaa54'],
hobgoblin:['ears','82342d cc5539 ff9754','343553 546493 98bbde'],
orc:['tusk','305446 55906a 95ca79','562e38 934134 e5874b'],
frost_orc:['tusk','344977 569abc a6efeb','403467 7752a1 c998d3'],
skeleton:['skull','79615b cab68d fff6cd','453354 754676 ce86aa'],
revenant:['skull','3f555e 76a699 b9ecd3','503044 a23740 f48140'],
bandit:['hood','764039 cd7950 ffb674','313854 536587 8eabc3'],
cultist:['hood','653833 b36242 f69f64','412857 803c94 cd72c3']}
const motion=JSON.parse(fs.readFileSync('motion.json','utf8'))
for(let [id,[type,face,cloth]] of Object.entries(cast)){
fs.mkdirSync(id,{recursive:true})
let palette=('000000 201b30 '+face+' '+cloth+' 462737 86503c ca8952 47516b 899ab1 d9eced fde175 f04c35').split(' ').map(s=>s.match(/../g).map(q=>Math.round(parseInt(q,16)*31/255)))
for(let dir of ["south","north","west","east"])for(let [frame,[label,dx,dy,hx,hy,tx,ty]] of motion.entries()){
let side=dir=='west'||dir=='east',back=dir=='north'
if(side)[hx,hy,tx,ty]=[[10,21,4,14],[13,16,10,6],[17,14,22,5],[10,15,4,8],[10,21,2,21],[11,22,4,28],[11,22,4,17],[11,21,5,14],[9,21,3,14]][frame]
if(back&&frame>=3&&frame<7)[hx,hy,tx,ty]=[[5,16,2,7],[9,13,11,3],[11,14,16,4],[8,19,4,10]][frame-3]
let idx=Array(1024).fill(0)
function dot(x,y,c){if(x<0||y<0||x>31||y>31)throw Error([x,y]);idx[x+y*32]=c}
function oval(x,y,w,h,c){for(let a=-w;a<=w;a++)for(let b=-h;b<=h;b++)if((a/(w+.35))**2+(b/(h+.35))**2<=1)dot(x+a,y+b,c)}
function line(x,y,u,v,c,r=0){let n=Math.max(Math.abs(u-x),Math.abs(v-y),1);for(let j=0;j<=n;j++)oval(Math.round(x+(u-x)*j/n),Math.round(y+(v-y)*j/n),r,r,c)}
// Draw directly on the original foot anchor. Emerald mirrors west for east.
const hood=type==='hood',skull=type==='skull',ears=type==='ears'||type==='tusk'
const step=frame===7?1:frame===8?-1:0, attack=frame>0&&frame<7
const X=16+(attack?dx:0), Y=10+(attack?dy:step?-1:0)

function stamp(x,y,rows){
 rows.forEach((row,j)=>[...row].forEach((c,i)=>{if(c!=='.')dot(x+i,y+j,parseInt(c,16))}))
}
function boot(x,y,near){
 stamp(x-2,y-4,near?['1881','1991','1aa1','1991','1111']:['1881','1881','1991','1881','1111'])
}
if(side){
 let far=step*3
 boot(16+far,step===1?29:30,false)
 boot(16-far,step===-1?29:30,true)
 if(step){line(16,25,16+far,27,8,1);line(16,25,16-far,27,8,1);line(15-far,28,16-far,28,10)}
}else{
 for(let k of [-1,1]){
 let foot=30+(k*step===1?-2:0)
 boot(16+k*2,foot,true)
 if(step*k===-1)line(15+k*2,27,16+k*2,27,8)
 }
}
function arm(x,y,ex,ey){
 line(x,y,ex,ey,1,2);line(x,y,ex,ey,5,1)
 line(x,y,x,y+1,7,1)
 stamp(ex-2,ey-1,['.11.','1341','1231','.11.'])
}
if(!side){
 for(let k of [-1,1]){
 if(attack&&k===-1)continue
 arm(X+(k<0?-5:4),Y+12,X+(k<0?-5:5),Y+14+step*k)
 }
}else arm(X-2,Y+12,X-2-step*2,Y+14)
stamp(X-4,Y+10,[
 '11666611','15677761','15666651','15666551','15665551',
 '18999981','188ee881','15555551','11111111'])
if(back){
 line(X-3,Y+16,X+3,Y+11,8,1);line(X-3,Y+16,X+3,Y+11,10)
 line(X+1,Y+10,X+4,Y+13,12)
}else if(!side){
 line(X-2,Y+11,X+2,Y+14,8);dot(X,Y+13,10)
}
if(side&&!attack)arm(X+1,Y+12,X+1+step*3,Y+14)
if(attack){
 let shoulder=side?X+1:X-4
 line(shoulder,Y+12,hx,hy,1,2);line(shoulder,Y+12,hx,hy,6,1)
}
function sword(){
 let vx=tx-hx,vy=ty-hy,n=Math.hypot(vx,vy),gx=hx+Math.round(2*vx/n),gy=hy+Math.round(2*vy/n),u=Math.round(-2*vy/n),v=Math.round(2*vx/n)
 line(gx,gy,tx,ty,1,1);line(gx,gy,tx,ty,13)
 line(gx-u,gy-v,gx+u,gy+v,1,1);line(gx-u,gy-v,gx+u,gy+v,14)
 oval(hx,hy,2,1,1);oval(hx,hy,1,1,9);dot(hx,hy-1,10)
}
if(attack&&back)sword()
// The upper half of the head remains visible from the elevated field camera.
let crown=[
 '....1111....',
 '..11233311..',
 '.1234443331.',
 '.1344433331.',
 '123443333321',
 '123333333321',
 '123333333321',
 '122333333221',
 '.1223333221.',
 '..12222221..',
 '...111111...']
if(hood)crown=crown.map(row=>row.replace(/[234]/g,v=>+v+3))
stamp(X-6,Y,crown)
if(ears){
 if(!side)stamp(X-8,Y+5,['11.','131','123','.12'])
 stamp(X+5,Y+5,['.11','131','321','21.'])
}
if(back){
 if(skull)line(X-3,Y+8,X+2,Y+8,2)
 if(hood)stamp(X-2,Y+7,['6665','5655','1551','.11.'])
}else if(side){
 stamp(X-6,Y+5,hood?['.12225','123333','131335','131225','156655','.15551']:skull?['.33333','311133','311133','331332','143421','.1111.']:['.33333','233333','331333','331333','123332','.12221'])
 if(ears)stamp(X,Y+5,['...11','11131','34321','2321.','121..'])
 if(type==='tusk')dot(X-5,Y+9,13)
 if(hood)dot(X-4,Y+7,14)
 if(skull)dot(X-4,Y+7,15)
}else{
 stamp(X-5,Y+5,hood?['5512222155','5133333315','5314444135','5314444135','1566666651','.15555551.']:skull?['3333333333','3111331113','3111331113','2311331132','1233113321','.14344341.','..111111..']:['2333333332','2333333332','2313333132','2313333132','1233333321','.12222221.','..111111..'])
 if(hood){dot(X-3,Y+7,14);dot(X+2,Y+7,14)}
 if(skull){dot(X-3,Y+7,15);dot(X+2,Y+7,15)}
 if(type==='tusk'){dot(X-3,Y+9,13);dot(X+2,Y+9,13)}
 if(ears)for(let k of [0,1])line(X-4+6*k,Y+5+k,X-2+6*k,Y+6-k,2)
}
if(attack&&!back)sword()
if(back||dir==='east')idx=idx.map((v,k)=>idx[k-(k%32)*2+31])
fs.mkdirSync(id+'/'+dir,{recursive:true})
save(id+'/'+dir+'/'+frame+'_'+label,idx,palette)
}}
