const {chromium}=require('playwright')
;(async()=>{
let browser=await chromium.launch({executablePath:'/usr/bin/google-chrome',args:['--no-sandbox']})
try{let p=await browser.newPage({viewport:{width:390,height:842}});p.on('pageerror',e=>console.log('error',e.message));p.setDefaultTimeout(4000)
await p.goto('file://'+process.cwd()+'/PokeDnD-Creator.html');await p.screenshot({path:'phone.png'})
await p.selectOption('#pick',{index:1});if(await p.isVisible('#tail')||await p.isVisible('#wings'))throw Error('Unexpected options');await p.click('#motion button:nth-child(3)');let [d]=await Promise.all([p.waitForEvent('download'),p.click('#download')]);await d.saveAs('orc.zip')
await p.selectOption('#race','Owlin');if(!await p.isVisible('#wings'))throw Error('Missing wings');await p.fill('#search','Dragonborn');await p.selectOption('#race','Dragonborn');await p.selectOption('#job','0');await p.uncheck('#tail');await p.selectOption('#detail','1');console.log(await p.evaluate(()=>[o,document.documentElement.scrollWidth]));await p.setViewportSize({width:1120,height:1000});await p.screenshot({path:'desktop.png'})
}finally{await browser.close()}})()
