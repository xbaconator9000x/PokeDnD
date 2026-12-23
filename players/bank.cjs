const c=require('./player.cjs'),fs=require('fs'),assert=require('assert'),z=require('zlib')
let report=['race,source,body,outfit,folder'],n=0,unique=new Set(),errors=[]
fs.mkdirSync('bank',{recursive:true})
function slug(s){return s.replace(/[^A-Za-z0-9]+/g,'-').replace(/-$/,'')}
function verify(a,name){
let W=a[19];assert(a[24]==4&&a[25]==3)
let pos=8,b
while(pos<a.length){let size=Buffer.from(a.buffer,a.byteOffset+pos,4).readUInt32BE();if(a[pos+4]==73&&a[pos+5]==68)b=a.slice(pos+8,pos+8+size);pos+=size+12}
let raw=z.inflateSync(b);assert(raw.length==W*(W/2+1));assert(raw.some(x=>x!=0),name)
}
for(let name of Object.keys(c.species).sort()){
let race=slug(name)
for(let b=0;b<2;b++){
let folder='bank/'+race+'/'+(b?'Feminine':'Masculine');fs.mkdirSync(folder,{recursive:true})
for(let [j,job] of c.outfits.entries()){
let o=c.preset(name,b,j),f=c.files(o)
if(!b&&!j)unique.add(Buffer.from(f['front.png']).toString('base64'))
let path=folder+'/'+slug(job)+'.zip'
assert(!fs.existsSync(path)||process.argv.includes('--replace'))
for(let k in f){
if(k.endsWith('.png'))verify(f[k],name)
if(k.endsWith('.4bpp'))assert(f[k].length==(k=='walk.4bpp'?4608:k=='front.4bpp'?2048:512))}
for(let d of ['west','east','north','south']){
let a=['idle','attack','step_a','step_b'].map(v=>Buffer.from(f[d+'/'+v+'.4bpp']).toString('base64'))
if(new Set(a).size<4)errors.push([name,b,j,d])}
assert(f['player.gbapal'].length==32);fs.writeFileSync(path,c.archive(f))
report.push([name,c.species[name],b?'Feminine':'Masculine',job,path.slice(5)].map(x=>JSON.stringify(x)).join(','));n++
}}}
fs.writeFileSync('bank/index.csv',report.join('\n'));console.log(n+' packs, '+unique.size+' distinct default portraits, '+errors.length+' repeated movements',errors.slice(0,4))
