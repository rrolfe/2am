#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#define TAU 6.28318530718f
#define FOR(i,n) for(int i=0;i<(n);i++)
typedef struct{float r,g,b;} C;
static uint8_t P[512];static float VH,VW;
static uint64_t rs=88172645463325252ull;
static float rnd(){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return (rs>>40)/16777216.f;}
static inline float cl(float x){return x<0?0:x>1?1:x;}
static inline float ss(float a,float b,float x){x=cl((x-a)/(b-a));return x*x*(3-2*x);}
static inline float mix(float a,float b,float t){return a+(b-a)*t;}
static inline C cmix(C a,C b,float t){return (C){mix(a.r,b.r,t),mix(a.g,b.g,t),mix(a.b,b.b,t)};}
static inline C cmul(C a,float k){return (C){a.r*k,a.g*k,a.b*k};}
static inline C cadd(C a,C b){return (C){a.r+b.r,a.g+b.g,a.b+b.b};}
static inline float gr(int h,float x,float y,float z){h&=15;float u=h<8?x:y,v=h<4?y:((h==12||h==14)?x:z);return ((h&1)?-u:u)+((h&2)?-v:v);}
static inline int wr(int a,int p){a%=p;return a<0?a+p:a;}
static float pn(float x,float y,float z,int px,int py,int pz){
  int X=(int)floorf(x),Y=(int)floorf(y),Z=(int)floorf(z);float fx=x-X,fy=y-Y,fz=z-Z;
  int x0=wr(X,px),x1=wr(X+1,px),y0=wr(Y,py),y1=wr(Y+1,py),z0=wr(Z,pz),z1=wr(Z+1,pz);
  float u=fx*fx*fx*(fx*(fx*6-15)+10),v=fy*fy*fy*(fy*(fy*6-15)+10),w=fz*fz*fz*(fz*(fz*6-15)+10);
#define H(a,b,c) P[P[P[(a)&255]+((b)&255)]+((c)&255)]
  float a=mix(gr(H(x0,y0,z0),fx,fy,fz),gr(H(x1,y0,z0),fx-1,fy,fz),u);
  float b=mix(gr(H(x0,y1,z0),fx,fy-1,fz),gr(H(x1,y1,z0),fx-1,fy-1,fz),u);
  float c=mix(gr(H(x0,y0,z1),fx,fy,fz-1),gr(H(x1,y0,z1),fx-1,fy,fz-1),u);
  float d=mix(gr(H(x0,y1,z1),fx,fy-1,fz-1),gr(H(x1,y1,z1),fx-1,fy-1,fz-1),u);
  return mix(mix(a,b,v),mix(c,d,v),w);}
static float fbm(float x,float y,float z,int px,int py,int pz,int o){float s=0,a=.55f;FOR(i,o){s+=a*pn(x,y,z+i*7,px,py,pz>200?256:pz);x*=2;y*=2;px=px>=128?256:px*2;py=py>=128?256:py*2;a*=.5f;}return s;}
/* pz octave offset i*7 keeps periodicity because lattice z is wrapped */
static int W,H,rw,rh,sc;static float *B; /* render buffer */ static float *F; /* full buffer */
static float T; /*0..1*/
static const float SEC=60;
#define PIX(px_,py_,ww,hh) float mn=(ww<hh?ww:hh); float x=((px_)+.5f-ww*.5f)/mn,y=-((py_)+.5f-hh*.5f)/mn;

static float breath(float t){float p=fmodf(t*SEC,10.f);return p<4?.5f-.5f*cosf(M_PI*p/4):.5f+.5f*cosf(M_PI*(p-4)/6);}

/* ---------- sleep ---------- */
static float cloudd(float x,float y,float *w){
  float q=fbm(x,y,T*3,3,256,3,3),r=fbm(x+1.7f,y+9.2f,T*3+1,3,256,3,3);
  *w=q; return fbm(x+.9f*q,y+.9f*r,T*2,3,256,2,5);}
static float *rdg,*mwc;
static C s_sleep(float x,float y,float *mask,int ix,int iy){
  float hz=VH>VW?-.16f:-.05f; float e=y-hz; float sc_=VH>VW?1.f:.62f;
  float gx=x-.10f;float glow=expf(-(gx*gx*2.6f+(e-.02f)*(e-.02f)*9.f/(sc_*sc_)));
  C sky={0,0,0};float veil=0;if(e>rdg[ix*8]-.01f){sky=cmix((C){.030f,.0135f,.0105f},(C){.0028f,.0019f,.0030f},ss(-.05f,.85f*sc_,e));
  sky=cadd(sky,cmul((C){.115f,.047f,.021f},glow));
  float band=x*.80f-e*.62f+.30f; float mwn=mwc[iy*W+ix];
  float mw=expf(-band*band*16)*cl(.45f+1.5f*mwn)*ss(.0f,.35f,e);
  sky=cadd(sky,cmul((C){.034f,.019f,.019f},mw));
  veil=ss(.02f,.55f,fbm(x*1.1f+2*T,y*3.2f+4,T*2,2,256,2,4));sky=cadd(sky,cmul((C){.024f,.0105f,.0085f},veil*(.25f+1.4f*glow)));}
  C c=sky;float star=(1-.7f*veil)*ss(.02f,.22f,e);
  const int N=6;
  int L0=0;for(int L=N-1;L>=0;L--)if(e<rdg[ix*8+L]-.0022f){L0=L;break;}
  for(int L=L0;L<N;L++){float d=(float)L/(N-1);
    float f=mix(2.6f,.85f,d),amp=mix(.055f,.15f,d);
    float base=(-.03f-.70f*powf(d,1.15f))*sc_;
    float r=rdg[ix*8+L]; float m=ss(r+.0022f,r-.0022f,e);
    if(m<=0)continue; star*=1-m;
    float dep=(r-e)/sc_;
    C hill=cmix((C){.040f,.0165f,.0105f},(C){.0012f,.0008f,.0010f},powf(d,.55f));
    hill=cadd(hill,cmul((C){.050f,.020f,.010f},glow*(1-d)*.8f));
    /* fog pooled in the valley at this layer's foot */
    float per=3;float fx=x*mix(1.5f,.9f,d)+(L&1?-3.f:3.f)*T+L*1.3f;
    float w=fbm(fx,e*3.f+L*4,T*2,3,256,2,3);
    float fn=fbm(fx+.5f*w,e*4.2f+L*7+.4f*w,T*3,(int)per,256,3,5);
    float fog=ss(.015f,.21f,dep+.05f*fn)*ss(-.22f,.42f,fn+.10f);
    float fb=(1-.62f*d)*(.45f+1.1f*expf(-(x-.1f)*(x-.1f)*2.2f));
    hill=cadd(cmul(hill,1-.6f*fog),cmul(cmix((C){.120f,.052f,.030f},(C){.052f,.024f,.021f},d),fog*fb*.78f));
    c=cmix(c,hill,m);}
  *mask=star;return c;}
