const fs=require('fs'),{createCanvas,loadImage}=require('@napi-rs/canvas');
(async()=>{let loft=await loadImage('marches/maps/Loft.png'),entry=await loadImage('marches/maps/GuildEntrance.png');
for(let [name,doors,exit,people] of [
['GuildEntrance',[[1,1],[7,1]],[4,7],[[24,4,3,7],[5,2,4,7],[17,6,4,7]]],
['Council',[],[4,7],[[6,4,4,7],[19,6,5,7]]],
['Training',[[1,1],[7,1]],[4,7],[[18,3,4,2],[4,6,5,7]]],
['TrainingGreen',[],[4,7],[[14,3,4,2],[52,6,5,7]]],
['Stone',[],[5,19],[[58,4,16,7],[67,7,17,7]]]
]){let im=await loadImage('marches/maps/'+name+'.png'),W=im.width/16,H=im.height/16,c=createCanvas(im.width,im.height),g=c.getContext('2d'),ov=createCanvas(im.width,im.height);g.drawImage(im,0,0);let solid=Array.from({length:H},(_,y)=>Array.from({length:W},(_,x)=>+(y<2)));if(name==='GuildEntrance'){solid[5][1]=solid[6][1]=solid[5][7]=solid[6][7]=1}
if(name==='Council'){for(let y=2;y<=3;y++)for(let x=2;x<=6;x++)solid[y][x]=1}
if(name==='Stone'){let b=fs.readFileSync('native/marches.bin'),p=x=>b.readUInt32LE(x)-0x8000000,h=p(p(0x486578+11*4)+3*4),l=p(h),a=p(l+12);for(let y=0;y<H;y++)for(let x=0;x<W;x++)solid[y][x]=+(!!(b.readUInt16LE(a+2*(y*W+x))&0xc00))}
for(let [x,y] of doors){g.drawImage(loft,5*16,0,16,32,x*16,0,16,32);solid[y][x]=0}
if(name!=='GuildEntrance'&&name!=='Stone')g.drawImage(entry,4*16,7*16,16,16,exit[0]*16,exit[1]*16,16,16);solid[exit[1]][exit[0]]=0;
let dir='native/rooms/'+name;fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(dir+'/terrain.png',c.toBuffer('image/png'));fs.writeFileSync(dir+'/canopy.png',ov.toBuffer('image/png'));fs.writeFileSync(dir+'/map.json',JSON.stringify({name,width:W,height:H,solid,warps:[{x:exit[0],y:exit[1],behavior:0x65},...doors.map(([x,y])=>({x,y,behavior:0x60}))],people}));
}
})()
