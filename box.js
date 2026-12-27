/* Box breathing: the circle is a small moon, and the light inside the square is its tide.
   boxDraw(ctx,w,h,t,calm) is a pure function of t, in seconds since the first in-breath:
   -8..0 lead-in, 0..192 twelve rounds of in/hold/out/hold (4 s each), 192..200 ending.
   ctx must already be scaled so that w,h are CSS pixels. calm=true drops ripples and drift. */
const boxDraw=(()=>{
  const PI=Math.PI,TAU=PI*2,ROUNDS=12,SIDE=4,ROUND=16,END=ROUNDS*ROUND,LINES=12;
  const cl=x=>x<0?0:x>1?1:x,ss=(a,b,x)=>{x=cl((x-a)/(b-a));return x*x*(3-2*x)},mix=(a,b,k)=>a+(b-a)*k;
  const ink=a=>`rgba(224,160,104,${a<.0005?0:a.toFixed(4)})`;
  const WORDS=['In','Hold','Out','Hold'];
  // light in the vessel, 0 empty .. 1 full
  function level(t){
    if(t<=0||t>=END)return 0;
    const p=t%ROUND;
    return p<4?.5-.5*Math.cos(PI*p/4):p<8?1:p<12?.5+.5*Math.cos(PI*(p-8)/4):0;
  }
  // distance round the square in sides (0 = bottom left). Slows into each corner, never stops.
  const travel=t=>{const s=t/SIDE;return s-.5*Math.sin(TAU*s)/TAU};
  // point on a rounded square; whole numbers land on the middle of each corner
  function edge(s,x,y,a,r){
    s=((s%4)+4)%4;const q=Math.floor(s),L=a-2*r,A=PI*r/2,d=(s-q)*(L+A);let u,v;   // u along side, v inward
    if(d<A/2){const g=PI/4+d/r;u=r-r*Math.cos(g);v=r-r*Math.sin(g);}
    else if(d<A/2+L){u=r+d-A/2;v=0;}
    else{const g=(d-A/2-L)/r;u=a-r+r*Math.sin(g);v=r-r*Math.cos(g);}
    return q===0?[x+v,y+a-u]:q===1?[x+u,y+v]:q===2?[x+a-v,y+u]:[x+a-u,y+a-v];
  }
  function rr(c,x,y,w,h,r){c.beginPath();c.moveTo(x+r,y);c.arcTo(x+w,y,x+w,y+h,r);c.arcTo(x+w,y+h,x,y+h,r);c.arcTo(x,y+h,x,y,r);c.arcTo(x,y,x+w,y,r);c.closePath();}
  function glow(c,x,y,r,a){
    if(a<.002)return;const g=c.createRadialGradient(x,y,0,x,y,r);
    for(let i=0;i<=6;i++){const k=i/6;g.addColorStop(k,ink(a*Math.pow(1-k*k,2.4)));}   // soft shoulder, no visible rim
    c.fillStyle=g;c.fillRect(x-r,y-r,2*r,2*r);
  }
  // how strongly a chime is still sounding, and since when
  function chime(t){
    if(t<0||t>=END+SIDE)return null;const k=Math.min(ROUNDS*4,Math.floor(t/SIDE));if(k<0)return null;
    const age=t-k*SIDE;return{k,age,a:ss(0,.35,age)*Math.pow(1-cl(age/3.6),2)};
  }
  return function(c,w,h,t,calm){
    c.clearRect(0,0,w,h);if(t<=-8||t>=END+8)return;
    const fin=t-END,open=ss(0,6.5,fin),out=1-ss(2.6,7.8,fin),here=ss(-7.6,-3.6,t);
    const a=Math.round(Math.min(w*.72,h*.46,440)),x=Math.round((w-a)/2),y=Math.round(h*.47-a/2),r=a*.15,cx=x+a/2,cy=y+a/2,gap=.75;
    const L=level(t),bell=chime(t);
    const live=travel(Math.max(-5,Math.min(t,END)));
    // after the last round the square opens: the moon keeps its pace, slows, and rises over a wide, quiet sea
    const s=fin>0?live+.62*(1-Math.exp(-fin*.125/.62)):live;
    let [mx,my]=edge(s,x,y,a,r);if(fin>0)mx=mix(mx,cx,ss(0,6.8,fin));
    c.save();c.lineCap='round';c.lineJoin='round';

    // the room warms as the vessel fills
    glow(c,cx,cy,a*1.15,(.012+.105*L)*here*out);

    // the tide
    const ix=x+gap,iw=a-2*gap,iy=y+gap,low=.085,top=mix(low,.875,L)*iw,floor=y+a-gap;
    const spread=open*Math.max(0,Math.min((w-iw)/2+4,a*.7)),fall=open*Math.min(a*.62,h-floor),X0=ix-spread,XW=iw+2*spread,N=56;
    c.save();
    rr(c,X0,iy,XW,iw+fall*1.05,r-gap);c.clip();
    const breathe=calm?0:1,amp=a*mix(.0025,.0115,L)*breathe,pull=a*mix(.008,.042,L)*breathe*(1-open*.8);
    const lineY=(i,px)=>{
      const k=(i+1)/LINES,d=top*(1-Math.pow(1-k,1.32));       // gathers towards the surface, like a horizon
      const dx=(px-mx)/(a*.34),u=(px-ix)/iw;
      let v=d+k*pull*(Math.exp(-dx*dx)-.42);                   // leans up towards the moon
      v+=k*amp*(Math.sin(u*5.1+t*.52+i*.42)+.6*Math.sin(u*8.3-t*.37+i*.71));
      if(bell&&breathe){                                       // each chime sends one slow ring through it
        const far=Math.hypot(px-mx,(floor-d)-my)/a,z=(far-bell.age*.36)/.13;
        v+=a*.011*mix(.22,1,L)*bell.a*Math.exp(-z*z)*k;
      }
      return floor-v+fall*Math.pow(1-(i+1)/LINES,1.25);
    };
    const paths=[];
    for(let i=0;i<LINES;i++){const p=[];for(let j=0;j<=N;j++){const px=X0+XW*j/N;p.push(px,lineY(i,px));}paths.push(p);}
    const trace=p=>{c.beginPath();c.moveTo(p[0],p[1]);for(let j=2;j<p.length-2;j+=2)c.quadraticCurveTo(p[j],p[j+1],(p[j]+p[j+2])/2,(p[j+1]+p[j+3])/2);c.lineTo(p[p.length-2],p[p.length-1]);};
    const body=here*(1-ss(0,3.2,fin)),g=c.createLinearGradient(0,floor-top,0,floor);
    g.addColorStop(0,`rgba(206,122,66,${.46*body})`);g.addColorStop(.22,`rgba(178,90,48,${.32*body})`);g.addColorStop(.6,`rgba(140,60,36,${.20*body})`);g.addColorStop(1,`rgba(96,38,28,${.09*body})`);
    trace(paths[LINES-1]);c.lineTo(X0+XW,y+a);c.lineTo(X0,y+a);c.closePath();c.fillStyle=g;c.fill();
    // a soft pool of moonlight, then the lines: brighter beneath the moon, gone before they reach the walls
    if(open<1){const py=floor-top,pr=a*.62;c.save();c.clip();c.translate(mx,py);c.scale(.62,1);glow(c,0,0,pr,.20*mix(.35,1,L)*here*out*(1-open));c.restore();}
    const wallFade=c.createLinearGradient(X0,0,X0+XW,0);
    for(let q=0;q<=12;q++){const u=q/12,e=ss(0,.17,u)*ss(0,.17,1-u);wallFade.addColorStop(u,ink(e));}
    const dense=mix(.6,1,L),base=here*out*dense;
    for(let i=0;i<LINES;i++){
      // twelve lines, twelve rounds: each finished round leaves one more line lit
      const lit=ss(ROUND*(i+1)-3.5,ROUND*(i+1)+.5,t),face=i===LINES-1?1:0,k=(i+1)/LINES;
      trace(paths[i]);
      c.lineWidth=mix(.8,1.25,Math.max(lit,face));c.globalAlpha=base*Math.max(mix(.16,.52,lit),face*.60);c.strokeStyle=wallFade;c.stroke();
      const R=a*mix(.13,.36,k),shine=c.createLinearGradient(mx-R,0,mx+R,0);   // the path of light narrows with depth
      for(let q=0;q<=8;q++){const z=q/4-1;shine.addColorStop(q/8,`rgba(240,186,128,${Math.pow(1-z*z,2).toFixed(3)})`);}
      c.lineWidth=mix(1,1.7,k);c.globalAlpha=base*mix(.18,.80,k*k)*(1-.6*open);c.strokeStyle=shine;c.stroke();
    }
    c.globalAlpha=1;
    // quiet water behind the word
    const hush=(1-ss(0,1,fin))*ss(-4.4,-3.4,t);
    if(hush>0){c.globalCompositeOperation='destination-out';c.save();c.translate(cx,cy);c.scale(1,.46);glow(c,0,0,a*.40,.56*hush);c.restore();c.globalCompositeOperation='source-over';}
    c.restore();

    // the square itself, drawn once by hand during the lead-in
    const wall=(1-ss(0,3.6,fin)),drawn=ss(-7.4,-2.2,t);
    if(wall>0&&drawn>0){
      c.lineWidth=1.5;c.strokeStyle=ink(.30*wall);
      if(drawn>=1){rr(c,x,y,a,a,r);c.stroke();}
      else{c.beginPath();const n=120;for(let j=0;j<=n;j++){const p=edge(-1+4*drawn*(j/n-.5)+.5,x,y,a,r);j?c.lineTo(p[0],p[1]):c.moveTo(p[0],p[1]);}c.stroke();}
      // where the moon has just been
      const n=30,len=.95,on=(1-ss(0,1.6,fin))*ss(-4,-1,t);c.lineWidth=2;c.lineCap='butt';
      let p=edge(s-len,x,y,a,r);
      for(let j=1;j<=n;j++){const q=edge(s-len*(1-j/n),x,y,a,r);c.beginPath();c.moveTo(p[0],p[1]);c.lineTo(q[0],q[1]);c.strokeStyle=ink(.62*on*Math.pow(j/n,2.2));c.stroke();p=q;}
    }

    // the moon
    const m=ss(-5,-3,t)*(1-ss(2.2,6.8,fin)),b=bell&&!calm?bell.a:0,mr=Math.max(6.5,a*.029);
    if(m>0){
      glow(c,mx,my,mr*(5.2+2.6*b),(.30+.16*b)*m);
      c.beginPath();c.arc(mx,my,mr,0,TAU);c.fillStyle=`rgba(238,190,138,${m})`;c.fill();
    }

    // one word at a time; it turns over with the chime
    const size=Math.round(a*.135);c.font=`${size}px Averia, Georgia, serif`;c.textAlign='center';c.textBaseline='alphabetic';
    const say=(word,al)=>{if(al<=.004)return;
      c.globalAlpha=al*.92;c.fillStyle='#ebbf90';c.fillText(word,cx,cy+size*.33);c.globalAlpha=1;};
    if(t<.4)say('Ready',ss(-4.4,-3.4,t)*(1-ss(-.55,-.1,t)));
    const k=Math.floor((t+.6)/SIDE);
    for(let j=Math.max(0,k-1);j<=Math.min(ROUNDS*4-1,k);j++){const q=t-j*SIDE;say(WORDS[j%4],ss(-.12,.45,q)*(1-ss(3.4,3.9,q)));}
    c.restore();
  };
})();