static void sleepinit(){rdg=malloc(W*8*4);mwc=malloc(W*(size_t)H*4);float sc_=VH>VW?1.f:.62f;const int N=6;
  for(int i=0;i<W;i++){PIX(i,0,W,H);(void)y;for(int L=0;L<N;L++){float d=(float)L/(N-1);float f=mix(2.6f,.85f,d),amp=mix(.055f,.15f,d);float base=(-.03f-.70f*powf(d,1.15f))*sc_;
    float n=fbm(x*f+L*13.7f+2,L*3.1f+.5f,.5f,256,256,256,4)+.10f*(1-d)*pn(x*f*9,L*5.f,.5f,256,256,256);
    float trees=d>.35f?.010f*d*fabsf(pn(x*70*(1.4f-d),L*2.3f,.5f,256,256,256))+.012f*d*fabsf(pn(x*31*(1.4f-d)+3,L*4.3f,.5f,256,256,256)):0;
    float r=base+amp*n*1.5f*sqrtf(sc_)+trees; rdg[i*8+L]=r;}}
  for(int j=0;j<H;j++)for(int i=0;i<W;i++){PIX(i,j,W,H);mwc[j*W+i]=fbm(x*2.2f+3,y*2.2f+5,.5f,256,256,256,6);}}
typedef struct{float x,y,b,ph,s,tw;int k;} St;static St st[2600];static int nst;
/* ---------- sea ---------- */
#define NW 40
static float wkx[NW],wkz[NW],wa[NW],wph[NW],wk[NW];static int wn[NW];static float wfr[NW];
static float Y0=.20f,mx=0.0f,my=.36f;
static C seasky(float x,float y){ /* screen-ish elevation above horizon */
  float e=y; float r2=(x-mx)*(x-mx)+(e-my)*(e-my),r=sqrtf(r2);
  C c=cmix((C){.050f,.021f,.012f},(C){.0045f,.0030f,.0045f},ss(0,.75f,e));
  float hz=fbm(x*1.3f+2*T,e*5.5f+3,T*2,2,256,2,4); /* haze streaks */
  float g=.13f*expf(-r*3.0f)+.42f*expf(-r2*95);
  float vis=1-.55f*ss(.02f,.40f,hz+.12f);
  c=cadd(c,cmul((C){1,.50f,.215f},g*(0.55f+.45f*vis)));
  c=cadd(c,cmul((C){.030f,.013f,.009f},ss(0,.5f,hz)*(.3f+2.f*expf(-r*2.5f))));
  float disc=ss(.0715f,.0675f,r); float mar=.80f+.55f*fbm(x*13+4,e*13+8,.3f,256,256,256,3);
  c=cmix(c,cmul((C){.80f,.43f,.205f},mar*(.80f+.2f*vis)),disc*(.75f+.25f*vis));
  return c;}
static C s_sea(float x,float y,float pxs){
  if(y>=Y0) return seasky(x,y-Y0);
  float dy=Y0-y; const float f=1.15f,h=1.f; float D=h/(dy+.0012f);
  float X=x*D,Z=f*D; float fz=D*D*f*pxs/h,fx=D*pxs;
  float sx=0,sz=0,lost=0;
  FOR(i,NW){float ph=wkx[i]*X+wkz[i]*Z-wfr[i]+wph[i];float a=(wkz[i]*fz)*(wkz[i]*fz)+(wkx[i]*fx)*(wkx[i]*fx);float at=expf(-a*.22f);
    float c=cosf(ph)*wa[i]*at;sx+=c*wkx[i];sz+=c*wkz[i];float l=wa[i]*wk[i];lost+=l*l*(1-at*at)*.5f;}
  float il=1/sqrtf(x*x+dy*dy+f*f);float dxr=x*il,dyr=-dy*il,dzr=f*il;
  float inn=1/sqrtf(1+sx*sx+sz*sz);float nx=-sx*inn,ny=inn,nz=-sz*inn;
  float dn=dxr*nx+dyr*ny+dzr*nz;if(dn>-.02f)dn=-.02f;
  float Rx=dxr-2*dn*nx,Ry=dyr-2*dn*ny,Rz=dzr-2*dn*nz;Ry=fabsf(Ry);if(Rz<.05f)Rz=.05f;
  float ex=Rx/Rz*f,ey=Ry/Rz*f;
  float ct=1+dn;float fr=.03f+.97f*ct*ct*ct*ct*ct;
  float s2=.0016f+lost*1.3f; float ax=ex-mx,ay=ey-my;
  float sp=expf(-(ax*ax*.9f+ay*ay*.35f)/(2*s2))*(.0042f/(s2+.0010f));
  float g=.10f*expf(-sqrtf(ax*ax+ay*ay)*2.4f);
  C c=cmix((C){.050f,.021f,.012f},(C){.0040f,.0028f,.0042f},ss(0,.75f,ey));
  c=cadd(c,cmul((C){1,.48f,.20f},g));c=cmul(c,fr*1.0f);
  c=cadd(c,cmul((C){1,.47f,.185f},sp*(.17f+fr*1.1f)));
  C deep={.0036f,.0026f,.0030f};c=cadd(c,deep);float cr=cl(-sz*1.6f+.1f);c=cadd(c,cmul((C){.046f,.020f,.0105f},cr*cr*expf(-ax*ax*.5f)*(.35f+.65f*expf(-x*x*5))));
  float fog=expf(-dy*42);return cmix(c,(C){.058f,.026f,.0145f},fog*.55f);}
