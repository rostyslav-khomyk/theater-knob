import {createCanvas,GlobalFonts,loadImage} from '@napi-rs/canvas'
import {readFileSync,writeFileSync} from 'node:fs'
import {fileURLToPath} from 'node:url'
process.chdir(fileURLToPath(new URL('.',import.meta.url)))
for(const w of [600,800]) {
  for(const subset of ['latin','cyrillic']) {
    const file='node_modules/@fontsource/manrope/files/manrope-'+subset+'-'+w+'-normal.woff'
    if(!GlobalFonts.registerFromPath(file,subset+w)) throw Error(file)
  }
}
let result='#pragma once\n#include <cstdint>\nnamespace ink {\nstruct Stamp {int w,h;const unsigned char *data;};\n'
const store=(name,w,h,data)=>{
  result+='alignas(4) inline constexpr unsigned char '+name+'_bits[]={\n'
  for(let i=0;i<data.length;i+=64)result+=data.slice(i,i+64).join(',')+',\n'
  result+='};\ninline constexpr Stamp '+name+'={'+w+','+h+','+name+'_bits};\n'
}
function raster(name,canvas,mask=false){
  const {width:w,height:h}=canvas
  const p=canvas.getContext('2d').getImageData(0,0,w,h).data
  let a=[]
  for(let i=0;i<p.length;i+=4){
    if(mask){a.push(p[i+3]);continue}
    // Ordered dithering reduces visible bands on the real RGB565 glass.
    const delta=([0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5][(i/4%4)+4*(Math.floor(i/4/w)%4)]-7.5)*.45
    const channel=(j,m)=>Math.max(0,Math.min(255,p[i+j]+(p[i+j]>16?m*delta:0)))
    const v=((channel(0,1)&248)<<8)|((channel(1,.5)&252)<<3)|(channel(2,1)>>3)
    a.push(v>>8,v&255)
  }
  store(name,w,h,a)
}
async function icon(name,style='duotone'){
  const file='node_modules/@phosphor-icons/core/assets/'+style+'/'+name+'-'+style+'.svg'
  return loadImage(Buffer.from(readFileSync(file,'utf8').replace('viewBox=', 'width="256" height="256" viewBox=').replaceAll('currentColor','white').replaceAll('opacity="0.2"','opacity="0.33"')))
}
const icons='skip-forward skip-back shuffle repeat repeat-once vinyl-record music-notes monitor wall grid-four cooking-pot fork-knife storefront lightbulb-filament plug gear-six translate clock timer palette cube spiral speaker-high speaker-slash couch moon-stars chat-text film-slate fan lamp lamp-pendant equalizer power caret-left caret-right check sun sun-horizon play pause film-reel game-controller projector-screen television-simple arrow-left check-circle wifi-slash popcorn wind speaker-hifi play-pause lightbulb broadcast spinner-gap warning-circle arrow-right'.split(' ')
for(const name of icons){
  const src=await icon(name)
  for(const size of [26,38,72]){
    const c=createCanvas(size,size)
    c.getContext('2d').drawImage(src,0,0,size,size)
    raster(name.replaceAll('-','_')+size,c,true)
  }
}
// Precompute antialiased glyph masks and measured advances. Each face has a
// common baseline so changing the number on the dial never shifts its text.
result+='struct Font {int height;const unsigned char *width;const unsigned *offset;const unsigned char *pixels;};\n'
for(const [size,weight] of [[15,800],[18,600],[22,800],[29,800],[40,800],[66,600]]){
  let a=[],width=[],offset=[]
  let h=Math.ceil(size*1.42)
  // Match the compact two-byte UTF-8 repertoire in face.h.
  const range=(start,end)=>Array.from({length:end-start+1},(_,i)=>start+i)
  for(const code of [...range(32,126),...range(0x400,0x45f),0x490,0x491,0xb0,...range(0xc0,0xff)]){
    if((code>=0xc0 && code<=0xff && size>=40) || size===66 && !'0123456789:%-'.includes(String.fromCharCode(code))){
      width.push(0);offset.push(0);continue
    }
    let c=createCanvas(size*2,h),g=c.getContext('2d'),ch=String.fromCharCode(code)
    g.font=size+'px '+(code>=0x400?'cyrillic':'latin')+weight
    const w=Math.ceil(g.measureText(ch).width)
    width.push(w);offset.push(a.length)
    g.fillStyle='white';g.fillText(ch,0,Math.round(h/2+size*.35))
    const p=g.getImageData(0,0,w,h).data
    for(let i=3;i<p.length;i+=4)a.push(p[i])
  }
  store('glyph'+size,0,0,a)
  result+='inline constexpr unsigned char advance'+size+'[]={'+width+'};\ninline constexpr unsigned offset'+size+'[]={'+offset+'};\ninline constexpr Font f'+size+'={'+h+',advance'+size+',offset'+size+',glyph'+size+'_bits};\n'
}
const colors=['#68eddf','#83abff','#ffc379','#ff716b','#aba1ff','#ebf3ff']
for(let i=0;i<colors.length;i++){
  const c=createCanvas(162,162),g=c.getContext('2d')
  const grad=g.createRadialGradient(81,81,1,81,81,80)
  grad.addColorStop(0,colors[i]+'51');grad.addColorStop(.6,colors[i]+'29');grad.addColorStop(1,colors[i]+'00')
  g.fillStyle='#07090f';g.fillRect(0,0,162,162);g.fillStyle=grad;g.fillRect(0,0,162,162)
  raster('glow'+i,c)
}
result+='inline constexpr Stamp glows[]={glow0,glow1,glow2,glow3,glow4,glow5};\n'
// Four miniature panoramas. Screen silhouette encodes destination, while
// the foreground badge and palette identify the source.
for(let n=0;n<4;n++){
  const game=n%2,proj=n>=2
  const c=createCanvas(160,134),g=c.getContext('2d')
  const S=4,d=createCanvas(160*S,134*S),p=d.getContext('2d')
  p.scale(S,S)
  function rect(x,y,w,h,r,col){p.beginPath();p.roundRect(x,y,w,h,r);p.fillStyle=col;p.fill()}
  function disc(x,y,r,col){p.beginPath();p.arc(x,y,r,0,Math.PI*2);p.fillStyle=col;p.fill()}
  rect(0,0,160,134,0,'#07090f')
  let glow=p.createRadialGradient(80,67,10,80,67,80)
  glow.addColorStop(0,game?'#2046ca':'#126369');glow.addColorStop(1,'#07090f')
  rect(0,0,160,134,0,glow)
  const frame=proj?'#ffcd85':'#e0eeff'
  if(proj){
    rect(6,11,148,8,4,frame);rect(10,95,140,5,2,frame)
    rect(79,98,2,11,1,frame);disc(80,110,4,frame)
  }else{
    rect(17,21,126,79,9,frame);rect(50,105,60,4,2,frame)
  }
  p.save()
  p.beginPath();p.roundRect(proj?14:20,proj?19:24,proj?132:120,proj?76:73,proj?0:6);p.clip()
  let sky=p.createLinearGradient(0,20,0,95)
  const stops=game?['#13143d','#5144d4','#d483fd','#ffb695']:['#041e3d','#096c93','#40cfcb','#fff2ab']
  stops.forEach((v,i)=>sky.addColorStop(i/3,v))
  rect(0,0,160,110,0,sky)
  for(let j=0;j<58;j++)disc(14+j*37%134,20+(j*j*13)%37,j%4==0?.72:.4,'#ffffffaa')
  disc(108,65,15,game?'#ffcca3':'#fff4c4')
  for(let j=0;j<3;j++){
    const heights=[[71,49,61,44,55,72,67,75,60,46,67],[64,75,60,69,82,73,78,67,79,61,66],[72,66,79,85,80,88,82,79,75,86,62]][j]
    p.beginPath();p.moveTo(0,110);heights.forEach((y,i)=>p.lineTo(i*16,y));p.lineTo(160,110)
    p.fillStyle=(game?['#5539ac','#35246f','#17163e']:['#176484','#104660','#092239'])[j];p.fill()
  }
  p.restore()
  // Source badge floats clear of the display outline and the pull cord.
  disc(48,94,27,'#07090f');disc(48,94,23.5,game?'#4966fd':'#f1f7fe')
  const logo=await icon(game?'game-controller':'apple-logo','fill')
  const badge=createCanvas(160,160),b=badge.getContext('2d')
  b.drawImage(logo,0,0,160,160)
  if(!game){b.globalCompositeOperation='source-in';b.fillStyle='#09152a';b.fillRect(0,0,160,160)}
  const w=game?38:33
  p.drawImage(badge,48-w/2,94-w/2,w,w)
  g.drawImage(d,0,0,160,134)
  raster('scene'+n,c)
}
result+='inline constexpr Stamp scenes[]={scene0,scene1,scene2,scene3};\n}\n'
writeFileSync('../src/atlas.h',result)
