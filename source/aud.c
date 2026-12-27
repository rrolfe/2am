#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#define SR 32000
#define TAU 6.283185307179586
#define FOR(i,n) for(int i=0;i<(n);i++)
static uint64_t s0=0x9E3779B97F4A7C15ull;
static inline uint64_t nx(){s0^=s0<<13;s0^=s0>>7;s0^=s0<<17;return s0;}
static inline float U(){return (nx()>>40)/16777216.f;}
static inline float N(){return U()+U()-1.f;}
static float G(){return sqrtf(-2*logf(U()+1e-9f))*cosf(TAU*U());}
static inline float cl(float x){return x<0?0:x>1?1:x;}
static inline float ss(float a,float b,float x){x=cl((x-a)/(b-a));return x*x*(3-2*x);}
typedef struct{float a[7];}Pk;
static inline float pink(Pk*p,float w){float*b=p->a;b[0]=.99765f*b[0]+w*.0990460f;b[1]=.96300f*b[1]+w*.2965164f;b[2]=.57000f*b[2]+w*1.0526913f;return (b[0]+b[1]+b[2]+w*.1848f)*.25f;}
typedef struct{float l,b;}Sv; /* chamberlin/TPT svf */
static inline void svf(Sv*s,float x,float fc,float q,float*lp,float*bp,float*hp){float g=tanf(M_PI*fc/SR),k=1/q;float a1=1/(1+g*(g+k));float v1=a1*(s->l+g*(x-s->b)),v2=s->b+g*v1;s->l=2*v1-s->l;s->b=2*v2-s->b;*lp=v2;*bp=v1*k;*hp=x-k*v1-v2;}
static inline float op(float*z,float x,float k){*z+=k*(x-*z);return *z;}
static float kk(float fc){return 1-expf(-TAU*fc/SR);}
/* reverb */
#define NL 8
static int L[NL]={1801,2129,2473,2819,3181,3547,3967,4363};static float*dl[NL];static int di[NL];static float lz[NL],rg,rd;
static void rvinit(float t60,float damp){FOR(i,NL){dl[i]=calloc(L[i],4);}rg=t60;rd=kk(damp);}
static void rv(float inl,float inr,float*ol,float*or_){float y[NL],s=0;FOR(i,NL){y[i]=dl[i][di[i]];}
  FOR(i,NL){op(&lz[i],y[i],rd);y[i]=lz[i]*powf(10,-3.f*L[i]/(rg*SR));s+=y[i];}s*=2.f/NL;
  FOR(i,NL){dl[i][di[i]]=(y[i]-s)+((i&1)?inr:inl)*.5f+1e-20f;if(++di[i]>=L[i])di[i]=0;}
  *ol=(y[0]+y[2]-y[4]+y[6])*.6f;*or_=(y[1]+y[3]-y[5]+y[7])*.6f;}
/* oscillators */
typedef struct{double pl,pr,fl,fr;float a,per,ph,dep;}Os;static Os os[64];static int no;
static void osc(double f,float a,double det,float per,float dep){os[no++]=(Os){U(),U(),(f-det/2)/SR,(f+det/2)/SR,a,per,U()*TAU,dep};}
static float sn[4097];static inline float S(double p){p-=floor(p);float x=p*4096;int i=x;float f=x-i;return sn[i]+f*(sn[i+1]-sn[i]);}
static float oa[64];
static void oscs(double t,int upd,float*l,float*r,const float*mul){float a=0,b=0;FOR(i,no){Os*o=&os[i];if(upd)oa[i]=o->a*(1-o->dep+o->dep*(.5+.5*sin(TAU*t/o->per+o->ph)))*(mul?mul[i]:1);
   o->pl+=o->fl;o->pr+=o->fr;if(o->pl>1)o->pl-=1;if(o->pr>1)o->pr-=1;a+=oa[i]*S(o->pl);b+=oa[i]*S(o->pr);}*l=a;*r=b;}
