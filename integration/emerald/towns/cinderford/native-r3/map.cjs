const {createCanvas,loadImage}=require('@napi-rs/canvas'),fs=require('fs'),assert=require('assert')
const dir=process.argv[2]||'town',out=process.argv[3]||'native',map=JSON.parse(fs.readFileSync(dir+'/map.json')), W=map.width,H=map.height
const col=(r,g,b)=>(r>>3)|((g>>3)<<5)|((b>>3)<<10)
const dist=(a,b)=>((a&31)-(b&31))**2+(((a>>5)&31)-((b>>5)&31))**2+(((a>>10)&31)-((b>>10)&31))**2
const near=(c,p)=>p.reduce((a,v,i)=>dist(c,v)<dist(c,p[a])?i:a,0)
function reduce(hist,n){let p=[...hist].sort((a,b)=>b[1]-a[1]).map(x=>x[0]);if(p.length<=n)return p;let set=[p.shift()];while(set.length<n){let v=p.reduce((a,x)=>dist(x,set[near(x,set)])*Math.sqrt(hist.get(x))>dist(a,set[near(a,set)])*Math.sqrt(hist.get(a))?x:a);set.push(v);p.splice(p.indexOf(v),1)}return set}
;(async()=>{let cv=createCanvas(W*16,H*16),g=cv.getContext('2d'),ov=createCanvas(W*16,H*16),o=ov.getContext('2d');g.drawImage(await loadImage(dir+'/terrain.png'),0,0);o.drawImage(await loadImage(dir+'/canopy.png'),0,0)
const items=[],unique=new Map(),grid=[]
function tile(c,x,y,transparent){let data=c.getImageData(x,y,8,8).data,pix=[];for(let i=0;i<256;i+=4)pix.push(transparent&&data[i+3]<128?-1:col(...data.slice(i,i+3)));let key=pix.join(',');if(unique.has(key))return unique.get(key);let hist=new Map();for(let v of pix)if(v!==-1)hist.set(v,(hist.get(v)||0)+1);let item={pix,hist,set:new Set(hist.keys()),i:items.length};unique.set(key,item);items.push(item);return item}
for(let y=0;y<H;y++)for(let x=0;x<W;x++){let a=[];for(let c of [g,o])for(let j=0;j<4;j++)a.push(tile(c,x*16+(j%2)*8,y*16+(j>>1)*8,c===o));grid.push(a)}
let banks=[];for(let t of [...items].sort((a,b)=>b.set.size-a.set.size)){if(!t.set.size)continue;let best=-1,delta=100;for(let i=0;i<banks.length;i++){let d=[...t.set].filter(v=>!banks[i].has(v)).length;if(d<delta&&banks[i].size+d<=15){delta=d;best=i}}
 if(best<0){if(banks.length<13&&t.set.size<=15){best=banks.length;banks.push(new Set())}else continue}for(let v of t.set)banks[best].add(v);t.bank=best}
let pals=banks.map(s=>[...s]);let loss=0,unassigned=0,max=0;for(let t of items){if(!t.set.size){t.bank=0;continue}if(t.bank!==undefined)continue;unassigned++;let errs=pals.map(p=>[...t.hist].reduce((s,[c,n])=>s+n*dist(c,p[near(c,p)]),0));t.bank=errs.indexOf(Math.min(...errs));loss+=errs[t.bank];max=Math.max(max,errs[t.bank])}
console.log('unique 8x8',items.length,'banks',pals.length,'approx',unassigned,'loss',loss,'max',max)
const lookup=new Map(),tiles=[Buffer.alloc(32)],meta=[],metas=new Map(),cells=Buffer.alloc(W*H*2)
for(let t of items){let p=pals[t.bank];let b=Buffer.alloc(32);for(let j=0;j<64;j++){let k=t.pix[j]<0?0:1+near(t.pix[j],p);b[j>>1]|=k<<(4*(j&1))}let key=b.toString('hex');if(!lookup.has(key)){lookup.set(key,tiles.length);tiles.push(b)}t.word=lookup.get(key)+t.bank*4096}
assert(tiles.length<=1024)
for(let i=0;i<grid.length;i++){let a=grid[i],words=a.map(t=>t.word),hasTop=a.slice(4).some(t=>t.set.size);let behavior=(map.warps||[]).find(w=>w.x===i%W&&w.y===Math.floor(i/W))?.behavior||0;let key=words.join(',')+(hasTop?'T':'B')+behavior;if(!metas.has(key)){metas.set(key,meta.length);meta.push({words,attr:(hasTop?0x2000:0x1000)|behavior})}let n=metas.get(key);cells.writeUInt16LE(n|(map.solid[Math.floor(i/W)][i%W]?0xc00:0)|0x3000,i*2)}
console.log('tile count',tiles.length,'metatiles',meta.length);assert(meta.length<=512)
let pal=Buffer.alloc(16*16*2);pals.forEach((p,i)=>p.forEach((v,j)=>pal.writeUInt16LE(v,(i*16+j+1)*2)))
let metasbin=Buffer.alloc(512*16),attr=Buffer.alloc(512*2);meta.forEach(({words,attr:a},i)=>{words.forEach((v,j)=>metasbin.writeUInt16LE(v,i*16+j*2));attr.writeUInt16LE(a,i*2)})
for(let [n,b] of Object.entries({tiles:Buffer.concat(tiles),pal,metas:metasbin,attr,cells}))fs.writeFileSync(out+'/'+n+'.bin',b)
fs.writeFileSync(out+'/graphics.json',JSON.stringify({banks:pals,uniqueTiles:tiles.length,metatiles:meta.length,approximatedTiles:unassigned}))
})()
