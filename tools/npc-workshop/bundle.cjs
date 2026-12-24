const fs=require('fs'),read=p=>fs.readFileSync(p,'utf8')
const maps={},dir=process.argv[2]
if(dir) for(const f of fs.readdirSync(dir).sort())if(/^[\w -]+\.png$/i.test(f))
 maps[f.slice(0,-4)]='data:image/png;base64,'+fs.readFileSync(dir+'/'+f).toString('base64')
const safe=o=>JSON.stringify(o).replaceAll('<','\\u003c')
fs.writeFileSync('PokeDnD-NPC-Workshop.html',read('shell.html')
 .replace('__BANK__',()=>safe(JSON.parse(read('library.json'))))
 .replace('__MAPS__',()=>safe(maps)).replace('__ENGINE__',()=>read('engine.js'))
 .replace('__APP__',()=>read('app.js').replace('// MAP EDITOR',()=>read('maps.js'))))
