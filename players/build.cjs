const fs=require('fs'),read=p=>fs.readFileSync(p,'utf8')
let js='const species='+read('species.json')+';const atlas='+read('atlas.json')+';\n'+read('engine.js')+'\n'+read('export.js')
fs.writeFileSync('PokeDnD-Creator.html',read('ui.html').replace('/*DATA*/',()=>js))
fs.writeFileSync('player.cjs',js+'\nmodule.exports={species,atlas,render,preset,palette,archive,files,profile,outfits,styles,png}')
