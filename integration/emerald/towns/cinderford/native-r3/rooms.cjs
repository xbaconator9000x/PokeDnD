const fs=require('fs'),{createCanvas,loadImage}=require('@napi-rs/canvas');
const m=require('../town/map.json');m.warps=m.landmarks.filter(a=>a.door).map((a,i)=>({name:a.name,x:a.door[0],y:a.door[1]-1,behavior:0x60}));for(const w of m.warps)m.solid[w.y][w.x]=0;fs.writeFileSync('town/map.json',JSON.stringify(m,null,2));
const rooms=[
['Westgate',[[2,3,'Bed'],[5,0,'Window'],[9,0,'Hearth'],[8,4,'Tea-table'],[10,5,'Stool'],[1,6,'Chest']],[[23,4,5,7],[8,3,6,7]]],
['Hearth',[[2,0,'Window'],[4,0,'Hearth'],[9,0,'Merchant-shelves'],[2,4,'Serving-counter'],[8,4,'Supper-table'],[10,5,'Stool'],[1,6,'Barrel']],[[2,3,3,7],[26,5,5,7]]],
['Smith',[[2,0,'Sword-rack'],[6,0,'Hearth'],[9,0,'Sword-rack'],[2,4,'Chest'],[8,4,'Serving-counter'],[10,6,'Barrel'],[1,6,'Barrel']],[[11,8,3,7],[12,4,5,2]]],
['Orchard',[[2,0,'Window'],[8,0,'Window'],[9,3,'Market-produce'],[1,3,'Bed'],[3,6,'Barrel-stack'],[7,4,'Tea-table'],[9,5,'Stool']],[[56,6,3,2],[50,5,6,7]]],
['Ferryman',[[3,0,'Window'],[8,0,'Hearth'],[1,3,'Barrel-stack'],[10,3,'Single-bed'],[3,4,'Tea-table'],[2,5,'Stool'],[9,6,'Chest']],[[22,7,4,7],[7,5,6,7]]],
['Herbalist',[[2,0,'Window'],[8,0,'Window'],[1,2,'Potion-display'],[10,2,'Potion-display'],[3,4,'Merchant-shelves'],[8,5,'Tea-table'],[10,6,'Stool']],[[15,5,4,7],[49,7,6,2]]]
];
(async()=>{let inn=await loadImage('marches/maps/Inn.png'),floor=await loadImage('marches/furniture/Floorboards.png');fs.mkdirSync('native/rooms',{recursive:true});for(let [name,furniture,people] of rooms){let W=13,H=9,c=createCanvas(W*16,H*16),g=c.getContext('2d'),o=createCanvas(W*16,H*16),solid=Array.from({length:H},(_,y)=>Array.from({length:W},(_,x)=>+(y<2||(y===H-1&&(x===0||x===W-1)))));function tile(sx,sy,x,y){g.drawImage(inn,sx*16,sy*16,16,16,x*16,y*16,16,16)}for(let y=0;y<H;y++)for(let x=0;x<W;x++){if(y<2)tile(x===0?0:x===W-1?13:5,y,x,y);else if(y===H-1&&(x===0||x===W-1))tile(x===0?0:13,8,x,y);else g.drawImage(floor,x*16,y*16)}tile(7,8,6,8);for(const [x,y,n] of furniture){let im=await loadImage('marches/furniture/'+n+'.png');g.drawImage(im,x*16,y*16);if(y>=2)for(let j=y;j<y+im.height/16;j++)for(let i=x;i<x+im.width/16;i++)solid[j][i]=1;}
for(const [id,x,y] of people)if(solid[y][x])throw Error(name+' '+id+' blocked');let path='native/rooms/'+name;fs.mkdirSync(path,{recursive:true});fs.writeFileSync(path+'/terrain.png',c.toBuffer('image/png'));fs.writeFileSync(path+'/canopy.png',o.toBuffer('image/png'));fs.writeFileSync(path+'/map.json',JSON.stringify({name,width:W,height:H,solid,warps:[{x:6,y:8,behavior:0x65}],people}));}
})()
