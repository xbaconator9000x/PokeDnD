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
function blade(){let vx=tx-hx,vy=ty-hy,n=Math.hypot(vx,vy),gx=hx+Math.round(2*vx/n),gy=hy+Math.round(2*vy/n),u=Math.round(-2*vy/n),v=Math.round(2*vx/n)
line(gx,gy,tx,ty,1,2);line(gx,gy,tx,ty,12,1);line(gx,gy,tx,ty,13)
line(gx-u,gy-v,gx+u,gy+v,1,1);line(gx-u,gy-v,gx+u,gy+v,14)
oval(hx,hy,2,2,1);oval(hx,hy,1,1,9);dot(hx,hy-1,10)
}
if(back)blade()
let X=16+dx,Y=12+dy
for(let s of [-1,1]){
let x=16+s*(side?(frame<7?1:frame==7?4:3):3),foot=frame<7?27:26+(frame==7?s:-s)
oval(x,foot,3,3,1);oval(x,foot,2,2,8);line(x-1,foot-1,x+1,foot-1,10);line(x-1,foot+1,x+1,foot+1,9)}
oval(X,Y+10,6,5,1);oval(X,Y+10,5,4,5);oval(X,Y+9,4,3,6)
line(X-4,Y+11,X+4,Y+11,8,1);line(X-4,Y+10,X+4,Y+10,9);oval(X,Y+11,1,1,14);dot(X,Y+11,8)
if(!side){line(X+5,Y+6,X+7,Y+10,1,3);line(X+5,Y+6,X+7,Y+10,5,2);oval(X+7,Y+10,2,2,2);oval(X+7,Y+9,1,1,4)
}
let sx=side?X+2:X-5,sy=Y+6,ex=Math.round((sx+hx)/2)-1,ey=Math.round((sy+hy)/2)+2
for(let [c,r] of [[1,3],[5,2],[6,1]]){line(sx,sy,ex,ey,c,r);line(ex,ey,hx,hy,c,r)}
for(let s of [-1,1]){oval(X+s*5,Y+6,3,2,1);oval(X+s*5,Y+6,2,1,12);line(X+s*5-1,Y+5,X+s*5+1,Y+5,13)}
let hood=type=='hood',skull=type=='skull'
oval(X,Y,8,7,1);oval(X,Y-1,7,6,hood?5:2);oval(X,Y-2,6,5,hood?6:3);oval(X-2,Y-4,3,2,hood?7:4)
if(type=='ears'||type=='tusk')for(let s of (side?[1]:[-1,1])){
for(let j=0;j<5;j++){let x=X+s*(7+j);line(x,Y-1-j/2|0,x,Y+4-j,1);line(x,Y-(j>>1),x,Y+3-j,3);dot(x,Y+1-(j>>1),2)}}
if(back){
oval(X,Y+9,5,4,1);oval(X,Y+9,4,3,5);line(X-3,Y+8,X+3,Y+8,7)
oval(X,Y+1,7,6,hood?5:2);oval(X,Y-1,6,5,hood?6:3);oval(X-2,Y-4,3,2,hood?7:4)
if(skull)line(X-4,Y+3,X+4,Y+3,2)
}else if(side){
oval(X-4,Y+3,5,4,1);oval(X-4,Y+3,4,3,hood?8:3)
oval(X-6,Y+2,skull?2:1,2,1);dot(X-6,Y+2,hood||skull?15:14)
line(X-7,Y+1,X-4,Y,1)
line(X-8,Y+5,X-5,Y+5,1)
if(type=='tusk')line(X-7,Y+4,X-7,Y+6,13)
if(type=='ears'||type=='tusk'){oval(X+3,Y+2,4,2,2);line(X,Y+1,X+6,Y,4)}
if(skull)for(let j=-7;j<-2;j+=2)dot(X+j,Y+5,4)
oval(X+2,Y+7,3,2,1);oval(X+2,Y+7,2,1,12);line(X+1,Y+6,X+3,Y+6,13)
line(X+2,Y+8,hx,hy,1,2);line(X+2,Y+8,hx,hy,6,1)
}else{
oval(X,Y+3,hood?5:6,4,1);oval(X,Y+3,hood?4:5,3,hood?8:3)
if(!hood)line(X-4,Y,X+4,Y,3)
for(let s of [-1,1]){
let x=X+3*s
oval(x,Y+2,skull?2:1,skull?2:1,1);dot(x,Y+2,skull||hood?15:14)
line(x+s,Y,x-s,Y+1,1)
if(type=='tusk')line(x,Y+4,x,Y+6,13)}
if(skull){dot(X,Y+3,1);for(let i=-2;i<=2;i+=2)line(X+i,Y+5,X+i,Y+6,4)}
else if(hood){line(X-3,Y+5,X+3,Y+5,6);line(X-2,Y+6,X+2,Y+6,5)}
else{line(X-2,Y+5,X+2,Y+5,1);dot(X,Y+3,4);dot(X-2,Y+5,13)}
 }
if(!back)blade()
if(back||dir=='east')idx=idx.map((v,k)=>idx[k-(k%32)*2+31])
fs.mkdirSync(id+'/'+dir,{recursive:true})
save(id+'/'+dir+'/'+frame+'_'+label,idx,palette)
}}
