// Synthetic shapes for CI only. Never overwrite a local art bank.
const layer=(lo,hi,c)=>{
 const pixels=Buffer.alloc(1024)
 for(let y=lo;y<hi;y++)pixels.fill(1,y*32+11,y*32+21)
 return {frames:[pixels.toString('base64')],pa:[null,c]}
}
require('fs').writeFileSync('library.json',JSON.stringify({out:{},layers:{
 base:layer(8,30,'#bb8866'),'hair/bald':layer(0,0,'#112233'),'hair/tousled':layer(6,13,'#443322'),
 'bottom/survivalist':layer(26,31,'#246699'),'top_rear/survivalist':layer(0,0,'#000000'),
 'top_front/survivalist':layer(22,26,'#228866')
}}),{flag:'wx'})