/* ---------- silk ---------- */
static float silkh(float x,float y,float *m){
  float t=TAU*T;float a=x*2.2f+y*.55f+.3f,b=y*1.5f-x*.5f-.2f;
  a+=.70f*sinf(1.25f*b+t+.4f);b+=.60f*sinf(1.3f*a-t+1.9f);
  a+=.46f*sinf(2.2f*b+t+2.2f);b+=.36f*sinf(2.15f*a-t+4.f);
  a+=.26f*sinf(3.9f*b-2*t+.7f);b+=.19f*sinf(4.1f*a+t+2.9f);
  a+=.12f*sinf(7.1f*b+2*t);
  *m=sinf(a*.8f-b*.6f+1.2f); return sinf(a*3.6f+b*1.5f)*.34f+.20f*sinf(b*4.6f-a*1.7f+t)+.07f*sinf(a*8.3f+b*2.f-t);}
/* ---------- breathe ---------- */
static C s_breathe(float x,float y,float pxs){
  float br=breath(T);float r=sqrtf(x*x+y*y)+1e-5f,cx=x/r,cy=y/r;
  float R=.155f+.235f*br;float q=r/R;
  float n=pn(cx*1.15f+5,cy*1.15f+5,T*4+q*.35f,256,256,4)*.8f+pn(cx*2.1f+9,cy*2.1f+3,q*.7f-T*4+8,256,256,4)*.35f;
  float qq=q*(1+.19f*n*ss(0,.5f,q));
  float N=15; float u=qq*N; float fr=u-floorf(u+.5f); float idx=floorf(u+.5f);
  float grad=N/R*1.1f*pxs; float wd=.075f+.06f*(1-br); float ln=expf(-fr*fr/(2*(wd*wd+grad*grad*.16f)))*(wd/sqrtf(wd*wd+grad*grad*.16f));
  float env=ss(1.30f,.62f,qq)*ss(.02f,.32f,qq); float var=.45f+.55f*sinf(idx*2.4f+TAU*T*2+cx*1.5f);var=.25f+.75f*var*var;
  C in={.95f,.52f,.24f},out={.62f,.16f,.115f};C lc=cmix(in,out,ss(.15f,1.1f,qq));
  C c=cmul(lc,ln*env*var*(.23f+.15f*br));
  float core=expf(-q*q*5.5f)*(.15f+.21f*br),halo=expf(-q*1.55f)*(.030f+.060f*br);
  c=cadd(c,cmul((C){1,.50f,.21f},core));c=cadd(c,cmul((C){.80f,.22f,.13f},halo));
  c=cadd(c,(C){.0026f,.0014f,.0016f});return c;}
/* ---------- rain ---------- */
#define BS 4
static float *bg;static int bw,bh;
typedef struct{float x,y,r;C c;float mv,ph;} Bk;static Bk bk[140];static int nbk;
typedef struct{float x,y,r,ax;} Dr;static Dr dr[5200];static int ndr;
typedef struct{float x,y0,t0,r,v,w1,w2,p1,p2;} Sl;static Sl sl[64];static int nsl;
static float slx(Sl*s,float y){return s->x+s->w1*sinf(y*5.3f+s->p1)+s->w2*sinf(y*13.f+s->p2);}
static void mkbg(){
  #pragma omp parallel for schedule(dynamic,8)
  for(int j=0;j<bh;j++)for(int i=0;i<bw;i++){PIX(i,j,bw,bh);
    C c=cmix((C){.012f,.0062f,.0065f},(C){.0046f,.0032f,.0046f},ss(-.6f,.7f,y));
    FOR(k,nbk){Bk*b=&bk[k];float bx=b->x;float a=1;
      if(b->mv!=0){float p=T*fabsf(b->mv)+b->ph;p-=floorf(p);float span=VW*.5f+.35f;bx=b->mv>0?-span+2*span*p:span-2*span*p;}
      else a=.82f+.18f*sinf(TAU*T*(1+(k%4))+b->ph*TAU);
      float dx=(x-bx)/b->r,dy=(y-b->y)/b->r;float d2=dx*dx+dy*dy;if(d2>2.2f)continue;float d=sqrtf(d2);
      float v=ss(1.22f,.62f,d)*(.80f+.22f*d2)*a;c=cadd(c,cmul(b->c,v));}
    float*o=bg+3*(j*bw+i);o[0]=c.r;o[1]=c.g;o[2]=c.b;}}
static C sbg(float x,float y){float mn=bw<bh?bw:bh;float u=x*mn+bw*.5f-.5f,v=-y*mn+bh*.5f-.5f;if(u<0)u=0;if(v<0)v=0;if(u>bw-1.01f)u=bw-1.01f;if(v>bh-1.01f)v=bh-1.01f;
  int i=u,j=v;float a=u-i,b=v-j;float*p=bg+3*(j*bw+i),*q=p+3*bw;C c;float*o=&c.r;FOR(k,3)o[k]=mix(mix(p[k],p[k+3],a),mix(q[k],q[k+3],a),b);return c;}
