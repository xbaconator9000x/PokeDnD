const adult=["......5555....../....55666655..../...5666666665.../..566667766665../..5c94444446cb../..b5b44444455b../.f453444444354f./.f353414414353f./..f2231331322f../..ff22333322ff../..88ff2222ff88../..898effffe898../.8899ee99ee9988./.f389eaaaee983f./.f2899aeee9982f./..f8999ee9998f../...89deeeed98.../...1ccd11dcc1.../...1566116651.../....111..111..../................","......5555....../....5b6666b5..../...5666666665.../..567666666765../..566766667665../..b6666666c66b../.f556666666655f./.f555666666555f./..155565555551../..115555555511../..881155551188../..898111111898../.18989999998988./.f3899aaaa9983f./.f289999999982f./..f8c999e99c8f../...b99d9de998.../...1cccb1ccc1.../...1165115611.../....111..111..../................","......55555...../....55666665..../...5c66666665.../..556666666655../..545446666965../..f44445566655../..f44442556555../..f44132555555../..f33132532551../...f2222232f1.../....ff2222511.../.....ff22118..../....8f2e9918..../....89e33888..../....8bf33f88..../....88f22f98..../.....88ffc8b..../.....819cc1...../.....156651...../......1111....../................","................/......5555....../....55666655..../...5666666665.../..566667746665../..bc94444446cb../.5153444444351../.f453444444354f./.f353414414353f./..f2231331322f../..ff22333322ff../..f8ff2222ff88../.f288effffe988../.f289ee99ee9f8../..f89aaaaae98f../...8999ee99f3f../...b899ee99f2f../...18d9eee11f.../....1c61111...../....11651......./.....111........","................/......5555....../....55666655..../...5666666665.../..566667746665../..bc94444446cb../.5153444444351../.f453444444354f./.f353414414353f./..f2231331322f../..ff22333322ff../..88ff2222ff8f../..8889ffffe982f./..819ee99ee982f./..f89aaaaae98f../..f3f99ee9998.../..f2f99ee998b.../...f18eeeed81.../.....11116c1..../.......15611..../........111.....","................/......5555....../....55656655..../...5666666665.../..567666666765../..b66766667665../..b6666666c66b../.f556666666655f./.f555666666555f./..155565565551../..115555555511../..f81155551188../.f288911111981../.f288999999888../..f899aaa9998f../...89999999f3f../...b899ee9ff2f../...b8988888ff.../....1c61111...../....11551......./.....111........","................/......5555....../....55666655..../...5666666665.../..567666666765../..b66766667665../..b6666666c66b../.f556666666655f./.f555666666555f./..155565565551../..115555555511../..88115555118f../..189911119882f./..888999999882f./..f8999aaa998f../..f3f99999998.../..f2ff99e998b.../...f188888981.../.....11116c1..../.......15511..../........111.....","................/......55555...../....55666665..../...5566666665.../..55666669665b../..544446666965../..f44445566655../..f44442555555../..f44132555555../..f33132532551../...f2222232f1.../....ff222251..../.....ff22118..../....89e99918..../....89f33898..../....8f33f998..../...58f22f9f81.../..1118ff988f5.../...151111c1551../....115.b1551.../..........11....","................/......55555...../....55666665..../...5566666665.../..55666669665b../..544446666965../..f44445566655../..f44442555555../..f44132555555../..f33132532551../...f2222232f1.../....ff222251..../.....ff22118..../....89ee9918..../....8a833f98..../....8fff33f8..../...1f89f22f81.../..155b89ff8f11../...555cb11511.../...15511..11..../....11.........."]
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
function palette(o){let [s,h,c,t]=[o.skin,o.hair,o.cloth,o.trim];return [[0,0,0],[3,3,5],tone(s,.76),tone(s,1),tone(s,.82,57),tone(h,.43),tone(h,1),tone(h,.86,53),tone(c,.39),tone(c,1),tone(c,.8,57),tone(t,.55),tone(t,1),tone(t,.82,57),[31,30,27],[7,7,10]]}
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
if(dir!='front')return field(o,dir,frame)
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
let fur=g=='fur',m=fur?[5,6,7]:[2,3,4]
function stamp(X,Y,t){t.split('/').forEach((row,j)=>[...row].forEach((v,i)=>{if(v!='.')px(X+i,Y+j,v==1?1:m[v-2])}))}
if(g=='bunny'){stamp(40,46,'..111../.14441./1444331/1433331/.13221./..111..');return}
stamp(37,44,'111..................' +
'/23311...............1'+
'/344331.............13'+
'/34443311..........131'+
'/333443331........1431'+
'/23334443311.....14321'+
'/22333444433111114321.'+
'/1223333444433333321..'+
'/.11223333333333321...'+
'/...11222333333221....'+
'/.....11122222211.....'+
'/........111111.......')
}
if(o.tail&&p.tail&&!back)tail()
if(quad&&side){box(17,y+6,12,6,1);box(18,y+7,10,4,3);for(let i of [20,26])box(i,y+10,2,4-(step&&i==20?1:0),1)}
if(F){
box(cx-3,y-2,6,7,2);box(cx-2,y-2,4,6,3);let w=Math.round(atlas[48+job][0]*(fem?.95:1.07)*(small?.84:1))
art(48+job,cx-Math.floor(w/2),y,w,H)
if(quad){box(40,45,16,10,1);box(41,46,14,8,3);for(let i of [43,52])box(i,53,3,9,2)}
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

const southHeads={
  8:'.11..11/1671167/1566766/1565334/1653443/1563213/1653e13/1563444/.1564e1/.1563ee/..15633/...1556/.....15',
  9:'11...../161..11/1761166/1566765/1565443/1633213/1563e13/.156344/.15ee41/..15eee/...1233/....122',
  10:'11...../131..11/1431163/1453363/1336343/1633213/1233e13/1633444/.123ee5/.16eeee/..12333/....122',
  11:'.11..../.131.../.141.11/.14f133/.123443/.133333/1333e13/1433e14/1233445/.13eeee/..12ee3/....122',
  12:'1....../1e1..11/1ee1166/.127676/..15656/1133213/1233e13/.123334/..12444/..14313/...1233/....122',
  13:'.....11/...1134/..13443/.143333/.133443/1333223/1233e17/.133e17/.123357/..12356/...1225/.....11',
  14:'.....11/...1134/..13443/.134333/.143332/1333222/1233e14/.123e15/.132155/..12215/...1215/.....11',
  15:'1.....1/161.116/1761666/1566634/1663444/1634ee3/1534e11/1634e11/1233446/.123345/..12343/....122',
  20:'....111/.111344/1344333/1433332/1332343/1323323/1233e14/1223e13/.123234/..1e123/..1e132/...1134/....123/.....12',
  21:'..11.../.133111/.121344/..13433/.133333/.132e13/.123e13/..13444/.143233/.132133/.1e3333/..12222',
  22:'...11.1/..16716/.166676/.156656/1165333/1366213/1233e13/.153332/.163344/.153e22/..15633/...1555',
  23:'.1...../..1..11/..11134/.134443/1333433/1112333/1711332/1611323/.111233/..13611/...1613/...11.1',
  24:'.....11/...1134/..13443/1.14333/1713334/1613e13/1713e13/1613334/.123444/..13422/...1233/....122',
  26:'.11..../1661111/1561344/.113443/.133333/1366533/156e133/156e134/.155341/.133444/..12333/....122',
  27:'11...../131..../1731.11/1761343/1533333/1333323/1233e13/1673e14/.167741/.167777/..12777/....122',
  28:'.111.../1334111/1561344/1213433/.133333/1333233/1233e13/1233e14/.133441/.123444/..12333/....122',
  30:'.1..1../.16161./..161../11.1134/1431333/.123343/..13e13/..13e14/..12334/...1341/...1234/....122',
  31:'.....11/...1134/..14744/.147433/.143333/1433333/1333213/1333113/1233334/.123444/..12337/....122',
  19:'....111/..11344/.134443/.143333/1332233/132ee13/132e113/1233334/.134424/.123444/..12233/....122',
  18:'.111.../13431../14ee111/13e1134/13e1133/1233333/1344323/.133333/.121111/.137777/..13777/....122',
  7:'....111/..11344/.134443/.143332/1334432/1221112/1327661/1325561/.123343/.132243/..13232/...1122'
 }
function field(o,dir,frame){
const p=profile(o.name),g=p.g,side=dir=='west'||dir=='east',back=dir=='north',step=frame==1?1:frame==2?-1:0,atk=frame==3,J=o.job,F=o.body,small=p.small
let a=Array(1024).fill(0),y=22+(small?2:0)+(step?1:0),x=16-(atk&&side?1:0)
const px=(x,y,c)=>{if(x>=0&&x<32&&y>=0&&y<32)a[y*32+x]=c}
function stamp(X,Y,s,map={}){
s.split('/').forEach((row,j)=>[...row].forEach((v,i)=>{if(v!='.')px(X+i,Y+j,map[v]??parseInt(v,16))}))}
let robe=[2,3,4,6,8,10,11,12,13,15].includes(J),plate=[3,5,7].includes(J),cape=[7,8,11].includes(J)
function tail(){
let m=g=='fur'?{2:5,3:6,4:7}:{}
if(g=='bunny'){stamp(side?20:19,y+3,'.11./1441/1331/.11.',m);return}
if(back){
stamp(14,y+3,'2332...../23432..../.23331..1/..1232131/....1111.',m)
if(step==1)stamp(21,y+5,'13/31')
}else{
let tx=side?19:19
stamp(tx,y+3,'12......./2331...../24332..../12343211./.12233321/...11111.',m)
stamp(tx+7,y+4,step==1?'.../..1/.13/131/21.':step==-1?'..1/.13/.31/131/21.':'.../..1/.13/131/21.',m)
}}
if(o.tail&&p.tail&&!back)tail()
if(o.wings&&p.wings)for(let s of [-1,1]){
for(let i=5;i<=11;i++)for(let j=0;j<=11-i;j++)px(16+s*i,y+1+j-(step==1?1:0),j==0||j==11-i?1:j==1?7:6)}
if(/Centaur|Bariaur/.test(o.name)&&side)stamp(18,y+2,'..11111./11344331/13333332/12222221/12.11.21/11....11')
let idx=(side?2:back?1:0),j=step?3+2*idx+(step==-1?1:0):idx
let rows=adult[j].split('/').slice(10+(step?1:0))
let garment=rows.map(row=>row.replaceAll('e',plate?'a':'9'))
if(small)garment.splice(5,2)
stamp(8,y-1,garment.join('/'))
let belt=y+4
if(!side){
 if(cape&&back)stamp(11,y,'1bcccccbb1/bcddddcccb/bcdcccbccb/bccbcccbcb/bccbcccbcb/bccccccccb/.bbbbbbbb.')
 else{
 let motif=['bc....bc/.bc..bd./..bc..b./.bbcccbb/.dcb.bdc','22333322/.344443./.b333b./..bcb...','cb....bc/.cdcbdc./..bccb../...d....','aaaddaaa/99bddb99/aaddddaa/99bddb99/..bddb..','cdb..bdc/.cdcbdc./..bdcb../...c....','aa9999aa/.8aaaa8./.988889./..9999..','bb....cc/.bc..cc./..bccc../...cb...','aaaddaab/9abddba9/9accdca9/89bccb98/.8bbbb8.','cb....../.cb...../..cb..../...cb...','8b....88/.8b..88./..8bb8../...b8...','b......b/.c....c./..cddc../...cc...','88....88/.bb..bb./..cccb../...dc...','bc....cb/.c....c./..bddb../...cc...','b......8/.b....8./..bc88../...b8...','...bb.../...c....','bc....../.bc...../..bc..../...bc...'][J]
 if(!back)stamp(12,y+1,motif)
 if(!small)stamp(13,belt+1,robe?'9ac9ca':'bbddbb')
 if(robe&&!small)stamp(12,belt+2,'89aaa998')
 if(J==0&&!back)stamp(12,belt,'bcb..bbd/bdb..bcb')
 }
 if(atk)stamp(back?9:19,y,'..88/.8aa/f339/f23f/.ff.')
}else{
 if(cape)stamp(18,y,'bb./bc1/bc1/bcc/bbc/.b1')
 if(J==0)stamp(12,y+3,'bcb/bdb/bbb')
 if(plate)stamp(15,y+1,'8aa/9a9/898')
 if(robe&&!small)stamp(13,belt+1,'89cc98/899998')
 if(atk)stamp(9,y+2,'.ff888/f339aa/f22888/.ff...')
}
if(F&&!side&&!back){px(12,y+3,8);px(19,y+3,8);px(15,y+1,13)};if(g=='shell'&&back)stamp(11,y,'.1111111./165777561/157666751/165555561/156666651/.1555551./..11111..')
if(back&&o.tail&&p.tail)tail()
let top=y-11+(atk?(back?-1:side?0:1):0)+(small?1:0)
let person=p.human,dragon=g=='scale',D=o.detail
if(person){
let skin=side?'....111111.../..1156666511./.15677766651./.567666666551/1566655556651/1565243325651/1553444432651/.124414443251/.234414443251/2344433343251/.23333333251./..22222221...':'....111111..../..1156666511../.156777766651./.567666666665./15666555556651/15523444432551/15244444444251/23241144114232/24341144114342/.233444444332./..2233333322../....222222....'
if(back)skin='....111111..../..1156666511../.156777766651./.567766666665./15666666666651/15666666666651/15666666666651/25665666656652/23566555566532/.225556655522./...11555511.../.....2222.....'
let left=x-7
let face=adult[idx].split('/').slice(0,11).map(t=>t.replace(/[bc9]/g,'5')).join('/')
stamp(x-8,top,face)

let style=D||({1:F?3:1,3:2,4:12,34:13,38:5}[p.id]|| (F?2:1))
if(style==13){
stamp(left,top,side?'....222222.../..2234444322./.23444444432./.344444444332/2344444444332/2344444444332/2333333333332':'....222222..../..2234444322../.234444444432./.344444444443./23444444444432/23444444444432/23333333333332')
if(back)stamp(left,top+7,'23333333333332/23333333333332/.223333333322./...22222222...')}
else if(!back)stamp(left+1,top+3,side?'55665666655/55..5566665/.....555566':'566677666665/55165.655655/1..5..5..1.1')
if([2,4,6,8,11].includes(style))for(let s of side?[1]:[-1,1])stamp(s==1?x+4:x-7,top+6,style==4?'565/565/651/51.':style==6?'561/151/561/151/561/151/561/11.':'561/561/565/655/565/551/51.')
if(style==5||style==8)stamp(left,top-1,'..111.11111.../.16771777761../1676766767761./15666566566551/15666555666551')
if([3,7,11].includes(style))stamp(x+(back?-2:4),top+(style==11?4:-2),'.111./16761/17665/15665/.1551/..51.')
if(style==9)stamp(left+2,top+3,'666777665/.6666655./..66551../..551....')
if(style==10)stamp(x-2,top-2,'..11./.1761/17661/15661/.1551')
if((g=='beard'||style==12)&&!back&&style!=13)stamp(x-(side?7:5),top+9,side?'55..51/675551/56651./1551..':'55......55/5655555565/.56677665./..556655../....55....')
if(!back){if(!side)stamp(x-4,top+7,'44144144/33133133');else stamp(x-3,top+7,'14/13')}
if(g=='ear'||g=='gob'||g=='tusk'||g=='fin'){
if(!side)stamp(x-8,top+6,'21./242/232/.22')
stamp(x+4,top+6,'..12/.242/2332/222.')}
if(g=='tusk'&&!back)stamp(x-(side?6:4),top+9,side?'..e./.2e2':'.e....e./.ee..ee.')
if(g=='horn'||g=='hoof')stamp(x-6,top-1,'11........11/171......171/1571....1751/.151....151.')
if(g=='mark'&&!back)stamp(x+1,top+3,'2./.2/2.')
}else if(dragon){
let face=side?'.........11111/....111117771./...134445751../..13443335111./.1333333333321/.132233332251./.13e13332111../1231133332321./344333322211../322332211...../23333221....../.222221.......':back?'.11........11./.171..11..171./.157113311751./.123344443321./12344333334421/.133323323331./12332344323321/.133323323331./..1233333321../...12233221.../....123321..../.....1221.....':'.11........11./.171......171./.157113311751./..1234444321../12343333334321/.133223322331./.13e113311e31./123e113311e321/.123344443321./..1342332431../...23333332.../....222222....'
stamp(x-7,top,face)
}else if(!side&&!back&&southHeads[p.id]){
 // Half rows meet at the field anchor between columns 15 and 16.
 const half=southHeads[p.id]
 stamp(x-7,top,half.split('/').map(row=>row+[...row].reverse().join('')).join('/'))
}else{
let idx=head(o)+(side?64:back?112:0),[w,h,s]=atlas[idx],W=Math.min(16,Math.round(w*.56)),H=12
for(let v=0;v<H;v++)for(let u=0;u<W;u++){
let k=parseInt(s[Math.floor((v+.5)*h/H)*w+Math.floor((u+.5)*w/W)],16)
if(k)px(x-Math.floor(W/2)+u,top+v,k)}}
if(g=='tusk'&&!back&&!side){stamp(x-4,top+9,'e......e/2e....e2')}
if(g=='leaf'||o.variant==2)stamp(x+3,top+1,'..55/.575/565./51..')
if(o.variant==1)stamp(x-6,top-2,'11........11/171......171/151......151')
if((!person&&D==1)||o.variant==3)stamp(x-4,top-2,!side&&!back?'...11.../.117711./17577571/15.55.51':'....1..../.1.171.1./171575171/151.5.151')
if(o.variant==4||(!person&&D==2))stamp(x-5,top+4,'bbccccccbb/....dd....')
if(g=='scale'&&D==3)stamp(x-2,top+2,'bcdcb/.bcb.')
if(small&&back&&cape&&step)stamp(step==1?12:17,30,'881/111')
return dir=='east'?a.map((_,k)=>a[k^31]):a}
