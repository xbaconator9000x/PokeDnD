'use strict'
const fs=require('node:fs'),z=require('node:zlib'),path=require('node:path'),crypto=require('node:crypto'),assert=require('node:assert/strict')
const pack=require('./tiles.json')
const digest=b=>crypto.createHash('sha256').update(b).digest('hex')
const word=v=>{let b=Buffer.alloc(4);b.writeUInt32BE(v);return b}
function chunk(type,data){
 const b=Buffer.concat([Buffer.from(type),data])
 return Buffer.concat([word(data.length),b,word(z.crc32(b))])
}
function indexed(buf,changes){
 let id=[],chunks=[buf.subarray(0,8)],height=buf.readUInt32BE(20)
 assert.equal(buf.readUInt32BE(16),128);assert.equal(buf[24],4);assert.equal(buf[25],3);assert.equal(buf[28],0)
 for(let i=8;i<buf.length;){
  let len=buf.readUInt32BE(i),name=buf.toString('ascii',i+4,i+8),data=buf.subarray(i+8,i+8+len)
  if(name==='IDAT')id.push(data)
  else if(name!=='IEND')chunks.push(buf.subarray(i,i+12+len))
  i+=12+len
 }
 let raw=z.inflateSync(Buffer.concat(id)),h=Math.max(height,8*Math.ceil((Math.max(...Object.keys(changes))+1)/16)),out=Buffer.alloc(65*h)
 for(let y=0;y<height;y++){
  let f=raw[y*65];assert(f<=4)
  for(let x=1;x<=64;x++){
   let j=y*65+x,a=out[j-1],b=out[j-65]||0,c=out[j-66]||0
   let pa=Math.abs(b-c),pb=Math.abs(a-c),pc=Math.abs(a+b-2*c)
   out[j]=raw[j]+[0,a,b,(a+b)>>1,pa<=pb&&pa<=pc?a:pb<=pc?b:c][f]
  }
 }
 for(let [n,t] of Object.entries(changes))for(let j=0;j<8;j++)
  Buffer.from(t.slice(j*8,j*8+8),'hex').copy(out,65*((n>>4)*8+j)+1+n%16*4)
 let head=Buffer.from(buf.subarray(16,29));head.writeUInt32BE(h,4);chunks[1]=chunk('IHDR',head)
 return Buffer.concat([...chunks,chunk('IDAT',z.deflateSync(out)),chunk('IEND',Buffer.alloc(0))])
}
function layouts(rom,root,writes){
 for(const {name,address,edits} of require('./layouts.json')){
  const f=rom?null:path.join(root,'data/layouts',name,'map.bin')
  const data=rom||fs.readFileSync(f)
  for(const [offset,before,after] of edits){
   const i=offset+(rom?address:0)
   assert.equal(data.readUInt16LE(i),before,'Unexpected '+name+' cell at '+offset)
   data.writeUInt16LE(after,i)
  }
  if(!rom)writes.push([f,data])
 }
}
function attributes(s,b,start=0){
 for(const [id,value] of Object.entries(s.attributes||{})){
  const offset=start+2*Number(id)
  assert.equal(b.readUInt16LE(offset),0)
  b.writeUInt16LE(value,offset)
 }
}
function orbSource(root,writes){
 const layouts=JSON.parse(fs.readFileSync(path.join(root,'data/layouts/layouts.json'),'utf8')).layouts
 const ids=['1F','2F'].map(f=>{
  const index=layouts.findIndex(l=>l.id==='LAYOUT_POKEMON_CENTER_'+f)
  assert(index>=0 && layouts[index].secondary_tileset==='gTileset_PokemonCenter')
  return index+1
 })
 const file=path.join(root,'src/field_specials.c')
 const src=fs.readFileSync(file,'utf8')
 const call='    MapGridSetMetatileIdAt(gSaveBlock1Ptr->pos.x + dx + MAP_OFFSET, gSaveBlock1Ptr->pos.y + dy + MAP_OFFSET, metatileId | MAPGRID_IMPASSABLE);'
 assert.equal(src.split(call).length,3,'Expected PC flash and power-off calls')
 const replacement=`    // Marches inn orbs. Layout IDs follow the generated one-based layout table.
    if (gMapHeader.mapLayoutId == ${ids[0]})
        metatileId = (metatileId == METATILE_Building_PC_On) ? 0x200 : 0x214;
    else if (gMapHeader.mapLayoutId == ${ids[1]})
        metatileId = (metatileId == METATILE_Building_PC_On) ? 0x2C7 : 0x2AE;
${call}`
 writes.push([file,src.replaceAll(call,replacement)])
}
function source(root,check){
 let writes=[]
 layouts(null,root,writes)
 orbSource(root,writes)
 for(let [d,s] of Object.entries(pack)){
  let dir=path.join(root,'data/tilesets',d)
  if(s.attributes){let f=path.join(dir,"metatile_attributes.bin"),buf=fs.readFileSync(f);attributes(s,buf);writes.push([f,buf])}
  if(s.colors){let file=path.join(dir,s.palFile);assert.equal(digest(fs.readFileSync(file)),s.hash[s.palFile]);writes.push([file,["JASC-PAL","0100","16",...s.colors.map(c=>Buffer.from(c,"hex").join(" "))].join("\r\n")+"\r\n"])}
  for(let file of ['tiles.png','metatiles.bin']){
   let f=path.join(dir,file),b=fs.readFileSync(f)
   assert.equal(digest(b),s.hash[file],'Unsupported or modified file '+f)
   if(file==='tiles.png')b=indexed(b,s.data)
   else for(let [offset,t] of Object.entries(s.edits))b.writeUInt16LE(t,+offset)
   writes.push([f,b])
  }
 }
 let f=path.join(root,'src/data/tilesets/graphics.h'),s=fs.readFileSync(f,'utf8')
 for(let [key,count] of [['petalburg',159],['petalburg_gym',148],['rustboro_gym',60]]){
   let line=s.split('\n').find(v=>v.includes('secondary/'+key+'/tiles.png'))
   assert(line&&line.includes('-num_tiles '+count))
   let size=Math.max(count,1+Math.max(...Object.keys(pack['secondary/'+key].data)))
   s=s.replace(line,line.replace('-num_tiles '+count,'-num_tiles '+size))
 }
 writes.push([f,s])
 if(!check)for(let [name,b] of writes)fs.writeFileSync(name,b)
 console.log(check?'Validated source files':'Installed in source tree')
}
function unpack(b,a){
 let n=b.readUInt32LE(a)>>>8,t=Buffer.alloc(n),j=0
 assert.equal(b[a],16);a+=4
 while(j<n){let f=b[a++];for(let k=128;k&&j<n;k>>=1)if(f&k){
  let v=b[a++],dist=1+(v%16)*256+b[a++]
  for(let l=3+(v>>4);l--;j++)t[j]=t[j-dist]
 }else t[j++]=b[a++]}
 return t
}
// English Emerald PC flash and shutdown. Both pass their tile in r2 to
// this Thumb wrapper, which tail-calls MapGridSetMetatileIdAt.
function orbHook(b,start){
 const rom=0x08000000
 function patch(site,original,move){
  assert.equal(b.subarray(site,site+14).toString('hex'),original)
  const at=start, literals=[]
  function emit(v){b.writeUInt16LE(v,start);start+=2}
  function load(r,value){literals.push([start,r,value]);emit(0)}
  emit(0xb430) // save r4,r5
  load(3,0x02037318) // gMapHeader.mapLayout
  emit(0x681b)
  for(const [layout,off,on] of [[0x08426f48,0x214,0x200],[0x08427080,0x2ae,0x2c7]]){
   load(4,layout)
   emit(0x42a3) // cmp r3,r4
   emit(0xd105) // bne next
   emit(0x2a05) // vanilla on
   emit(0xd101)
   load(2,on|0x400)
   emit(0xe000)
   load(2,off|0x400)
   emit(layout===0x08426f48?0xe00b:0xe002)
  }
  emit(0x23c0);emit(0x011b);emit(0x431a) // retain collision bits
  emit(0xbc30)
  load(3,rom+site+15);emit(0x469e) // lr = continuation | 1
  load(3,0x080882f1);emit(0x4718)
  if(start%4)emit(0)
  for(const [pos,r,value] of literals){
   const offset=(start-((pos+4)&~3))/4
   assert(offset>=0&&offset<256)
   b.writeUInt16LE(0x4800+r*256+offset,pos)
   b.writeUInt32LE(value,start);start+=4
  }
  b.writeUInt16LE(move,site)
  b.writeUInt16LE(0x4b00,site+2)
  b.writeUInt16LE(0x4718,site+4)
  b.writeUInt32LE(rom+at+1,site+6)
 }
 patch(0x138e02,'c0242401221c13431a1c4ff770fa',0x1c1a)
 patch(0x138e9e,'c0231b011a1c1443221c4ff722fa',0x1c22)
}
function gba(file,out){
 let b=fs.readFileSync(file)
 assert.equal(digest(b),'a9dec84dfe7f62ab2220bafaef7479da0929d066ece16a6885f6226db19085af','Expected unmodified English Emerald')
 let pos=0xfd0000
 assert(b.subarray(pos).every(x=>x===255))
 for(let s of Object.values(pack)){
  let header=s.address,old=unpack(b,b.readUInt32LE(header+4)-0x8000000)
  if(s.attributes)attributes(s,b,b.readUInt32LE(header+16)-0x8000000)
  if(s.colors)s.colors.forEach((c,j)=>b.writeUInt16LE(Buffer.from(c,"hex").reduce((v,k,i)=>v|((k>>3)<<(5*i)),0),b.readUInt32LE(header+8)-0x8000000+s.slot*32+2*j))
  let t=Buffer.alloc(Math.max(old.length,32*(1+Math.max(...Object.keys(s.data)))))
  old.copy(t)
  for(let [n,v] of Object.entries(s.data))Buffer.from(v.replace(/(.)(.)/g,'$2$1'),'hex').copy(t,n*32)
  let off=b.readUInt32LE(header+12)-0x8000000
  for(let [k,v] of Object.entries(s.edits))b.writeUInt16LE(v,off+Number(k))
  let start=pos;b.writeUInt32LE(pos+0x8000000,header+4);b.writeUInt32LE(t.length*256+16,pos);pos+=4
  for(let j=0;j<t.length;j+=8){b[pos++]=0;t.copy(b,pos,j,j+8);pos+=8}
  assert.deepEqual(unpack(b,start),t)
 }
 layouts(b)
 orbHook(b,pos)
 fs.writeFileSync(out,b,{flag:'wx'})
 console.log('Created '+out)
}
let [mode,input,output]=process.argv.slice(2)
if(mode==='gba'&&input&&output)gba(input,output)
else if(['check','source'].includes(mode)&&input)source(input,mode==='check')
else throw Error('Use node install.cjs check|source <expansion-root> or node install.cjs gba <base.gba> <new.gba>')
