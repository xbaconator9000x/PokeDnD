const looks={'Giantkin':'bc926a 473128 12','Sahuagin':'488e78 e59636',"Floral Dragonborn":"8ea665 f9a8b2 0 2","Earthen":"898da7 daa448","Baugsmidr Dwarf":"ad785b 583329","Fjord Dwarf":"ebb79b d6d7d4","Hill Dwarf":"c98a5d 724025","Mountain Dwarf":"e2aa8b 573932","Lorwyn-Shadowmoor Elf":"be945f 533129 3 1","Haranir":"8269a1 282333 6 2","Alfar (Hidden Elf)":"dfb896 ddc7ad 7","Ice Elf":"b2d2df f3faff 8","Pallid Elf":"e8dce0 d5cada 2","Kor":"c2babd e6e4df 6","Troll":"579ea9 ca4038 10","Jhorgun'taal (Half-orc)":"ab9b76 513c32 1","Trollkin":"7ba3a0 982d2d 6","Bogborn":"759166 433931 9","Ogresh":"ce9c72 432f2e 13","Draenei":"768ec3 373550","Tiefling (Frontiers of Eberron)":"bf6955 212031","Ashborn":"af4438 d88432","Stoneborn":"828197 47495c","Worgen":"605565 232032","Beastkin":"b69673 67382b","Werekin":"706060 ae8665","Gnoll":"b17f40 553126 1","Worg":"433f45 1c2024","Curseborn":"736578 353143","Wulven":"877f79 e0d0bb","Canisar":"be905d 7b5531","Khenra":"47414d c68c4a 2","Dhakaani Ghaal’dar (Hobgoblin)":"b35033 31272a 7","Dhakaani Golin’dar (Goblin)":"8b9f63 3c3226 1","Dhakaani Guul’dar (Bugbear)":"b98662 664632","Shadow Goblin":"656170 211c32","Gobboc":"719650 834524 3","Golynn":"a5b86f bf6627 5","Hobbit":"e5be96 684832 5","Forest Gnome":"d69977 79552c 7 2","Rock Gnome":"ca956a 654738 9","Stout Halfling":"c6906e 4f3430 5","Ghostwise Halfling":"ad795d 2c2424 6","Lotusden Halfling":"bd835a 77412b 2 2","Mechagnome":"c5a373 767c84","Geppettin":"bd8857 a04a29","Manikin":"b9b5ae 682e33","Wechselkind":"cf9559 658457","Relicborn":"ddd4bb 393243","Threadborn":"b59676 ab493e","Harpy":"a57564 713d2a","Gallus":"d3a572 c94a2f","Luma":"b3bdbb edbe62","Raptor":"976544 c68747","Feathren":"6db5a1 fac364","Azureborn":"517dc6 b0ebff","Jeholrak":"9c6f4a dd952d","Pluvenn":"b06740 e2bc4e","Aven":"d6cbb8 995b2a","Quickstep":"b9a6a7 a8706d","Jerbeen":"9e836f cc987e","Corvum":"383649 6b6193","Tauren":"965938 dcd2c0","Silkborn":"51465c 9e544f","Strig":"a5a8a3 5c6269","Kalamer Landwalker (Merfolk)":"71aba6 397569 3","Laneshi":"8eafbf 194465 8","Siren":"6ca7b5 396b75 2","Merfolk":"5991ac 78c7b8 8","Nakudama":"b6a15d 493622","Lotol":"d4a0b8 d95172 1","Yuan-ti Pureblood":"a4a375 79452e","Medusa":"99aa7a 4a784f 1","Ankylier":"ad8358 77573e 1","Limukin":"a49b66 563629","The Children of Seth":"cdab77 a24a32","The Manyhorn":"a56944 ffe7ad 1 1","Naga":"7daa5c 385035","Snowborn":"dce7ea 8bacca","Etherean":"b4a8e3 f8e8cc","Forsaken":"a3a28b 433930 1","Scourgeborne":"a29e96 542d2a 8","Darakhul":"b3afa4 36323c 13","Shade":"62596a 272637 8","The Disembodied":"9991ba 524969 7","Graveborn":"9a9a83 5c543a 13","Arisen":"ae9f9c 847777 9","Disembodied":"938aaf d6cde3 6","Geleton":"ded6bd 373240 13","Hollow One":"bcaca3 4c4142 6","Vampire":"ded1c2 1e1923 2","Mapach":"aba59a 443630","Rakin":"827a6f 292832","Ratatosk":"c4784d b76a31","Vulpin":"cc6238 382a33","Plagueborn":"87726e 4c3e3d","Kitsune":"eee6d3 b2452d","Mycelian":"f1e1b9 c25436 5","Gnarlborn":"a58350 395a30 12","Harvestborn":"c6ad68 e2a438 9","Hederan":"93bf73 326b42 6","Aasimar (Exploring Eberron)":"be8d60 f8da90 6","Ruinbound":"987361 643430 10","Satarre":"9b8467 593c33 9","Umbral Human":"a38080 2c2232 1","Dara":"d1a07f 554631 7","Accursed":"d3a491 412837 9","Dreamer":"c59387 a58bc6 8","Grudgel":"ae7d64 543526 12","Barding":"c99a6a 734a2e 11","Man of Bree":"e4b48f 9a5736 12","Ranger of the North":"bc8c6f 372925 2","Custom Lineage":"d9ab88 5d3827 1","Deepborn":"457797 a5a7cb","Erina":"b09979 745832 1","Hedge":"aa855b 4d3c31 1","Cyclopian":"9d755b 583d35","Tarandus":"b7a898 493328","Ombrask":"ac95ca f8d8f4","Oozekin":"71d384 378c71"}
const outfits=['Artificer','Barbarian','Bard','Cleric','Druid','Fighter','Monk','Paladin','Ranger','Rogue','Sorcerer','Warlock','Wizard','Blood Hunter','Commoner','Traveller']
const dyes='945832 a76034 984ca7 879ab2 49885a 78869b e68536 adb6ca 446649 513a32 b7314d 653981 3757a4 59323d b8956e 385777'.split(' ')
const trim='edac44 cfb697 f8c446 f1eecc bbc962 b67c4e 792e29 af2337 a27843 282337 f7c347 a974cc e9c671 b64040 78513e b67747'.split(' ')
const groups=[
[/dragonborn|dracthyr/i,0,'c44734','ffc467','scale'],[/orc|bogborn|troll|ogresh/i,1,'86a56e','2f2838','tusk'],[/elf|eladrin|shadar|khoravar|haranir|gith|verdan|alfar|kor$/i,3,'eeb893','d9a448','ear'],[/dwarf|duergar|earthen/i,4,'d79873','ad4a24','beard'],[/tiefling|satyr|draenei|ashborn|hexblood|gargoyle|stoneborn/i,5,'ad628b','392941','horn'],[/goblin|boggart|gobboc|golynn/i,6,'8eb854','483344','gob'],[/warforged|autognome|mechagnome|relicborn|manikin|geppettin|wechselkind|threadborn/i,7,'90a6b3','dda54d','metal'],[/leonin/i,8,'d2a160','9b4a24','fur'],[/lupin|worg|gnoll|shifter|werekin|wulven|canisar|curseborn|khenra|beastkin/i,9,'8f8887','47424f','fur'],[/tabaxi/i,10,'dfa665','834226','fur'],[/harengon|jerbeen|quickstep/i,11,'e1c6b2','b57566','bunny'],[/minotaur|tauren|bariaur/i,12,'935744','e0c282','horn'],[/aarakocra|aven$|raptor|harpy|gallus|luma|azureborn|feathren|pluvenn|jeholrak/i,13,'bf7642','f4c441','bird'],[/kenku|ravenfolk|corvum/i,14,'494459','8491ae','bird'],[/owlin|strig/i,15,'ccaa7d','734734','bird'],[/lizardfolk|yuan|naga|medusa|ankylier|manyhorn|limukin|seth/i,16,'65a577','e5b561','scale'],[/kobold/i,17,'c46e49','f9ce87','scale'],[/grung|nakudama|lotol/i,18,'68bc59','f6b74f','frog'],[/tortle/i,19,'779450','9c622e','shell'],[/loxodon/i,20,'8c98af','e9d7be','trunk'],[/giff/i,21,'948ba6','513a41','muzzle'],[/hadozee|bugbear/i,22,'bc8359','764129','fur'],[/thri|opteran|silkborn/i,23,'97aa52','f7c769','bug'],[/locathah|deepborn|sahuagin/i,24,'5daaba','f8ab55','fin'],[/pandaren|mapach|rakin/i,26,'ebe5d7','353342','fur'],[/vulp|kitsune|ratatosk|plagueborn/i,27,'d47a3e','fff3ce','fur'],[/bearfolk|hedge|erina/i,28,'a77558','573828','fur'],[/cervan|tarandus/i,30,'c18d5a','795036','horn'],[/plasmoid|ooze|ombrask|cnidaran/i,31,'51c8cc','adf8ea','gel'],[/gnome|halfling|kender|hobbit|kithkin/i,38,'e8ae84','af582c','small'],[/triton|water genasi|merfolk|siren|laneshi|simic/i,32,'61b3bc','26587b','fin'],[/fairy|faerie|aasimar|downcast/i,32,'fac69e','ecd670','wing'],[/firbolg|centaur/i,32,'b89586','934527','hoof'],[/mandrake|hederan|gnarlborn|mycelian|harvestborn/i,32,'86a565','498955','leaf'],[/goliath|giantkin|cyclopian/i,34,'b3a699','594b55','mark'],[/vampire|dhampir|reborn|changeling|disembodied|forsaken|shade|darakhul|graveborn|hollow|geleton|arisen|scourge/i,32,'c9bcc3','44374e','pale'],[/genasi|flamekin|rimekin|vedalken|duskling|etherean|snowborn/i,32,'87badd','bdeafa','aura']]
function profile(n){
let [,id,s,h,g]=groups.find(([re])=>re.test(n))||[0,32,'d99973','633d34','hair']
if(/Drow|Shadar|Duergar|Deep Gnome/.test(n)){s='827096';h='e8e4fd'}
if(/Fire Genasi|Flamekin/.test(n)){s='cc6746';h='ffae28'}
if(n=='Earth Genasi'){s='a08561';h='728257'}
if(n.includes('Sea Elf'))s='64bfae'
if(n=='Drow'){g='ear';id=3}
if(n=='Hobgoblin')s='b74637'
let human=[1,3,4,5,6,32,34,38].includes(id),tail=/scale|horn|fur|bunny|muzzle|hoof|fin/.test(g)||/Shifter|Simic/.test(n)
let custom={
'Human':['d79a70','693b2c'],'Kalashtar':['b77a56','26203c'],'Khoravar':['d39077','442134'],'Githyanki':['bec252','51282b'],'Githzerai':['a2a950','323039'],'Aasimar':['f3c69b','fff1a8'],'Eladrin':['dcae71','669949'],'High Elf':['efc2a4','f7cc5d'],'Wood Elf':['b47b57','64412b'],'Half-Elf':['d09a7a','684535'],'Astral Elf':['b59cd4','dbebfd'],'Shadar-kai':['a09aaa','262333'],'Half-Orc':['98a775','4e3432'],'Hobgoblin':['bf573b','38293c'],'Kender':['db9769','ce7439'],'Halfling':['daa276','6e4229'],'Gnome':['e7ab71','ba4223'],'Fairy':['e6b98a','ee888f'],'Faerie':['a897d3','593870'],'Bariaur':['b0754d','66432d'],'Dhampir':['d5bfbb','361d30'],'Reborn':['9aab9d','685459'],'Changeling':['ded9f5','e7e7ff'],'Hexblood':['aaa567','483650'],'Bugbear':['a75b3d','4b3024'],'Triton':['619eb9','23576b'],'Water Genasi':['6fbebd','224e81'],'Air Genasi':['93cde1','e1ecf6'],'Yuan-ti':['75915c','d3924b'],'Lizardfolk':['4c985b','bacc68'],'Satyr':['be7453','573024'],'Firbolg':['8b9fb4','994937'],'Ravenfolk':['4b3442','797888'],'Plasmoid':['5cc7e3','8bf4dc'],'Autognome':['af8244','64c7b6'],'Feral Tiefling':['b94d47','5b252d'],'Goblin':['7da945','393b2c'],'Flamekin':['d86436','ffdb59'],'Rimekin':['91c6dc','ceefff'],'Lorwyn Changeling':['b5b1cb','add795'],'Duskling':['626baa','d291b3'],'Vedalken':['6689b3','364269'],'Gith':['b3af79','794735'],'Shifter':['a8744e','4d2a2c'],'Verdan':['7fb16f','34362d']};
if(custom[n])[s,h]=custom[n];if(looks[n])[s,h]=looks[n].split(' ')
return {id,s,h,g,human,tail,small:/halfling|gnome|kender|goblin|kobold|grung|kithkin|fairy|hobbit|jerbeen/i.test(n),wings:/wing|bird/.test(g)||/Dracthyr|Gargoyle|winged|Hadozee|Opteran/.test(n)}
}
const styles=['Natural','Crop','Loose','High ponytail','Bob','Curls','Braids','Topknot','Waves','Side fringe','Mohawk','Low ponytail','Beard','Shaved']
const specials={scale:['Natural','Crown spikes','Brow band','Crest band'],bird:['Natural','Raised crest','Brow band'],metal:['Natural','Antennae','Brow band'],gel:['Natural','Droplets','Brow band'],fur:['Natural','Spiked tuft','Brow band'],bug:['Natural','Long feelers','Brow band']}
const rgb=h=>h.match(/../g).map(x=>parseInt(x,16)),tone=(c,f,b=0)=>rgb(c).map(v=>Math.max(0,Math.min(31,Math.round((v*f+b)*31/255))))
function palette(o){let [s,h,c,t]=[o.skin,o.hair,o.cloth,o.trim];return [[0,0,0],[3,3,5],tone(s,.58),tone(s,1),tone(s,.8,54),tone(h,.54),tone(h,1),tone(h,.86,53),tone(c,.47),tone(c,1),tone(c,.8,57),tone(t,.55),tone(t,1),tone(t,.82,57),[31,30,27],[7,7,10]]}
function preset(name='Dragonborn',body=0,job=7){
let p=profile(name);let style={'High Elf':3,'Wood Elf':6,'Half-Elf':9,'Kalashtar':7,'Shadar-kai':4,'Githzerai':13,'Githyanki':10,'Halfling':5,'Kender':7,'Lightfoot Halfling':2,'Reborn':6,'Changeling':13,'Dhampir':8,'Hobgoblin':10,'Goliath':13,'Firbolg':12,'Centaur':11,'Aasimar':2,'Hexblood':8,'Air Genasi':5,'Water Genasi':8,'Fire Genasi':10,'Earth Genasi':6,'Eladrin':11,'Khoravar':3,'Vedalken':13,'Human':0}[name]||0
return{name,body,job,skin:p.s,hair:p.h,cloth:dyes[job],trim:trim[job],detail:Number(looks[name]?.split(" ")[2]||style),tail:p.tail,wings:p.wings,variant:Number(looks[name]?.split(" ")[3]||0)}}
function head(o){
let p=profile(o.name),id=p.id
if(p.human&&o.detail)id=[0,32,33,36,37,40,41,42,43,44,45,46,47,34][o.detail]
else if(o.body)id=({32:33,1:1,3:37,4:36,34:46,38:42})[id]??id
else id=({1:35,3:3})[id]??id
return id}
function render(o,dir='front',frame=0){
let p=profile(o.name),g=p.g,F=dir=='front',N=F?64:32,A=Array(N*N).fill(0),back=dir=='north',side=['west','east'].includes(dir),step=frame==1?1:frame==2?-1:0,atk=frame==3,job=o.job,fem=o.body,small=p.small,dy=F?0:step?-1:0
const px=(x,y,c)=>{x=Math.round(x);y=Math.round(y);if(x>=0&&y>=0&&x<N&&y<N)A[y*N+x]=c}
function box(x,y,w,h,c){for(let a=0;a<w;a++)for(let b=0;b<h;b++)px(x+a,y+b,c)}
function line(x,y,u,v,c,r=0){let n=Math.max(1,Math.abs(x-u),Math.abs(y-v));for(let i=0;i<=n;i++)box(x+(u-x)*i/n-r,y+(v-y)*i/n-r,2*r+1,2*r+1,c)}
function art(id,x,y,w,h){
let [a,b,s]=atlas[id]
for(let v=0;v<h;v++)for(let u=0;u<w;u++){
let c=parseInt(s[Math.floor((v+.5)*b/h)*a+Math.floor((u+.5)*a/w)],16)
if(c)px(x+u,y+v,c)}}
let cx=N/2,base=N-2,H=F?(small?31:40):(small?11:14),y=base-H+dy,hh=F?23:14,hy=y-hh+(F?3:2),hx=cx-(atk&&side?2:0)
if(atk&&!side)hy+=back?-1:1
let hw=Math.min(F?29:18,Math.round(atlas[head(o)][0]*(F?.97:.59)))
let quad=/Centaur|Bariaur/.test(o.name),wing=o.wings&&p.wings
if(wing)for(let s of [-1,1]){
let size=F?25:14,root=F?8:4
for(let i=root;i<=size;i++){
let height=(size-i)*.9,top=y+Math.floor(height*.55)+(step==1?-1:0),x=cx+s*i
let span=Math.round(height*1.15)+2
box(x,top,1,span,1)
if(span>2){box(x,top+1,1,span-2,5);box(x,top+1,1,Math.max(1,Math.floor(span*.5)),6)
for(let k=0;k<3;k++){let z=top+1+Math.floor(k*span/3);if(z<top+span-1)px(x,z,k==0?14:7)}}}}
function tail(){
let s=side||F?1:back?-1:1,r=F?1:.5,col=g=='fur'?6:3
let points=g=='bunny'?[[0,0],[7,2],[10,1],[11,0],[10,-1]]:[[0,0],[10,4],[18,3],[22,-2],[24,-8]],v=y+H*.62
for(let w of [1,0])for(let k=0;k<4;k++){
let [x1,y1]=points[k],[x2,y2]=points[k+1]
line(cx+s*x1*r,v+y1*r,cx+s*x2*r,v+y2*r,w?1:k==3?(g=='fur'?7:3):col,(F?2:1)+w-(k>=2?1:0))}
}
if(o.tail&&p.tail&&!back)tail()
if(quad&&side){box(17,y+6,12,6,1);box(18,y+7,10,4,3);for(let i of [20,26])box(i,y+10,2,4-(step&&i==20?1:0),1)}
if(F){
box(cx-3,y-2,6,7,2);box(cx-2,y-2,4,6,3);let w=Math.round(atlas[48+job][0]*(fem?.95:1.07)*(small?.84:1))
art(48+job,cx-Math.floor(w/2),y,w,H)
if(quad){box(40,45,16,10,1);box(41,46,14,8,3);for(let i of [43,52])box(i,53,3,9,2)}
}else{
let w=side?4:fem?6:7,skirt=[2,3,4,7,8,10,11,12,13,15].includes(job),belt=y+Math.floor(H*.56)
if(skirt||job==9){box(cx-w,y+2,w*2,H-3,1);box(cx-w+1,y+2,w*2-2,H-4,job==7?11:8)}
for(let s of [-1,1]){
let x=cx+(side?step*2*s:s*2)-2,z=base-(step==s?2:0)
box(x,z-5,4,6,1);box(x+1,z-5,2,4,8);box(x+(side?0:1),z-1,3,1,15)
if(side)px(x-1,z,1)}
box(cx-w+1,y,w*2-2,H-4,1);box(cx-w+2,y,w*2-4,H-5,9)
box(cx-w+2,y+1,2,5,10);box(cx-w+1,belt,w*2-2,2,15)
if(!back)box(cx-1,belt,2,1,13);if(skirt){box(cx-w+1,belt+2,w*2-2,2,8);box(cx-w+2,belt+3,w*2-4,1,12)}
if(job==7&&back){box(cx-w+1,y+1,w*2-2,H-3,11);box(cx-w+2,y+2,w*2-4,H-5,12)}
if([0,8,9,13].includes(job)){line(cx-w+2,y,cx+2,belt,11);box(cx-3,belt,3,2,12);if(job==0){box(cx+1,belt-1,3,3,11);px(cx+2,belt,13);line(cx+3,belt,cx+3,belt-3,14)}}
if([3,5,7].includes(job)){box(cx-w+1,y+1,w*2-2,3,10);if(!back){box(cx-1,y+1,2,6,12);box(cx-2,y+2,4,1,13)}}
if([2,4,6,10,11,12,14,15].includes(job)){line(cx-w+1,y,cx,y+4,12);line(cx,y+4,cx+w-2,y,13);if(job==4)box(cx-3,y+2,2,2,12)}
if(job==1){box(cx-2,y+1,4,4,3);line(cx-3,y,cx+2,y+5,11)}
if(g=='shell'&&back){box(cx-4,y,8,9,1);box(cx-3,y+1,6,7,6);box(cx-2,y+3,4,3,5)}
for(let s of side?[1]:[-1,1]){
let x=side?cx+1:cx+(s<0?-w-1:w-3),dx=side?(atk?-4:step):0,z=y+6+(side?0:s*step)+(atk&&s==1?-2:0)
line(x+1,y+2,x+dx+1,z,1,1);line(x+1,y+2,x+dx+1,z,8)
box(x,y,4,4,1);box(x+1,y+1,2,2,[3,5,7].includes(job)?10:9)
box(x+dx,z-1,3,3,1);box(x+dx+1,z,1,1,3)}
if(back&&o.tail&&p.tail)tail()
}
let headId=head(o),index=headId+(side?64:back?112:0)
if(!atlas[index])index=headId
art(index,hx-Math.floor(hw/2),hy,hw,hh)
let r=F?2:1,D=o.detail
for(let s of side?[1]:[-1,1]){
let ex=hx+s*(Math.floor(hw/2)-r),ey=hy+Math.floor(hh*.55)
if(['ear','gob','tusk','fin'].includes(g)&&(D||g=='fin'||headId>31&&headId!=35&&headId!=36&&headId!=37)){
let l=g=='gob'?2:1;line(ex-s*r,ey,ex+l*s*r,ey-2*r,1,r-1);line(ex-s*r,ey+2*r,ex+l*s*r,ey-2*r,1,r-1);line(ex-s*r,ey+r,ex+s*r,ey,3,r-1)}
if(g=='tusk'&&D&&!back&&(!side||s==1)){let x=side?hx-Math.floor(hw/2)+2*r:hx+s*3*r-(F?2:1);line(x,hy+hh-r,x-s*r,hy+hh-3*r,1,r-1);line(x,hy+hh-r,x,hy+hh-3*r,14,r-1)}
if((g=='horn'&&D!=0)||(g=='scale'&&D==0&&headId==16)||o.variant==1){
let x=hx+s*3*r;line(x,hy+3*r,x+3*s*r,hy-r,1,r);line(x,hy+3*r,x+3*s*r,hy-r,7,r-1)}
if(g=='bug'||(g=='metal'&&D==1)){line(hx+s*r,hy+2*r,hx+s*4*r,hy-r,1);box(hx+s*4*r,hy-r,r,r,12)}
if(g=='leaf'||o.variant==2){line(ex,ey,ex+s*2*r,ey-3*r,5,r);line(ex,ey,ex+s*2*r,ey-3*r,7,r-1)}
}
if((!p.human&&D==1)||o.variant==3)for(let k=-1;k<=1;k++){let x=hx+k*3*r;line(x,hy+2*r,x+r,hy-r,1,r);line(x,hy+2*r,x+r,hy-r,7,r-1)}
if(!p.human&&D==2){line(hx-hw*.36,hy+hh*.33,hx+hw*.33,hy+hh*.33,11,r-1);box(hx-1,hy+hh*.33,2,2,13)}
if(g=='scale'&&D==3)box(hx-3*r,hy+3*r,6*r,r,12)
if(o.variant==4){line(hx-3*r,hy+hh*.51,hx+3*r,hy+hh*.51,11);box(hx-r,hy+hh*.5,2*r,r,13)}
if(g=='mark'&&!back){let x=hx+(side?0:2)*r;line(x,hy+hh*.25,x+r,hy+hh*.39,2);line(x+r,hy+hh*.39,x,hy+hh*.45,2)}
if(dir=='east')A=A.map((_,i)=>A[i^31])
return A}