static float *wet;/* clear path */
static void drop(float cx,float cy,float r,float el,float al){ /* lens drop on F */
  float mn=W<H?W:H;int x0=(cx-r*1.2f)*mn+W*.5f,x1=(cx+r*1.2f)*mn+W*.5f+1,y0=H*.5f-(cy+r*el*1.3f)*mn,y1=H*.5f-(cy-r*1.2f)*mn+1;
  if(x1<0||y1<0||x0>=W||y0>=H)return;if(x0<0)x0=0;if(y0<0)y0=0;if(x1>W-1)x1=W-1;if(y1>H-1)y1=H-1;float px=1/mn;
  for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++){PIX(i,j,W,H);float dx=(x-cx)/r,dy=(y-cy)/r;if(dy>0){dy/=el;dx*=1+.30f*dy*(el-1);}
    float d2=dx*dx+dy*dy;if(d2>1.35f)continue;float d=sqrtf(d2);float a=ss(1+1.2f*px/r,1-1.2f*px/r,d)*al;if(a<=0)continue;
    float k=.10f+.34f*d2*d;C c=sbg(cx-dx*(k+.06f),cy-dy*(k+.10f)+.04f);
    float ed=1-.72f*ss(.55f,1.02f,d);c=cmul(c,1.55f*ed);
    float hx=dx+.34f,hy=dy-.42f;float hl=expf(-(hx*hx+hy*hy)*17);c=cadd(c,cmul((C){.115f,.066f,.040f},hl));
    float*o=F+3*(j*W+i);o[0]=mix(o[0],c.r,a);o[1]=mix(o[1],c.g,a);o[2]=mix(o[2],c.b,a);}}
static void f_rain(){
  mkbg();
  #pragma omp parallel for
  for(int j=0;j<H;j++)for(int i=0;i<W;i++){PIX(i,j,W,H);C c=sbg(x,y);C c2=cadd(cadd(sbg(x+.03f,y),sbg(x-.03f,y)),cadd(sbg(x,y+.03f),sbg(x,y-.03f)));c=cadd(cmul(c,.4f),cmul(c2,.15f));float v=.84f+.12f*pn(x*7+3,y*7+3,.5f,256,256,256)+.10f*pn(x*41+3,y*41+3,.5f,256,256,256);float*o=F+3*(j*W+i);o[0]=c.r*v;o[1]=c.g*v;o[2]=c.b*v;}
  static float *age;if(!age)age=malloc(sizeof(float)*ndr);
  FOR(k,ndr)age[k]=1e9;
  /* sliders wipe static drops on their path; drops re-condense */
  FOR(s,nsl){Sl*q=&sl[s];FOR(k,ndr){Dr*d=&dr[k];float sx=slx(q,d->y);if(fabsf(sx-d->x)<q->r*1.15f+d->r*.6f){
      float tp=q->t0+(VH*.5f+.15f-d->y)/q->v;float a=T*SEC-tp;a-=floorf(a/SEC)*SEC;if(a<age[k])age[k]=a;}}}
  FOR(k,ndr){Dr*d=&dr[k];float g=age[k]>1e8?1:ss(3+d->ax*14,14+d->ax*34,age[k]);if(g<.12f)continue;drop(d->x,d->y,d->r*g,1.06f+d->ax*.12f,cl(g*1.6f));}
  FOR(s,nsl){Sl*q=&sl[s];float a=T*SEC-q->t0;a-=floorf(a/SEC)*SEC;float yy=VH*.5f+.15f-a*q->v;
    /* stick-slip wobble */ 
    float yh=yy+.018f*sinf(yy*21+q->p1);
    for(int b=1;b<70;b++){float by=ceilf((yh)/.021f)*.021f+b*.021f;if(by>VH*.5f+.1f)break;float age2=(by-yh)/q->v;float jit=sinf(by*431.f+q->p2);
      float br=q->r*(.40f+.16f*jit)*expf(-age2/5.5f);if(br<.0022f)break;drop(slx(q,by)+q->r*.13f*sinf(by*913.f),by+.004f*jit,br,1.15f,cl(br/.004f-.4f));}
    if(yh>-VH*.5f-.2f)drop(slx(q,yh),yh,q->r,1.65f,1);}}
/* ---------- fire: charred logs in a brick hearth. World units = screen units on the plane z=0;
   the hearth floor meets that plane FB above the bottom of the frame. The set is ray-marched once
   (fireinit) and relit every frame, so only light, embers and flames move. ---------- */
