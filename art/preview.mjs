import {createCanvas,loadImage} from '@napi-rs/canvas'
import {writeFileSync} from 'node:fs'
import {fileURLToPath} from 'node:url'
process.chdir(fileURLToPath(new URL('.',import.meta.url)))
async function sheet(file,pages){
const canvas=createCanvas(1200,1200),c=canvas.getContext('2d')
c.fillStyle='#14171e';c.fillRect(0,0,1200,1200)
for(const [i,n] of pages.entries()){
  const x=200+400*(i%3),y=200+400*Math.floor(i/3)
  c.save()
  const bezel=c.createLinearGradient(x-142,y-152,x+152,y+134)
  ;['#16191f','#727882','#282c33','#111317','#545962','#222733'].forEach((col,j)=>bezel.addColorStop(j/5,col))
  for(const [r,v] of [[190,bezel],[186,'#030508'],[180,'#000000']]){
    c.fillStyle=v;c.beginPath();c.arc(x,y,r,0,Math.PI*2);c.fill()
  }
  c.clip();c.drawImage(await loadImage('generated/face-'+n+'.png'),x-180,y-180)
  c.restore()
}
writeFileSync(file,canvas.toBuffer('image/png'))
}
await sheet('../docs/preview.png',[0,3,17,6,8,12,10,18,16])
await sheet('../docs/settings.png',[88,89,90,92,93,95,96,98,99])
await sheet('../docs/playback.png',[74,75,76,78,79,80,81,82,84])
for(let i=0;i<6;i++)await sheet('generated/locale-'+i+'.png',Array.from({length:9},(_,j)=>20+i*9+j))
