const fs=require('fs'),z=require('zlib'),c=require('./player.cjs')
const heroes=['Dragonborn','Orc','Human','Wood Elf','Warforged','Dwarf','Tiefling','Tabaxi','Grung','Harengon','Kenku','Goliath','Aasimar','Gnome','Goblin','Tortle'].map((n,i)=>c.preset(n,i%2,[7,9,0,4,5,3,11,1,8,6,12,13,10,14,2,15][i]))
Object.assign(heroes[1],{hair:'23202c',skin:'d8cebe'})
function pad(raw){let b=Buffer.alloc(2048);for(let i=0;i<4;i++)Buffer.from(raw).copy(b,32*(34+8*i),128*i,128*i+128);return b}
if(process.argv[2]){let custom=JSON.parse(fs.readFileSync(process.argv[2],"utf8"));if(!Object.hasOwn(c.species,custom.name)||!Number.isInteger(custom.job)||!c.outfits[custom.job])throw Error("Invalid player.json");heroes[0]=custom}
let tiles=[],hits=[]
for(let [i,o] of heroes.entries()){
let f=c.files(o),pal=f['player.gbapal']
for(let j=0;j<9;j++)tiles.push(pad(f['walk.4bpp'].slice(512*j,512*j+512)))
tiles.push(pal)
for(let d of ['south','west','north','east'])hits.push(pad(f[d+'/attack.4bpp']),pal,Buffer.alloc(2))
if(i%8==7){for(let [name,b] of Object.entries({hits,tiles}))fs.writeFileSync(name+(i>>3)+'.b64',z.deflateSync(Buffer.concat(b)).toString('base64'));hits=[];tiles=[]}
}
fs.writeFileSync('heroes.json',JSON.stringify(heroes,null,2))
