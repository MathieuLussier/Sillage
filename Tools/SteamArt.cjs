// Original Sillage library art. From the project root in PowerShell:
// npm install --prefix Local/SteamArt @resvg/resvg-js@2.6.2
// $env:NODE_PATH="$PWD/Local/SteamArt/node_modules"
// node Tools/SteamArt.cjs
// Only generate the local PNGs. Steam's per-account shortcut ID can change.
const {Resvg}=require('@resvg/resvg-js'),fs=require('node:fs')
const out='Livraison/Steam';fs.mkdirSync(out,{recursive:true})
let svg,seed
const rand=()=>((seed=(1664525*seed+1013904223)>>>0)/4294967296)
const add=s=>svg+=s
const path=(d,c,o=1)=>add('<path d="'+d+'" fill="'+c+'" opacity="'+o+'"/>')
const dot=(x,y,r,c,o=1)=>add('<circle cx="'+x+'" cy="'+y+'" r="'+r+'" fill="'+c+'" opacity="'+o+'"/>')
const start=(x,y,s=1)=>add('<g transform="translate('+x+' '+y+') scale('+s+')">'),end=()=>add('</g>')
const fill=id=>'url(#'+id+')'
function base(w,h){
seed=3687;svg='<svg xmlns="http://www.w3.org/2000/svg" width="'+w+'" height="'+h+'" viewBox="0 0 '+w+' '+h+'"><defs>'
for(const [name,colors] of Object.entries({sky:['#07122c','#16415d','#629399','#ffbe75','#e16c4d','#301f3a'],sun:['#fffacf','#ffd683'],gold:['#ffefa2','#fffcdf','#ffe4a0','#cd8136','#ffd992'],cloth:['#ff7144','#b4212b','#511125','#100f21'],metal:['#fff2b0','#91b1c3','#263854','#10182c'],shade:['#090e20','#070919'],glow:['#fff8ba','#ffa842'],veil:['#0a0e2000','#080c1bee','#070b18']})){
let rad=name=='glow',tag=rad?'radialGradient':'linearGradient'
add('<'+tag+' id="'+name+'" '+(rad?'':'x2="0%" y2="100%"')+'>')
colors.forEach((v,i)=>add('<stop offset="'+i/(colors.length-1)+'" stop-color="'+v.slice(0,7)+'" stop-opacity="'+(rad?1-i:v.length>7?parseInt(v.slice(7),16)/255:1)+'"/>'))
add('</'+tag+'>')
}
add('</defs>')
}
function save(name,z=1){
const res=new Resvg(svg+'</svg>',{font:{fontFiles:['Content/Type/Cinzel.ttf'],loadSystemFonts:false},fitTo:{mode:'zoom',value:z}})
fs.writeFileSync(out+'/'+name+'.png',res.render().asPng())
}
function flare(x,y,s){
start(x,y,s);path('M0 -1 L.11 -.11  .66 0 .11 .11 0 1 -.11 .11 -.66 0 -.11 -.11Z','#fff4bf');end()
}
function tree(x,y,h,c){
start(x,y,h/100);path('M-2 1L0 -102 2 1Z',c)
for(let i=0;i<12;i++){
let y=-99+i*7,w=(3+1.45*i)*(.8+.4*rand())
path('M0 '+y+'l'+w+' 18 -'+w*.65+' -4 4 6 -'+w+' -4 -'+w*.78+' 3 5 -6 -6 3Z',c)
}end()
}
function peak(x,y,w,h,c,snow){
start(x,y)
let p=[[0,0]]
function edge(x1,y1,x2,y2,n){
if(!n){p.push([x2,y2]);return}
let a=(x1+x2)*.5,b=(y1+y2)*.5+(rand()-.5)*(x2-x1)*.33
edge(x1,y1,a,b,n-1);edge(a,b,x2,y2,n-1)
}
edge(0,0,w*.52,-h,5);edge(w*.52,-h,w,0,5)
path('M'+p.join('L')+'Z',c)
for(let i=31;i<55;i+=2){
let a=p[i],b=p[i+2];path('M'+a+'L'+b+'l'+(-w*.1)+' '+h*(.15+rand()*.4)+'Z',snow,.38)
}
end()
}
function tower(x,y,w,h,dark){
start(x,y,w/30)
let a=h*30/w
start(0,-a)
path('M-14 '+a+'V0h28V'+a+'Z',dark)
path('M6 0h8V'+a+'H6Z','#fb9766',.4)
path('M-17 15V0H17V15L12 22H-12Z',dark)
path('M-20 0L-9 -19 -6 -20 0 -65 6 -20 10 -18 20 0Z','#182641')
path('M0 -65L6 -20 10 -18 20 0 14 0 3 -19Z','#ffd49a')
path('M0 -55v-22h1v22Z','#17253a')
path('M1 -77Q17 -82 33 -71Q20 -75 1 -68Z','#a53534')
for(let j=6;j<a*.8;j+=16)for(let i=-8;i<10;i+=8)if(rand()<.75)path('M'+i+' '+j+'l1 -3 1 3v6h-2Z','#ffcf73')
end();end()
}
function keep(x,y,s){
start(x,y,s)
path('M-275 110L-168 40 -129 33 -95 -8 -45 -18 63 -16 83 5 127 10 191 69 236 90Z','#273047')
path('M-156 41L-92 11 -28 22 20 5 116 23 154 78 193 157 244 219 282 490 -420 480 -270 187Z','#26374d');for(let i=0;i<37;i++){let x=rand()*305-151;tree(x,Math.abs(x)*.54+4,15+rand()*55,'#263348')}
for(let [x,y,w,h] of [[-73,8,21,76],[44,0,26,105],[-33,4,25,128],[2,0,37,157],[24,3,20,111],[-8,0,33,76],[66,13,17,56],[-51,7,20,54],[-98,24,15,35],[96,33,17,41]])tower(x,y,w,h,'#1c2c40')
path('M-78 0L-42 -27 -7 -12 47 -34 70 -12 95 1 110 52 -119 60Z','#1c2c40')
path('M-5 14V-4Q0 -20 5 -4V14Z','#ffb761')
for(let i=0;i<20;i++)dot(rand()*163-85,rand()*19-8,rand()*1.3,'#ffca75')
end()
}
function knight(x,y,s){
start(x,y,s)
const dark='#0a1225',lite='#ffda95',mid='#374563'
path('M-66 0L-61 -22 -45 -32 -41 -89 -24 -156 21 -150 49 -39 62 -9 53 -2 23 -4 10 -60 -5 -92 -22 -39 -22 -6Z',dark)
path('M-60 -23L-44 -33 -42 -91 -24 -153 -32 -87 -38 -78 -39 -32Z',lite)
path('M-42 -80L-26 -95 -33 -74 -43 -64Z',mid)
path('M-53 -224L-34 -250 0 -266 41 -246 59 -218 30 -167 44 -107 -33 -98 -45 -163Z',dark)
path('M-55 -211L-49 -182 -69 -138 -56 -123 -28 -169 -26 -224Z',dark)
path('M-54 -208L-49 -186 -65 -164 -70 -137 -57 -164 -41 -175Z',lite)
path('M-48 -168L-63 -154 -67 -138 -55 -139Z',mid)
path('M-26 -260L-34 -292 -25 -314 -5 -326 14 -318 25 -299 20 -253Z',dark)
path('M-29 -280L-37 -296 -29 -317 -5 -326 10 -319 -8 -319 -23 -302 -22 -282Z',lite)
path('M-19 -306L-4 -319 14 -309 18 -278 -10 -273Z',mid)
path('M-29 -299L-52 -319 -38 -284 -28 -279 -27 -261 -18 -268Z','#d98b50')
path('M-19 -297L-44 -306 -32 -291 -39 -288 -10 -286Z',dark)
path('M-37 -296L-25 -292 -34 -292Z','#fff8ae')
path('M5 -289L35 -327 27 -293 12 -273Z','#a76034')
path('M6 -288L35 -327 20 -300Z',lite)
path('M-24 -248Q-64 -252 -80 -210L-63 -200 -25 -214Z',fill('metal'))
path('M-79 -212L-61 -239 -34 -248 -55 -233 -69 -212 -44 -212 -63 -205Z',lite)
path('M-33 -255Q5 -275 35 -250C127 -253 160 -188 285 -220C245 -182 196 -189 161 -192C278 -156 309 -88 440 -119Q385 -84 299 -91L328 -78Q289 -75 243 -83C299 -39 374 -65 410 -49Q319 -50 261 -12L270 -27C216 -22 192 -44 141 -17L150 -31Q88 -4 12 -34L32 -39 -12 -51Q26 -143 -33 -255Z',fill('cloth'))
path('M-20 -248C102 -281 139 -190 278 -219Q188 -192 123 -218L30 -234Z','#ff8150')
path('M-2 -226Q64 -207 151 -131T317 -96Q185 -84 92 -167Z','#58122a')
path('M-6 -219Q16 -99 120 -39L66 -54 44 -81 57 -62 9 -84Z','#360f25')
path('M-23 -245Q97 -174 147 -164L101 -184 126 -181 59 -228Z','#a7252c')
path('M-31 -261L36 -257 63 -242 -7 -220 -36 -238Z','#971c2b')
path('M-35 -254L-7 -243 33 -249 -12 -235 -40 -248Z','#ff7041')
path('M-61 -136L-204 -4 -177 -13 -53 -124Z',fill('metal'))
path('M-61 -136L-204 -4 -90 -101Z','#fffad1')
path('M-102 -146L-70 -127 -51 -87 -52 -110 -80 -142Z','#e8ae54')
path('M-66 -143L-72 -131 -53 -119 -44 -133Z',dark)
dot(-73,-120,5,'#74f5e4')
end()
}
function scene(w,h,px,py,cx,cy,s){
base(w,h)
add('<rect width="100%" height="100%" fill="url(#sky)"/>')
dot(px,py-270*s,460*s,fill('glow'),.8)
for(let i=0;i<w/3;i++)dot(rand()*w,rand()*h*.53,rand()*1.4,'#fff4b8',rand()*.8)
dot(px,py-262*s,149*s,fill('sun'))
add('<circle cx="'+px+'" cy="'+(py-262*s)+'" r="'+163*s+'" fill="none" stroke="#ffefa3" opacity=".6" stroke-width="1.5"/>')
flare(px,py-425*s,17)
for(let i=0;i<35;i++){
let x=rand()*w,y=h*(.16+rand()*.39),r=60+rand()*260
path('M'+x+' '+y+'l'+r+' -9 -35 6 70 -2Z','#fff0b6',rand()*.55)
}
for(let i=0;i<2;i++)for(let x=-150;x<w;x+=115+rand()*150)
peak(x,h*.73,285+rand()*420,h*(.21+rand()*.23)-i*44,i?'#3f6375':'#72909a','#ffc98f')
for(let i=0;i<2;i++){
path('M0 '+h*.6+' L'+w+' '+h*.6+'V'+h+'H0Z','#709198',.3)
for(let x=0;x<w;x+=7)tree(x,h*.71+Math.sin(x*.011)*25,15+rand()*44,'#37566b')
}
keep(cx,cy,s*.86)
for(let i=0;i<12;i++){
let x=cx+s*(rand()*267-160),y=cy-s*(160+rand()*141),q=3+rand()*6
path('M'+x+' '+y+'q'+q+' 1 '+q+' '+q*.55+'q2 -6 '+q*1.4+' -6l-'+q*1.4+' 9Z','#142237')
}
path('M0 '+h*.87+'H'+w+'V'+h+'H0Z','#0a1829');for(let j=0;j<3;j++){
let col=['#2b4057','#152b42','#081427'][j]
for(let x=-10;x<w+20;x+=9+rand()*13){
let y=h*(.85+j*.084)+Math.sin(x*.013+j)*39
tree(x,y,45+rand()*100,col)
}
}
for(let side of [0,w])for(let i=0;i<10;i++)tree(side+(rand()-.5)*210,h*.94,143+rand()*h*.56,'#09182c')
path('M0 '+h+'L'+(px-490*s)+' '+(py+68*s)+'l180 -41 120 -7 60 -19 52 -16 92 4 152 29 110 38 400 142V'+h+'Z','#080f1d')
knight(px,py,s)
for(let i=0;i<160;i++){
let x=rand()*w,y=h*(.48+.51*rand()),r=1+rand()*2
dot(x,y,r*3,fill('glow'),.34)
path('M'+x+' '+y+'l'+r+' -'+r*2+'v'+r*2+'Z','#ffc057')
}
}
function logo(x,y,s){
start(x,y,s)
for(let k of [1,0]){
if(k)start(0,4)
add('<text x="0" y="0" text-anchor="middle" letter-spacing="4" font-size="152" font-family="Cinzel" fill="'+(k?'#040910':fill('gold'))+'" stroke="'+(k?'#040910':'#ffe59f')+'" stroke-width="'+(k?9:1)+'">SILLAGE</text>')
if(k)end()
}
for(let d of [-1,1]){
add('<g transform="scale('+d+' 1)">')
path('M23 32L318 34 23 36Z M18 -131L192 -118 56 -122Z','#ffd88a')
path('M8 -132L15 -154 47 -174 38 -151Z M19 -135L52 -154 43 -136Z','#e6b55d')
end()
}
path('M0 -208L11 -180 6 -158 0 -129 -6 -158 -11 -180Z M-31 -163L0 -148 31 -163 0 -138Z',fill('gold'))
path('M0 -197L5 -180 0 -155 -5 -180Z','#83e0da')
flare(0,34,20)
for(let x of [-253,253])flare(x,34,8)
end()
}
scene(1920,620,1370,548,972,391,1.04)
save('Sillage-Hero',2)
add('<linearGradient id="back"><stop stop-color="#040c1d" stop-opacity=".72"/><stop offset="1" stop-color="#081828" stop-opacity="0"/></linearGradient><rect width="935" height="620" fill="url(#back)"/>')
logo(393,460,.91);save('Sillage-Preview')
base(800,300);logo(400,232,1.06);save('Sillage-Logo',2)
scene(600,900,386,613,148,424,1.03)
add('<rect y="482" width="600" height="418" fill="url(#veil)"/>')
logo(300,786,.79)
save('Sillage-Poster',2)
scene(920,430,673,393,479,270,.78)
add('<linearGradient id="shadow"><stop stop-color="#040c1d"/><stop offset="1" stop-color="#081828" stop-opacity="0"/></linearGradient><rect width="550" height="430" fill="url(#shadow)"/>')
logo(227,279,.58);save('Sillage-Wide',2)
