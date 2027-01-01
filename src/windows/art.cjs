const fs=require('fs')
const {sin,cos,exp,hypot,atan2,abs,max,min}=Math
const sizes=[16,20,24,32,40,48,64,96,128,256]
let dir=Buffer.alloc(6+sizes.length*16),items=[dir],offset=dir.length
dir[2]=1;dir[4]=sizes.length
for(let [i,n] of sizes.entries()){
 const stride=4*Math.ceil(n/32),b=Buffer.alloc(40+n*n*4+n*stride),h=6+i*16
 dir[h]=dir[h+1]=n%256;dir[h+4]=1;dir[h+6]=32;dir.writeInt32LE(b.length,h+8);dir.writeInt32LE(offset,h+12);offset+=b.length
 b[0]=40;b.writeInt32LE(n,4);b.writeInt32LE(2*n,8);b[12]=1;b[14]=32
 const loops=n<40?3:9,grid=n<64?6:3
 for(let j=0;j<n;j++)for(let i=0;i<n;i++){
  let idx=40+4*((n-1-j)*n+i),r=0,g=0,blue=0,c=0
  for(let l=0;l<grid;l++)for(let m=0;m<grid;m++){
   const x=(i+(l+.5)/grid)/n-.5,y=(j+(m+.5)/grid)/n-.5
   if(hypot(max(0,abs(x)-.255),max(0,abs(y)-.255))>.242)continue
   const t=atan2(y,x),d=hypot(x,y),tint=.5+.5*cos(t+.62)
   let v=0,glow=0
   for(let k=0;k<loops;k++){
    const a=k/(loops-1),delta=d-(.328+.048*a+.055*sin(3*t+3.6*a+.8)+.023*cos(5*t+2*a))
    v+=exp(-((delta/max(.006,.66/n))**2))*(k===0||k===loops-1?1.15:.58)
    glow+=exp(-((delta/.054)**2))*.29/loops
   }
   v+=glow
   let red=14+(260-149*tint)*v,green=13+(70+75*abs(tint*2-1))*v,bb=29+(34+235*tint)*v
   let num=n<32?1:2,step=num===1?.104:.071
   for(let k=-num;k<=num;k++){
    let radius=max(.021,.61/n),height=k===0?.133:abs(k)===1?.083:.037
    if(hypot(x-k*step,max(0,abs(y)-height+radius))<radius){
     red=255-74*max(0,k/num);green=145+40*abs(k/num);bb=188+67*k/num
    }
   }
   r+=min(255,red);g+=min(255,green);blue+=min(255,bb);c++
  }
  if(!c)b[40+n*n*4+(n-1-j)*stride+(i>>3)]|=128>>(i%8)
  if(c){b[idx]=blue/c;b[idx+1]=g/c;b[idx+2]=r/c;b[idx+3]=255*c/(grid*grid)}
 }
 items.push(b)
}
fs.writeFileSync('velora.ico',Buffer.concat(items))