#define FB .27f
typedef struct{float x,y,z;} V3;
typedef struct{V3 a,b;float r;} Lg;
static const Lg lg[4]={{{-.40f,.092f,-.13f},{.37f,.098f,-.17f},.088f},{{-.33f,.076f,.13f},{.42f,.070f,.07f},.074f},{{-.27f,.205f,.21f},{.17f,.245f,-.20f},.060f},{{.33f,.190f,.17f},{.05f,.215f,-.16f},.043f}};
typedef struct{C alb;float l[3],em,ph,z;} Fp;static Fp *fp;
static V3 vs(V3 a,V3 b){return (V3){a.x-b.x,a.y-b.y,a.z-b.z};}
static V3 va(V3 a,V3 b,float k){return (V3){a.x+b.x*k,a.y+b.y*k,a.z+b.z*k};}
static float vd(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V3 vn(V3 a){float k=1/sqrtf(vd(a,a)+1e-12f);return (V3){a.x*k,a.y*k,a.z*k};}
static V3 vx(V3 a,V3 b){return (V3){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static float n3(float x,float y,float z){return pn(x+40,y+40,z+40,256,256,256);}
/* cylinder coordinates of p on log i: u along, rad out, th round */
static void lcoord(int i,V3 p,float*u,float*len,float*rad,float*th){V3 d=vs(lg[i].b,lg[i].a);*len=sqrtf(vd(d,d));d=vn(d);V3 q=vs(p,lg[i].a);*u=vd(q,d);V3 e=va(q,d,-*u);*rad=sqrtf(vd(e,e));V3 s=vn(vx(d,(V3){0,1,0})),w=vx(s,d);*th=atan2f(vd(e,s),vd(e,w));}
static float bark(int i,float u,float th){ /* long furrows broken by cross cracks */
  float a=cosf(th),b=sinf(th),s=i*7.3f;
  float f=n3(a*4.2f+s,b*4.2f,u*5+s),g=n3(a*9+s,b*9,u*17+s),k=n3(a*2.2f+s,b*2.2f,u*3.0f);
  return .010f*k-.011f*expf(-f*f*45)-.0045f*expf(-g*g*40);}
static float dlog_(int i,V3 p){float u,l,r,th;lcoord(i,p,&u,&l,&r,&th);float R=lg[i].r;
  float dr=r-R,du=fmaxf(-u,u-l);if(dr>.05f||du>.05f)return sqrtf(fmaxf(dr,0)*fmaxf(dr,0)+fmaxf(du,0)*fmaxf(du,0))-.012f;
  dr-=bark(i,u,th)*(du>-.01f?.5f:1);du+=.012f*n3(p.x*22,p.y*22,p.z*22+i);
  float x=dr+.012f,y=du+.012f;return fminf(fmaxf(x,y),0)+sqrtf(fmaxf(x,0)*fmaxf(x,0)+fmaxf(y,0)*fmaxf(y,0))-.012f;}
static float coals(float x,float z){ /* rounded lumps, heaped under the logs */
  float best=9;float fq=25;float px=x*fq+50,pz=z*fq+50;int ix=floorf(px),iz=floorf(pz);
  for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++){int h=P[P[(ix+a)&255]+((iz+b)&255)];float ox=ix+a+.5f+.35f*sinf(h*1.7f)-px,oz=iz+b+.5f+.35f*cosf(h*2.3f)-pz;float R=.50f+.28f*sinf(h*3.1f);float d=(ox*ox+oz*oz)/(R*R);if(d<best)best=d;}
  float heap=ss(.50f,.12f,fabsf(x))*ss(.36f,.10f,fabsf(z));return heap*(.012f+.026f*sqrtf(fmaxf(1-best,0))+.016f*n3(x*31,z*31,8)+.010f*n3(x*62,z*62,4))+.006f*n3(x*30,z*30,2)+.004f*n3(x*9,z*9,5);}
static float fmap(V3 p,int*id){float d=(p.y-(p.y<.08f?coals(p.x,p.z):.045f))*.7f;*id=0;FOR(i,4){float e=dlog_(i,p)*.8f;if(e<d){d=e;*id=i+1;}}float w=p.z+.46f;if(w<d){d=w;*id=9;}return d;}
static void fireinit(){fp=calloc(rw*(size_t)rh,sizeof(Fp));
  static const V3 li[3]={{-.17f,.42f,-.02f},{.14f,.46f,-.03f},{0,.30f,.34f}};
  #pragma omp parallel for schedule(dynamic,4)
  for(int j=0;j<rh;j++)for(int i=0;i<rw;i++){Fp*O=&fp[j*rw+i];FOR(sm,4){Fp o_,*o=&o_;PIX(i+(sm&1)*.5f-.25f,j+(sm>>1)*.5f-.25f,rw,rh);float Y=y+VH*.5f-FB;
    V3 ro={0,.95f,3.4f},rd=vn(vs((V3){x,Y,0},ro));float t=2.6f;int id=0;V3 p=ro;
    FOR(k,220){p=va(ro,rd,t);float d=fmap(p,&id);if(d<.0004f)break;t+=d;if(t>7)break;}
    float e=.0012f;int q;V3 n={fmap(va(p,(V3){1,0,0},e),&q)-fmap(va(p,(V3){1,0,0},-e),&q),fmap(va(p,(V3){0,1,0},e),&q)-fmap(va(p,(V3){0,1,0},-e),&q),fmap(va(p,(V3){0,0,1},e),&q)-fmap(va(p,(V3){0,0,1},-e),&q)};n=vn(n);
    float ao=cl(.25f+.75f*fmap(va(p,n,.035f),&q)/.026f)*cl(.35f+.65f*fmap(va(p,n,.10f),&q)/.075f);
    int end=0;o->z=p.z;o->em=0;o->ph=n3(p.x*7,p.y*7,p.z*7)*3;
    if(id>=1&&id<=4){int L=id-1;float u,l,r,th;lcoord(L,p,&u,&l,&r,&th);float R=lg[L].r;float edge=fminf(u,l-u);
      if(edge<.010f&&r<R*.93f){end=1; /* sawn end: growth rings, charred rim */
        float w=r/R+.05f*n3(p.x*20,p.y*20,p.z*20);float ring=.5f+.5f*sinf(w*46);float sp=n3(cosf(th)*3,sinf(th)*3,7+L);
        o->alb=cmul((C){1.0f,.53f,.27f},(.50f+.38f*ring)*(1-.75f*ss(.62f,.95f,w))*(1-.6f*expf(-sp*sp*300)*ss(.1f,.4f,w)));}
      else {float bk=bark(L,u,th);float k=ss(-.016f,.006f,bk);float ash=ss(.10f,.45f,n3(p.x*11,p.y*14,p.z*11+L*3)+.35f*n.y-.1f);
        o->alb=cmix((C){.030f,.018f,.014f},(C){.125f,.072f,.050f},k);o->alb=cmix(o->alb,(C){.25f,.185f,.150f},ash*k*.45f);
        /* embers: on the undersides and where logs meet, eaten in from the edges */
        float un=ss(.15f,-.75f,n.y),near=9;FOR(m,4)if(m!=L)near=fminf(near,dlog_(m,p));float ht=.80f*un+1.0f*ss(.045f,.004f,near)+.55f*ss(.05f,.0f,edge)*ss(.2f,-.3f,n.y);
        float nn=n3(p.x*9,p.y*13,p.z*9)*1.35f+.35f*n3(p.x*27,p.y*27,p.z*27);
        o->em=ss(.35f,1.30f,ht+nn*.9f)*(.55f+.55f*(1-k));}}
    else if(id==0){float hp=coals(p.x,p.z);float hot=ss(.46f,.10f,fabsf(p.x-.03f))*ss(.36f,.08f,fabsf(p.z-.03f));float nn=n3(p.x*8,p.z*8,3);
      o->alb=cmix((C){.085f,.058f,.046f},(C){.030f,.018f,.014f},ss(.012f,.03f,hp));o->alb=cmul(o->alb,.9f+.35f*n3(p.x*34,p.z*34,1));
      o->em=hot*ss(.20f,.95f,hot+nn*.9f)*(.40f+.80f*ss(.95f,.35f,n.y))*ss(.010f,.022f,hp)*ss(-.22f,.30f,n3(p.x*30,p.y*30,p.z*30)+.6f*n3(p.x*70,p.y*70,p.z*70))*1.15f;}
    else { /* brick back wall */
      float bh_=.088f,bw_=.225f;float row=floorf(p.y/bh_);float bx=p.x/bw_+.5f*(((int)row)&1)+.13f;float ci=floorf(bx);float ex=fminf(bx-ci,1-bx+ci)*bw_,ey=fminf(p.y/bh_-row,1-p.y/bh_+row)*bh_;
      float ed=fminf(ex,ey)+.0025f*n3(p.x*45,p.y*45,1);float m=ss(.0015f,.0110f,ed);int h=P[P[((int)ci+20)&255]+(((int)row+20)&255)];
      float v=.80f+.13f*sinf(h*1.3f)+.22f*n3(p.x*24,p.y*24,h);C b=cmul((C){.088f,.043f,.030f},v);b=cmul(b,.45f+.55f*ss(.1f,.9f,p.y));/* soot low down */
      o->alb=cmix((C){.034f,.019f,.014f},b,m);float s=ss(.0025f,.010f,ed);n.y+=(1-s)*((p.y/bh_-row)<.5f?-.28f:.28f);n=vn(n);}
    FOR(k,3){V3 L=vs(li[k],p);float d2=vd(L,L);L=vn(L);float df=vd(n,L);df=id==9||id==0?cl(df*.85f+.15f):cl(df*.8f+.2f)*cl(df*.8f+.2f)*1.15f;o->l[k]=df*ao/(d2+.055f)*(k==2?.05f:.13f);}
    if(end)o->l[2]+=.045f*ao;
    O->alb=cadd(O->alb,cmul(o->alb,.25f));FOR(k,3)O->l[k]+=o->l[k]*.25f;O->em+=o->em*.25f;O->z+=o->z*.25f;O->ph+=o->ph*.25f;}
  }}
static float flame(float x,float Y,int layer,float *heat){ /* a few soft tongues that lean, stretch and settle */
  static const float cx[2][5]={{-.215f,-.095f,.030f,.150f,.265f},{-.150f,.075f,.205f,9,9}},ht[2][5]={{.29f,.41f,.47f,.37f,.25f},{.20f,.25f,.16f,0,0}},wd[2][5]={{.082f,.112f,.120f,.104f,.076f},{.050f,.058f,.044f,0,0}};
  float t=T,b0=layer?.10f:.085f,h=Y-b0;if(h<-.06f||h>.72f||fabsf(x)>.5f)return 0;float up=ss(0,.45f,h);
  float w1=fbm(x*2.2f+4+layer*20,h*2.1f-t*32,t*8,256,32,8,3),w2=pn(x*7+9,h*5.5f-t*96+layer*5,t*16,256,96,16);
  float xx=x+.21f*w1*up+.030f*w2*ss(0,.2f,h);float s=0,ps=0;
  FOR(k,layer?3:5){float a=k*1.9f+layer*3;float br=1+.17f*sinf(TAU*t*(5+k)+a)+.12f*sinf(TAU*t*(11+2*k)+a*2)+.22f*pn(k*3.7f+.5f,t*16,.5f+layer,256,16,256);
    float H_=ht[layer][k]*br,p=h/H_;if(p>1.25f)continue;float q=cl(p);float w=wd[layer][k]*(.62f+.75f*q*(1-q))*powf(1-q+.001f,.62f)+.004f;
    float dx=(xx-cx[layer][k]-.02f*sinf(TAU*t*(3+k)+a)*up)/w;float v=expf(-dx*dx*1.25f)*ss(1.18f,.35f,p)*ss(-.05f,.055f,h+.02f*w2);
    s=1-(1-s)*(1-v*.93f);ps+=v*(1-q);}
  float er=fbm(xx*7+2,h*4.2f-t*64,t*8+3,256,64,8,3);s*=1-.55f*cl(.5f+er*1.6f)*ss(.02f,.42f,h);
  *heat=ps/(s+.25f);return s;}
static C s_fire(float x,float y,float bot,int ix,int iy){
  Fp*f=&fp[iy*rw+ix];float t=T,Y=y-bot-FB;
  float g=1+.05f*sinf(TAU*t*17+1)+.045f*sinf(TAU*t*29)+.10f*pn(t*32,.5f,.5f,32,256,256);
  float l0=g+.10f*pn(t*24,3.5f,.5f,24,256,256),l1=g+.10f*pn(t*24,7.5f,.5f,24,256,256);
  C lc=(C){1.0f,.40f,.115f};C c=cmul((C){f->alb.r*lc.r,f->alb.g*lc.g,f->alb.b*lc.b},(f->l[0]*l0+f->l[1]*l1+f->l[2]*g)*1.15f);
  float pu=.72f+.28f*sinf(TAU*(t*7+f->ph))*.8f+.12f*sinf(TAU*(t*4-f->ph*.7f));float e=f->em*pu;
  c=cadd(c,cadd(cmul((C){.52f,.085f,.012f},e*.85f),cmul((C){.35f,.17f,.030f},e*e*e*.8f)));
  FOR(L,2){float occ=L?1:ss(.03f,-.05f,f->z);if(occ<=0)continue;float ht=0;float s=flame(x,Y,L,&ht)*occ*(L?.55f:1);if(s<=0)continue;
    float v=s*s*(1.35f-.35f*s),co=ss(.35f,.95f,s)*cl(ht*1.15f);
    c=cmul(c,1-.55f*v);c=cadd(c,cmul((C){.66f,.165f,.022f},v*.62f));c=cadd(c,cmul((C){.62f,.36f,.085f},co*co*.60f));}
  float gx=x,gy=Y-.24f;c=cadd(c,cmul((C){.070f,.0165f,.0048f},g*expf(-(gx*gx*5.f+gy*gy*4.2f))));
  return cadd(c,(C){.0026f,.0013f,.0011f});}
typedef struct{float x,ph,s,a,f,b;int k,n;} Sp;static Sp spk[90];
static void splat(float cx,float cy,float r,C c){float mn=W<H?W:H;float X=cx*mn+W*.5f-.5f,Y=H*.5f-cy*mn-.5f;float R=r*3.2f+1;
  for(int j=(int)(Y-R);j<=Y+R+1;j++)for(int i=(int)(X-R);i<=X+R+1;i++){if(i<0||j<0||i>=W||j>=H)continue;float dx=i-X,dy=j-Y;float g=expf(-(dx*dx+dy*dy)/(2*r*r));float*o=F+3*(j*W+i);o[0]+=c.r*g;o[1]+=c.g*g;o[2]+=c.b*g;}}

int main(int ac,char**av){
  const char*S=av[1];W=atoi(av[2]);H=atoi(av[3]);int nf=atoi(av[4]),f0=atoi(av[5]),f1=atoi(av[6]),step=ac>7?atoi(av[7]):1;
  FOR(i,256)P[i]=i;for(int i=255;i>0;i--){int j=rnd()*(i+1);uint8_t t=P[i];P[i]=P[j];P[j]=t;}FOR(i,256)P[i+256]=P[i];
  int soft=!strcmp(S,"chill");sc=soft?2:1;rw=W/sc;rh=H/sc;
  B=calloc(rw*(size_t)rh*4,4);F=calloc(W*(size_t)H*3,4);uint16_t*out=malloc(W*(size_t)H*6);float mn=W<H?W:H;VH=H/mn;VW=W/mn;
  if(!strcmp(S,"sleep")){sleepinit();nst=VH>VW?900:900;FOR(i,nst){float x=(rnd()-.5f)*VW,y=(rnd()-.5f)*VH;float band=x*.86f+y*.5f-.1f;if(rnd()>.35f+.65f*expf(-band*band*9)){i--;continue;}
     float m=powf(rnd(),7);st[i]=(St){x,y,.05f+.62f*m,rnd()*TAU,.80f*(.62f+.75f*m)*mn/828,.18f+.3f*rnd(),4+(int)(rnd()*12)};}}
  if(!strcmp(S,"relax")){if(VW>VH){Y0=.06f;my=.235f;}FOR(i,NW){float lam=.085f*powf(42,(i+.5f)/NW);float k=TAU/lam;float th=(rnd()-.5f)*2.3f*(1-.45f*(float)i/NW)+M_PI*.5f+.25f;wk[i]=k;wkx[i]=k*cosf(th);wkz[i]=k*sinf(th)*-1;wa[i]=.047f*powf(lam,.02f)/k;wph[i]=rnd()*TAU;wn[i]=(int)roundf(sqrtf(k)*.26f*SEC/TAU*2.2f);if(wn[i]<1)wn[i]=1;}}
  if(!strcmp(S,"cozy"))fireinit();
  if(!strcmp(S,"unwind")){bw=W/BS;bh=H/BS;bg=malloc(bw*bh*12);
    C pal[6]={{.34f,.150f,.045f},{.30f,.120f,.032f},{.26f,.050f,.026f},{.24f,.135f,.060f},{.050f,.066f,.044f},{.21f,.040f,.030f}};
    nbk=0;int n=VW>VH?58:44;FOR(i,n){float d=rnd();float y=-.60f+powf(rnd(),1.7f)*1.5f;if(VW>VH)y=-.40f+powf(rnd(),1.3f)*.8f;int pi=(int)(rnd()*7);C c=pal[pi>5?0:pi==4&&rnd()<.5f?1:pi];bk[nbk++]=(Bk){(rnd()-.5f)*(VW+.2f),y,.035f+.085f*d,cmul(c,.12f+.80f*powf(rnd(),2.2f)),0,rnd()};}
    float ry=VW>VH?-.33f:-.52f;FOR(i,5){bk[nbk++]=(Bk){0,ry+.02f*i,.052f+.012f*i,cmul((i&1)?pal[2]:pal[3],.55f),(i&1)?1.f:-1.f,i*.217f};}
    ndr=0;int nd=VW>VH?1900:2300;int tr=0;while(ndr<nd&&tr++<400000){float u=rnd();float r=.0026f+.029f*powf(u,7.5f);float x=(rnd()-.5f)*VW,y=(rnd()-.5f)*VH;int ok=1;FOR(k,ndr){float dx=dr[k].x-x,dy=dr[k].y-y,rr=(dr[k].r+r)*1.12f;if(dx*dx+dy*dy<rr*rr){ok=0;break;}}if(ok)dr[ndr++]=(Dr){x,y,r,rnd()};}
    nsl=VW>VH?20:13;FOR(i,nsl){float v=.10f+.13f*rnd();sl[i]=(Sl){((i+.2f+.6f*rnd())/nsl-.5f)*VW,0,rnd()*SEC,.0165f+.0085f*rnd(),v,.010f+.012f*rnd(),.0025f,rnd()*TAU,rnd()*TAU};}
    float tmp;FOR(i,nsl){int j=rnd()*nsl;tmp=sl[i].t0;sl[i].t0=sl[j].t0;sl[j].t0=tmp;sl[i].t0=(i*.618f-floorf(i*.618f))*SEC;}}
  FOR(i,90)spk[i]=(Sp){(rnd()-.5f)*.55f,rnd(),.55f+.5f*rnd(),.03f+.07f*rnd(),1+rnd()*2.5f,.35f+.65f*rnd(),6+(int)(rnd()*5),0};
  uint32_t dn=1234567;
  for(int fi=f0;fi<f1;fi+=step){T=(float)fi/nf;
    FOR(i,NW)wfr[i]=TAU*wn[i]*T;
    if(!strcmp(S,"unwind"))f_rain();
    else if(!strcmp(S,"chill")){
      static float*hf,*mf;if(!hf){hf=malloc(rw*rh*4);mf=malloc(rw*rh*4);}
      #pragma omp parallel for
      for(int j=0;j<rh;j++)for(int i=0;i<rw;i++){PIX(i,j,rw,rh);hf[j*rw+i]=silkh(x,y,&mf[j*rw+i]);}
      float k=mn/sc;
      #pragma omp parallel for
      for(int j=0;j<rh;j++)for(int i=0;i<rw;i++){PIX(i,j,rw,rh);int i0=i>0?i-1:i,i1=i<rw-1?i+1:i,j0=j>0?j-1:j,j1=j<rh-1?j+1:j;
        float gx=(hf[j*rw+i1]-hf[j*rw+i0])/(i1-i0)*k,gy=-(hf[j1*rw+i]-hf[j0*rw+i])/(j1-j0)*k;float s=.20f;float in=1/sqrtf(1+s*s*(gx*gx+gy*gy));float nx=-gx*s*in,ny=-gy*s*in,nz=in;
        float df=cl(nx*.45f+ny*.62f+nz*.64f);float hd=cl(nx*.26f+ny*.36f+nz*.895f);float sp=powf(hd,26);float rim=1-nz;float h=hf[j*rw+i]*.6f+.5f,m=mf[j*rw+i]*.5f+.5f;
        C base=cmix((C){.105f,.018f,.026f},(C){.150f,.050f,.014f},m);base=cmix(base,(C){.030f,.013f,.030f},ss(.55f,.0f,h)*.8f);
        C c=cmul(base,.06f+.92f*df*df);c=cadd(c,cmul(cmix((C){.32f,.105f,.075f},(C){.42f,.200f,.070f},m),sp*.62f*ss(.05f,.8f,h)));c=cadd(c,cmul((C){.075f,.017f,.022f},rim*rim*.5f));
        float vg=1-.35f*ss(.4f,1.2f,sqrtf(x*x+y*y*.7f));c=cmul(c,vg);float*o=B+4*(j*rw+i);o[0]=c.r;o[1]=c.g;o[2]=c.b;}
    } else {
      #pragma omp parallel for schedule(dynamic,8)
      for(int j=0;j<rh;j++)for(int i=0;i<rw;i++){PIX(i,j,rw,rh);C c;float m=0;
        if(S[0]=='s')c=s_sleep(x,y,&m,i,j);else if(S[0]=='r')c=s_sea(x,y,1/mn);else if(S[0]=='b')c=s_breathe(x,y,1/mn);else c=s_fire(x,y,-VH*.5f,i,j);
        float*o=B+4*(j*rw+i);o[0]=c.r;o[1]=c.g;o[2]=c.b;o[3]=m;}
    }
    if(strcmp(S,"unwind")){
      #pragma omp parallel for
      for(int j=0;j<H;j++)for(int i=0;i<W;i++){float*o=F+3*(j*W+i);if(sc==1){float*p=B+4*(j*rw+i);o[0]=p[0];o[1]=p[1];o[2]=p[2];continue;}
        float u=(i+.5f)/sc-.5f,v=(j+.5f)/sc-.5f;if(u<0)u=0;if(v<0)v=0;if(u>rw-1.001f)u=rw-1.001f;if(v>rh-1.001f)v=rh-1.001f;int a=u,b=v;float fa=u-a,fb=v-b;float*p=B+4*(b*rw+a),*q=p+4*rw;FOR(k,3)o[k]=mix(mix(p[k],p[k+4],fa),mix(q[k],q[k+4],fa),fb);}
    }
    if(S[0]=='s')FOR(i,nst){St*s=&st[i];int a=((s->x*mn+W*.5f)/sc),b=((H*.5f-s->y*mn)/sc);if(a<0||b<0||a>=rw||b>=rh)continue;float m=B[4*(b*rw+a)+3];float tw=1-s->tw+s->tw*sinf(TAU*s->k*T+s->ph);float k=s->b*tw*m;if(k<.002f)continue;splat(s->x,s->y,s->s,cmul((C){1,.80f,.62f},k));}
    if(S[0]=='c'&&S[1]=='o')FOR(i,9){Sp*s=&spk[i];int k=s->k-2;float p=T*k+s->ph;int cyc=(int)floorf(p);p-=floorf(p);cyc%=k;if(sinf(i*7.1f+cyc*3.3f)<-.2f)continue; /* a few slow sparks */
        float jx=sinf((cyc+1)*12.9f+i)*.10f,yy=-VH*.5f+FB+.20f+s->s*.80f*(p*1.4f-.4f*p*p),xx=s->x*.55f*(1-.3f*p)+jx+s->a*.8f*sinf(TAU*p*s->f*.6f+i)*(.2f+p);
        float life=ss(0,.12f,p)*powf(1-p,1.5f);splat(xx,yy,(1.0f+.7f*s->b*(1-p))*mn/828,cmul((C){1.0f,.36f+.12f*(1-p),.07f},life*s->b*.8f));}
    #pragma omp parallel for
    for(int j=0;j<H;j++){uint32_t r=(j*2654435761u)^(fi*40503u+77);if(!r)r=1;for(int i=0;i<W;i++){float*o=F+3*(j*W+i);uint16_t*q=out+3*(j*W+i);r^=r<<13;r^=r>>17;r^=r<<5;float n=((r&1023)+((r>>10)&1023))/1023.f-1;
        FOR(k,3){float v=o[k];v=v/(1+v*.55f);v=powf(v<0?0:v,1/2.2f);v=1.42f*powf(v,1.62f);v=v>.62f?.62f+(v-.62f)*.55f:v;v+=n*(.45f/255);v=v<0?0:v>1?1:v;q[k]=(uint16_t)(v*65535);}}}
    fwrite(out,6,(size_t)W*H,stdout);
  }
  return 0;}