/* events (drops, plucks, crackles) */
typedef struct{int on,type;float a,pl,pr,d,e,at;double p,f,chirp;float z;Sv sv;float fc,q;}Ev;static Ev ev[96];
static Ev*newev(){FOR(i,96)if(!ev[i].on){memset(&ev[i],0,sizeof(Ev));ev[i].on=1;ev[i].e=1;return&ev[i];}return 0;}
static void pan(Ev*e,float p){e->pl=cosf(p*M_PI/2);e->pr=sinf(p*M_PI/2);}
static float br(double t){double p=fmod(t,10);return p<4?.5-.5*cos(M_PI*p/4):.5+.5*cos(M_PI*(p-4)/6);}
int main(int ac,char**av){
  const char*M=av[1];double DUR=atof(av[2]);float gain=ac>3?atof(av[3]):1;double T0=ac>4?atof(av[4]):0;double FULL=3600;
  for(const char*c=M;*c;c++)s0=s0*31+*c;FOR(i,50)nx();FOR(i,4097)sn[i]=sinf(TAU*i/4096);
  Pk p1={0},p2={0},p3={0},p4={0};Sv a1={0},a2={0},a3={0},a4={0},a5={0},a6={0};float bl=0,brr=0,z[16]={0};float x,y,h;
  int m=M[0]=='s'?0:M[0]=='r'?1:M[0]=='c'&&M[1]=='h'?2:M[0]=='b'?3:M[0]=='u'?4:5;
  rvinit(m==2?6.5:m==4?2.2:5.5,m==5?1800:2600);
  float det=0;
  if(m==0){osc(87,.13,.3,41,.35);osc(174,.055,2.5,53,.10);osc(174,.34,0,29,.35);osc(261,.24,.4,37,.7);osc(348,.20,.5,47,.75);osc(522,.055,.6,61,.9);osc(130.5,.16,.2,67,.8);}
  if(m==1){osc(108,.15,.3,43,.4);osc(216,.30,.5,37,.45);osc(324,.22,.6,53,.7);osc(432,.05,5,31,.1);osc(432,.30,0,47,.5);osc(648,.05,.7,59,.9);osc(864,.022,.8,41,.95);}
  /* chill: 4 chords x5 voices x2 harmonics group */
  static const float ch[4][5]={{132,198,247.5,297,330},{110,165,198,247.5,264},{88,132,165,198,220},{99,148.5,198,264,297}};
  if(m==2){FOR(c,4)FOR(v,5){osc(ch[c][v],.24*(v==0?1.1:.85),.12+.09*v+.03*c,17+3*v+c,.35);osc(ch[c][v]*2,.085,.6,23+2*v+c,.6);osc(ch[c][v]*3,.026,.7,19+3*v+c,.8);}osc(528,.10,0,34,.6);}
  if(m==3){osc(99,.20,.2,60,0);osc(198,.34,.3,60,0);osc(297,.26,.4,60,0);osc(396,.30,.5,60,0);osc(594,.07,.6,60,0);osc(792,.05,.6,60,0);osc(49.5*3,.10,.3,60,0);}
  if(m==4){osc(142.5,.20,.3,43,.5);osc(285,.26,.6,31,.5);osc(427.5,.085,.5,53,.8);osc(213.75,.07,.4,61,.8);osc(570,.02,.5,47,.9);}
  if(m==5){osc(68.05,.10,.2,37,.4);osc(136.1,.34,.5,43,.4);osc(204.15,.15,.4,53,.7);osc(272.2,.16,.5,31,.6);osc(408.3,.05,.5,47,.9);}
  float mul[64];FOR(i,64)mul[i]=1;
  /* waves */ struct{double st,per;float pan,amp;Sv f1,f2,f3,f4;float cl_,cr;}wv[3];memset(wv,0,sizeof wv);FOR(i,3){wv[i].per=13+3*U();wv[i].st=T0-i*5.2;wv[i].pan=.25+.25*i;wv[i].amp=.8;}
  double nextp=T0+6,nextd=T0,nextb=T0+1,nextc=T0;int clus=0;float edl[2][22000];memset(edl,0,sizeof edl);int ei=0;
  int blk=512;float*out=malloc(blk*8);long n0=T0*SR,tot=(T0+DUR)*SR;int bi=0;float dk1=0,dk2=0,lpk=1,mg=1,flt=0,flz=0,rate=1,env1=0,rainv=1;float hpL=0,hpR=0;float w0k=kk(55);
  static const float pen[8]={264,297,330,396,440,528,594,660};int lastn=2;
  for(long n=n0;n<tot;n++){double t=(double)n/SR;int upd=(n&63)==0;float l=0,r=0,rl=0,rr=0;
    if(upd){ /* control rate */
      float g=.16f+.84f*ss(0,14,t);g*=ss(0,.08f,t); float fo=cl((t-(FULL-420))/420);g*=powf(fmaxf(cosf(fo*M_PI/2),0),1.6f);
      float hr=cl(t/FULL);mg=g*(1-(m==0?.30f:.18f)*ss(0,.55f,hr));
      float fc=m==0?5200-3600*ss(0,.5f,hr):m==4?9000-4200*ss(0,.6f,hr):11000-5000*ss(0,.6f,hr);lpk=kk(fc);
      if(m==2){double cy=fmod(t/18.0,4);FOR(c,4){double d=cy-c;if(d<-1)d+=4;if(d>3)d-=4;float e=d<0?ss(-.30f,0,d):1-ss(.70f,1.12f,d);if(d>2.7)e=ss(3.7f,4.f,d);e=cl(e);float br_=.55f+.45f*sinf(TAU*t/47+c);FOR(v,5){mul[(c*5+v)*3]=e;mul[(c*5+v)*3+1]=e*(.5f+.5f*br_);mul[(c*5+v)*3+2]=e*br_;}}}
      if(m==3){float b=br(t);mul[0]=.55f+.20f*b;mul[1]=.34f+.60f*b;mul[2]=.18f+.82f*b*b;mul[3]=.05f+.95f*powf(b,1.7f);mul[4]=powf(b,2.4f);mul[5]=powf(b,3.f);mul[6]=.6f;env1=b;}
      rate=1+.45f*sinf(TAU*t/97)+.3f*sinf(TAU*t/41+1);rainv=.86f+.10f*sinf(TAU*t/83)+.06f*sinf(TAU*t/31+2);}
    float w1=N(),w2=N(),o1,o2;oscs(t,upd,&o1,&o2,mul);
    if(m==0){float q1=pink(&p1,w1),q2=pink(&p2,w2);float sw=.80f+.13f*sinf(TAU*t/23.7)+.08f*sinf(TAU*t/37.3+1);
      svf(&a1,q1,720+190*sw,.5,&x,&y,&h);float nl=x*.7f+y*.35f;svf(&a2,q2,720+190*sw,.5,&x,&y,&h);float nr=x*.7f+y*.35f;
      l=nl*.95f*sw;r=nr*.95f*sw;rl=o1*.5f;rr=o2*.5f;l+=o1*.115f;r+=o2*.115f;}
    else if(m==1){float q1=pink(&p1,w1),q2=pink(&p2,w2);svf(&a1,q1,260,.6,&x,&y,&h);l+=x*.42f;svf(&a2,q2,260,.6,&x,&y,&h);r+=x*.42f;
      FOR(i,3){if(t>=wv[i].st+wv[i].per){wv[i].st=t;wv[i].per=13.5+5*U();wv[i].pan=.2+.6*U();wv[i].amp=.62+.38*U();}
        float p=(t-wv[i].st)/wv[i].per;float e=p<.36f?powf(fmaxf(sinf(p/.36f*M_PI/2),0),2.6f):powf(fmaxf(cosf((p-.36f)/.64f*M_PI/2),0),2.2f);float e2=p<.40f?0:sinf(M_PI*powf((p-.40f)/.60f,.7f));e2*=e2;
        if(upd){wv[i].cl_=240+1750*powf(e,1.6f);}
        float s1=(i&1)?q2:q1,s2=(i&1)?q1:q2;svf(&wv[i].f1,s1+.35f*s2,wv[i].cl_,.55,&x,&y,&h);float a=x*e*wv[i].amp*.80f;svf(&wv[i].f2,s2+.35f*s1,wv[i].cl_*.93f,.55,&x,&y,&h);float b=x*e*wv[i].amp*.80f;
        svf(&wv[i].f3,w1,3300,.6,&x,&y,&h);a+=y*e2*.030f*wv[i].amp;svf(&wv[i].f4,w2,3000,.6,&x,&y,&h);b+=y*e2*.030f*wv[i].amp;
        l+=a*(1.25f-.8f*wv[i].pan);r+=b*(.45f+.8f*wv[i].pan);}
      rl=o1*.36f;rr=o2*.36f;l+=o1*.07f;r+=o2*.07f;}
    else if(m==2){rl=o1*.33f;rr=o2*.33f;l=o1*.13f;r=o2*.13f;
      if(t>=nextp){Ev*e=newev();if(e){e->type=0;int k=lastn+(int)floorf(U()*5)-2;if(k<0)k=1;if(k>7)k=6;lastn=k;e->f=pen[k];e->a=.050f+.030f*U();e->d=1.3f+.7f*U();pan(e,.25f+.5f*U());}nextp=t+(U()<.28f?.75:2.6+4.8*U());}
      float q1=pink(&p1,w1),q2=pink(&p2,w2);svf(&a1,q1,700,.5,&x,&y,&h);l+=x*.075f;svf(&a2,q2,700,.5,&x,&y,&h);r+=x*.075f;}
    else if(m==3){float b=env1;op(&dk1,b,.002f);b=dk1;float q1=pink(&p1,w1),q2=pink(&p2,w2);float in=fmod(t,10)<4?1:0;op(&dk2,in,.00008f);
      float fc=260+620*b+260*b*dk2;svf(&a1,q1,fc,.7,&x,&y,&h);l=x*(.20f+.55f*b);svf(&a2,q2,fc,.7,&x,&y,&h);r=x*(.20f+.55f*b);
      rl=o1*.30f;rr=o2*.30f;l+=o1*.16f;r+=o2*.16f;}
    else if(m==4){float q1=pink(&p1,w1),q2=pink(&p2,w2);svf(&a1,q1,3400,.5,&x,&y,&h);float hh;svf(&a3,x,320,.6,&x,&y,&hh);l=hh*.60f*rainv;svf(&a2,q2,3400,.5,&x,&y,&h);svf(&a4,x,320,.6,&x,&y,&hh);r=hh*.60f*rainv;
      float q3=pink(&p3,N()),q4=pink(&p4,N());svf(&a5,q3,230,.6,&x,&y,&h);l+=x*.62f;svf(&a6,q4,230,.6,&x,&y,&h);r+=x*.62f;
      while(t>=nextd){Ev*e=newev();if(e){e->type=1;e->f=900*powf(3.6f,U());e->d=.006f+.014f*U();e->a=fminf(.10f,.020f*expf(.75f*G()));pan(e,U());}nextd+=-log(U()+1e-9)/(15*rainv);}
      if(t>=nextb){Ev*e=newev();if(e){e->type=2;e->f=330+430*U();e->chirp=.35+.4*U();e->d=.035f+.03f*U();e->a=.035f+.05f*U()*U();pan(e,.15f+.7f*U());}nextb=t-log(U()+1e-9)*1.7;}
      rl=o1*.22f;rr=o2*.22f;l+=o1*.045f;r+=o2*.045f;}
    else {float q1=pink(&p1,w1),q2=pink(&p2,w2);if(upd){op(&flz,G()*8.f,.012f);op(&flt,flz,.03f);}
      float fl=1+.20f*tanhf(flt);svf(&a1,q1,400+120*fl,.6,&x,&y,&h);l=x*.44f*fl;svf(&a2,q2,400+120*fl,.6,&x,&y,&h);r=x*.44f*fl;svf(&a3,q1,2300,.5,&x,&y,&h);l+=y*.060f*fl;svf(&a4,q2,2300,.5,&x,&y,&h);r+=y*.060f*fl;
      while(t>=nextc){Ev*e=newev();if(e){e->type=3;e->fc=700*powf(4.2f,U());e->q=1.2f+2*U();e->d=.0015f+.006f*U()*U();e->a=fminf(.24f,.13f*expf(.50f*G()));if(!clus&&U()<.05f)e->d=.014f,e->fc=420+300*U(),e->a=.11f;pan(e,.22f+.56f*U());}
        if(clus>0){clus--;nextc+=.012-.05*log(U()+1e-9);}else{if(U()<.22f)clus=2+U()*7;nextc+=-log(U()+1e-9)/(2.6*rate);}}
      rl=o1*.26f;rr=o2*.26f;l+=o1*.075f;r+=o2*.075f;}
    /* events */
    float el=0,er=0,es=0;FOR(i,96){Ev*e=&ev[i];if(!e->on)continue;float v=0;
      if(e->type==0){e->at+=1.f/SR;float a=1-expf(-e->at/.022f);v=a*(S(e->p)*expf(-e->at/e->d)+.26f*S(e->p*2.003)*expf(-e->at/(e->d*.5f))+.07f*S(e->p*5.41)*expf(-e->at/.09f));e->p+=e->f/SR;if(e->p>4096)e->p-=4096;if(e->at>e->d*7)e->on=0;v*=e->a;es+=v*.8f;}
      else if(e->type==3){e->at+=1.f/SR;float a=1-expf(-e->at/.00035f);float en=a*expf(-e->at/e->d);svf(&e->sv,N()*en,e->fc,e->q,&x,&y,&h);v=y*e->a*2.2f;if(e->at>e->d*8+.02f)e->on=0;es+=v*.25f;}
      else {e->at+=1.f/SR;float a=1-expf(-e->at/.0012f);v=a*expf(-e->at/e->d)*S(e->p)*e->a;e->p+=e->f*(1+e->chirp*e->at/.05)/SR;if(e->at>e->d*8)e->on=0;es+=v*.35f;}
      el+=v*e->pl;er+=v*e->pr;}
    if(m==2){float a=edl[0][ei],b=edl[1][(ei+7000)%22000];edl[0][ei]=el*.55f+b*.42f;edl[1][ei]=er*.55f+a*.42f;ei=(ei+1)%22000;el+=a*.5f;er+=b*.5f;es+=(a+b)*.3f;}
    l+=el;r+=er;rl+=es*.7f;rr+=es*.7f;
    float vl,vr;rv(rl,rr,&vl,&vr);l+=vl*.55f;r+=vr*.55f;
    op(&z[0],l,lpk);op(&z[1],z[0],lpk);op(&z[2],r,lpk);op(&z[3],z[2],lpk);l=z[1];r=z[3];
    op(&hpL,l,w0k);op(&hpR,r,w0k);l-=hpL;r-=hpR;
    l=tanhf(l*mg*gain);r=tanhf(r*mg*gain);out[2*bi]=l;out[2*bi+1]=r;if(++bi==blk){fwrite(out,8,blk,stdout);bi=0;}}
  if(bi)fwrite(out,8,bi,stdout);return 0;}
