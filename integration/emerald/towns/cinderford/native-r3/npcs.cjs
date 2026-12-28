const fs=require('fs')
const dist=(a,b)=>((a&31)-(b&31))**2+(((a>>5)&31)-((b>>5)&31))**2+(((a>>10)&31)-((b>>10)&31))**2
const near=(c,p)=>p.reduce((a,v,i)=>dist(c,v)<dist(c,p[a])?i:a,0)
function combine(a,b){let h=new Map(a);for(let [c,n] of b)h.set(c,(h.get(c)||0)+n);return h}
function palette(h){let p=[...h.keys()];if(p.length<=15)return p;let s=[...h].sort((a,b)=>b[1]-a[1]).slice(0,1).map(x=>x[0]);while(s.length<15){let v=p.reduce((a,x)=>dist(x,s[near(x,s)])*Math.sqrt(h.get(x))>dist(a,s[near(a,s)])*Math.sqrt(h.get(a))?x:a);s.push(v)}
for(let k=0;k<5;k++){let groups=s.map(()=>[0,0,0,0]);for(let [c,n] of h){let a=groups[near(c,s)];a[0]+=(c&31)*n;a[1]+=((c>>5)&31)*n;a[2]+=((c>>10)&31)*n;a[3]+=n}groups.forEach((a,i)=>{if(a[3])s[i]=Math.round(a[0]/a[3])|(Math.round(a[1]/a[3])<<5)|(Math.round(a[2]/a[3])<<10)})}return s}
module.exports=function(b,put,actors){
 const t=0x505620,pt=0x50bbc8,p=x=>b.readUInt32LE(x)-0x8000000
 const frames=[['south','idle'],['north','idle'],['west','idle'],['south','step_a'],['south','step_b'],['north','step_a'],['north','step_b'],['west','step_a'],['west','step_b'],['east','idle'],['east','step_a'],['east','step_b']]
 let ns=actors.map(n=>{let d='PokeDnD-Townsfolk-R5/'+n.folder+'/',pal=fs.readFileSync(d+'player.gbapal'),f=frames.map(([d1,f])=>fs.readFileSync(d+d1+'/'+f+'.4bpp')),h=new Map();for(let a of f)for(let v of a)for(let k of [v&15,v>>4])if(k){let c=pal.readUInt16LE(k*2);h.set(c,(h.get(c)||0)+1)}return {...n,pal,f,h}})
 let groups=ns.map((n,i)=>({ids:[i],h:n.h}));while(groups.length>8){let best=null;for(let i=0;i<groups.length;i++)for(let j=i+1;j<groups.length;j++){let h=combine(groups[i].h,groups[j].h),p=palette(h),loss=[...h].reduce((s,[c,n])=>s+dist(c,p[near(c,p)])*n,0);loss+=2000*Math.pow(groups[i].ids.length+groups[j].ids.length,2);if(!best||loss<best.loss)best={i,j,h,p,loss}}let {i,j,h}=best;groups[i]={ids:[...groups[i].ids,...groups[j].ids],h};groups.splice(j,1)}
 console.log('NPC palette pairs',groups.map(g=>g.ids.map(i=>ns[i].name).join(' / ')))
 let anim=Buffer.from(b.subarray(0x509100,0x509100+20*4));for(let i of [3,7,11,15,19]){let a=p(0x509100+i*4),len=i===3?8:20,data=Buffer.from(b.subarray(a,a+len));for(let j=0;j<len-4;j+=4){let frame=data.readUInt16LE(j);data.writeUInt16LE(({2:9,7:10,8:11})[frame],j);data.writeUInt16LE(data.readUInt16LE(j+2)&~0x40,j+2)}anim.writeUInt32LE(put(data),i*4)}let animPtr=put(anim)
 let base=Buffer.from(b.subarray(p(t+4*7),p(t+4*7)+36)),wide=p(t+4*4);base.writeUInt16LE(512,6);base.writeUInt16LE(32,8);base.writeUInt32LE(b.readUInt32LE(wide+16),16);base.writeUInt32LE(b.readUInt32LE(wide+20),20);base.writeUInt32LE(animPtr,24)
 for(let [slot,g] of groups.entries()){let pal=palette(g.h),data=Buffer.alloc(32);pal.forEach((v,i)=>data.writeUInt16LE(v,(i+1)*2));let tag=0x1103+slot;let e=pt+slot*8;if(b.readUInt16LE(e+4)!==tag)throw Error('palette order');b.writeUInt32LE(put(data),e)
 for(let i of g.ids){let n=ns[i],pics=Buffer.alloc(12*8);for(let [j,f] of n.f.entries()){let raw=Buffer.alloc(f.length);for(let k=0;k<f.length;k++){for(let shift of [0,4]){let v=(f[k]>>shift)&15;if(v)raw[k]|=(near(n.pal.readUInt16LE(v*2),pal)+1)<<shift}}pics.writeUInt32LE(put(raw),j*8);pics.writeUInt16LE(512,j*8+4)}let info=Buffer.from(base);info.writeUInt16LE(tag,2);info[12]=(info[12]&0xf0)|(slot+2);info.writeUInt32LE(put(pics),28);b.writeUInt32LE(put(info),t+4*(7+i))}
 }
}
