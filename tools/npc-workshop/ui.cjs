const fs=require('fs'),vm=require('node:vm'),assert=require('node:assert/strict'),{createCanvas}=require('@napi-rs/canvas')
let els={},store={},events=[],files=[],html=fs.readFileSync('PokeDnD-NPC-Workshop.html','utf8')
function elem(t){
 let a=t==='canvas'?createCanvas(32,32):{}
 return Object.assign(a,{parentElement:{scrollTo(){}},selectedIndex:0,scrollIntoView(){},style:{},dataset:{},classList:{toggle(){}},value:'',children:[],append(...xs){this.children.push(...xs)},setAttribute(){},replaceChildren(){this.children=[]},querySelectorAll(tag){return this.children.filter(x=>x.tag===tag)},tag:t,click(){this.onclick?.({target:this})},showModal(){this.open=true},close(){this.open=false},remove(){}})
}
for(let [_,t,id] of html.matchAll(/<(\w+)[^<>]*?\sid=(\w+)\b/g))els[id]=elem(t)
for(let [_,id] of fs.readFileSync('app.js','utf8').matchAll(/\['(x|y|bc|hc)',/g))els[id]=elem('input')
for(let id of ['x','y','bc','hc'])els[id]=elem('input'),els[id+'Val']=elem('b')
for(let [id,n] of Object.entries({parts:3,dirs:5,poses:4,brush:3}))while(n--)els[id].append(elem('button'))
els.layout.value='r5'
let document={createElement:elem,getElementById:n=>els[n],body:elem('body'),createTextNode:t=>t}
let win={dispatchEvent:e=>events.push(e.detail)},env=vm.createContext({Image:require("@napi-rs/canvas").Image,document,window:win,parent:win,CustomEvent:class{constructor(t,d){Object.assign(this,d)}},console,Option:class{},confirm:()=>true,setInterval(){},setTimeout(){},clearTimeout(){},structuredClone,atob,Blob,URL,localStorage:{getItem:k=>store[k],setItem:(k,v)=>store[k]=v}})
for(let [_,s] of html.matchAll(/<script>([\s\S]*?)<\/script>/g))vm.runInContext(s,env)
let run=s=>vm.runInContext(s,env)
run("picker.value='Practice';changeMap()");els.source.value='FR';els.source.oninput();els.list.children[2].click();els.parts.children[1].click();els.source.value='EM';els.source.oninput();els.list.children[8].click()
els.hex.value='#fea920';els.hex.onchange({target:els.hex});els.save.click();els.roster.click();els.members.children[0].children[3].click()
els.scene.getBoundingClientRect=()=>({width:224,height:128,left:0,top:0});els.scene.onclick({currentTarget:els.scene,clientX:60,clientY:60})
assert(Object.values(store)[0].includes('fea920'));assert(run('Object.keys(occupants()).length')===1)
run("selected=Object.keys(occupants())[0];face.selectedIndex=3;face.onchange()");assert.equal(run("project().actors[0].dir"),3);assert(run("sceneHeader()").includes("ROWAN"))
els.reset.click()
els.file.files=[{size:100,text:async()=>JSON.stringify(events[0])}]
;(async()=>{await els.file.onchange({target:els.file});assert.equal(run('JSON.stringify(record(S))'),JSON.stringify(events[0]));let {readNPC,drawNPC}=await import('./npc-runtime.mjs'),r=readNPC(events[0]);let c=createCanvas(128,128),ctx=c.getContext('2d')
for(let i=0;i<16;i++)drawNPC(ctx,r,(i%4)*32,(i>>2)*32,i>>2,i%4)
assert.deepEqual(c.toBuffer('image/png'),run('output(S,"r5")').toBuffer('image/png'))
for(const map of run('Object.keys(MAPS)')){
 els.maps.value=map;els.maps.onchange()
 for(let i=0;i<200&&!run('ready');i++)await new Promise(res=>setTimeout(res,5))
 assert(run('ready'));assert.equal(run('project().actors.length'),0)
 const tap=(x,y)=>els.scene.onclick({currentTarget:els.scene,clientX:x*224/els.scene.width,clientY:y*128/els.scene.height})
 run('selectNPC(saved.members[0].id)');tap(56,56);tap(56,56);tap(72,72)
 assert.equal(run('project().actors[0].x'),4)
 const json=run('JSON.stringify(project())')
 tap(72,72);els.remove.click();assert.equal(run('project().actors.length'),0)
 await els.mapfile.onchange({target:{files:[{text:async()=>json}]}})
 assert.equal(run('JSON.stringify(project())'),json)
 if(map==='Tavern'&&process.env.TEST_HEADER)fs.writeFileSync(process.env.TEST_HEADER,run('sceneHeader()'))
}
assert.equal(Object.keys(JSON.parse(Object.values(store)[0]).world).length,run('Object.keys(MAPS).length+1'))
console.log('Passed placement, move, facing, remove, restore, sheet and storage tests on',run('Object.keys(MAPS).length'),'maps plus Practice')
})()
