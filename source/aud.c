/* Makes the sounds.  ./aud mood seconds [gain] [start-second]  ->  32 kHz stereo float on stdout
   moods: sleep relax chill breathe unwind cozy focus */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#define SR 32000
#define TAU 6.283185307179586
#define FOR(i,n) for(int i=0;i<(n);i++)
enum{SLEEP,RELAX,CHILL,BREATHE,UNWIND,COZY,FOCUS};
static const char*NAME[]={"sleep","relax","chill","breathe","unwind","cozy","focus"};

/* ---- random, helpers ---- */
static uint64_t s0=0x9E3779B97F4A7C15ull;
static inline uint64_t nx(){s0^=s0<<13;s0^=s0>>7;s0^=s0<<17;return s0;}
static inline float U(){return (nx()>>40)/16777216.f;}
static inline float N(){return U()+U()-1.f;}
static float G(){return sqrtf(-2*logf(U()+1e-9f))*cosf(TAU*U());}
static float wait_(float rate){return -logf(U()+1e-7f)/rate;}      /* gap between random events */
static inline float cl(float x){return x<0?0:x>1?1:x;}
static inline float ss(float a,float b,float x){x=cl((x-a)/(b-a));return x*x*(3-2*x);}
static inline float mix(float a,float b,float t){return a+(b-a)*t;}
static float kk(float fc){return 1-expf(-TAU*fc/SR);}
static inline float op(float*z,float x,float k){*z+=k*(x-*z);return *z;}
static float sn[4097];static inline float S(double p){p-=floor(p);float x=p*4096;int i=x;float f=x-i;return sn[i]+f*(sn[i+1]-sn[i]);}
typedef struct{float a[3];}Pk;
static inline float pink(Pk*p,float w){float*b=p->a;b[0]=.99765f*b[0]+w*.0990460f;b[1]=.96300f*b[1]+w*.2965164f;b[2]=.57000f*b[2]+w*1.0526913f;return (b[0]+b[1]+b[2]+w*.1848f)*.25f;}
/* state-variable filter; fset() at control rate, frun() per sample */
typedef struct{float l,b,g,k,a1;}Fl;typedef struct{float lp,bp,hp;}Fo;
static inline void fset(Fl*s,float fc,float q){s->g=tanf(M_PI*fc/SR);s->k=1/q;s->a1=1/(1+s->g*(s->g+s->k));}
static inline Fo frun(Fl*s,float x){float v1=s->a1*(s->l+s->g*(x-s->b)),v2=s->b+s->g*v1;s->l=2*v1-s->l;s->b=2*v2-s->b;return (Fo){v2,v1*s->k,x-s->k*v1-v2};}

/* ---- reverb ---- */
#define NL 8
static int L[NL]={1801,2129,2473,2819,3181,3547,3967,4363};static float*dl[NL],lz[NL],lg[NL],rd;static int di[NL];
static void rvinit(float t60,float damp){FOR(i,NL){dl[i]=calloc(L[i],4);lg[i]=powf(10,-3.f*L[i]/(t60*SR));}rd=kk(damp);}
static void rv(float il,float ir,float*ol,float*or_){float y[NL],s=0;FOR(i,NL){y[i]=op(&lz[i],dl[i][di[i]],rd)*lg[i];s+=y[i];}s*=2.f/NL;
  FOR(i,NL){dl[i][di[i]]=(y[i]-s)+((i&1)?ir:il)*.5f+1e-20f;if(++di[i]>=L[i])di[i]=0;}
  *ol=(y[0]+y[2]-y[4]+y[6])*.6f;*or_=(y[1]+y[3]-y[5]+y[7])*.6f;}

/* ---- steady tones, slightly detuned left/right ---- */
typedef struct{double pl,pr,fl,fr;float a,per,ph,dep,cur;}Os;static Os os[48];static int no;static float mul[48];
static void osc(double f,float a,double det,float per,float dep){mul[no]=1;os[no++]=(Os){U(),U(),(f-det/2)/SR,(f+det/2)/SR,a,per,U()*TAU,dep,0};}
static void oscs(double t,int upd,float*l,float*r){float a=0,b=0;FOR(i,no){Os*o=&os[i];if(upd)o->cur=o->a*(1-o->dep+o->dep*(.5+.5*sin(TAU*t/o->per+o->ph)))*mul[i];
  o->pl+=o->fl;o->pr+=o->fr;if(o->pl>1)o->pl-=1;if(o->pr>1)o->pr-=1;a+=o->cur*S(o->pl);b+=o->cur*S(o->pr);}*l=a;*r=b;}

/* ---- short events: notes, drops, crackles, chimes. at<0 = not started yet ---- */
enum{NOTE,DROP,SNAP,CHIME};
typedef struct{int on,type;float a,pl,pr,d,at,atk,chirp,wet;double p,f;Fl sv;}Ev;static Ev ev[256];static int nev;
static Ev*add(int type,float a,float d,float atk,float pan,float wet){FOR(i,256)if(!ev[i].on){Ev*e=&ev[i];memset(e,0,sizeof*e);*e=(Ev){.on=1,.type=type,.a=a,.d=d,.atk=atk,.wet=wet,.pl=cosf(pan*M_PI/2),.pr=sinf(pan*M_PI/2)};if(i>=nev)nev=i+1;return e;}return 0;}
static double now;   /* notes start in phase with the pad, so they never thin it out */
static void note(float f,float a,float d,float delay,float pan){Ev*e=add(NOTE,a*.72f,d*1.25f,.026f,pan,.9f);if(e){e->f=f/SR;e->at=-delay;e->p=fmod(f*(now+delay),1);}}
static void chime(float f,float a,float d,float delay,float pan){Ev*e=add(CHIME,a,d,.024f,pan,.8f);if(e){e->f=f/SR;e->at=-delay;fset(&e->sv,4200,1.2f);}}
static void drop(float f,float chirp,float a,float d,float wet){Ev*e=add(DROP,a,d,.0010f,U(),wet);if(e){e->f=f/SR;e->chirp=chirp;}}
static void snap(float f,float q,float a,float d,float wet){Ev*e=add(SNAP,a,d,.0004f,.2f+.6f*U(),wet);if(e)fset(&e->sv,f,q);}
static inline float evrun(Ev*e){float t=e->at;e->at+=1.f/SR;if(t<0)return 0;float v,at=1-expf(-t/e->atk);if(t>e->d*8+.02f)e->on=0;
  if(e->type==SNAP)return frun(&e->sv,N()*at*expf(-t/e->d)).bp*e->a*2.2f;
  if(e->type==DROP){v=at*expf(-t/e->d)*S(e->p)*e->a;e->p+=e->f*(1+e->chirp*t*20);return v;}
  if(e->type==NOTE){float k=expf(-t/e->d);v=at*(S(e->p)*k+.30f*S(e->p*2.002)*k*k+.10f*S(e->p*3.006)*k*k*k+.035f*S(e->p*4.013)*k*k*k*k);}
  else{float k=expf(-t/e->d);v=at*(S(e->p)*k+.22f*S(e->p*2.0)*k*k+.13f*S(e->p*2.76)*k*k*k);  /* small bell + breath of cymbal */
    v+=frun(&e->sv,N()).bp*.10f*(1-expf(-t/.05f))*expf(-t/.38f);}
  e->p+=e->f;return v*e->a;}

/* ---- rain, shared by unwind and focus ---- */
static Fl r1,r2,r3,r4,r5,r6;static Pk rp1,rp2;static double nroof,nglass,nplink;
static void rain(double t,float w1,float w2,float dens,float*l,float*r){
  *l=frun(&r3,frun(&r1,w1).lp).hp*.125f;*r=frun(&r4,frun(&r2,w2).lp).hp*.125f;           /* fine rain, a light hiss */
  *l+=frun(&r5,pink(&rp1,w2)).bp*.13f;*r+=frun(&r6,pink(&rp2,w1)).bp*.13f;               /* distant wash */
  while(t>=nroof){drop(260+520*U()*U(),.05f,fminf(.13f,.040f*expf(.55f*G())),.007f+.010f*U(),.35f);nroof+=wait_(26*dens);}          /* roof */
  while(t>=nglass){drop(1300*powf(2.9f,U()),.02f,fminf(.17f,.040f*expf(.8f*G())),.004f+.007f*U(),.22f);nglass+=wait_(15*dens);}     /* window */
  while(t>=nplink){drop(520+620*U(),.5f+.5f*U(),.045f+.05f*U(),.028f+.03f*U(),.6f);nplink+=.25+wait_(1.1f);}                        /* sill drips */
}

int main(int ac,char**av){
  double DUR=atof(av[2]),T0=ac>4?atof(av[4]):0;const float FULL=3600;float gain=ac>3?atof(av[3]):1;int m=0;FOR(i,7)if(!strcmp(av[1],NAME[i]))m=i;
  for(const char*c=av[1];*c;c++){s0=s0*31+*c;}FOR(i,50)nx();FOR(i,4097)sn[i]=sinf(TAU*i/4096);
  /*              sleep relax chill breathe unwind cozy focus */
  float t60[7]={1.5,1.6,5.0,2.6,1.3,.9,2.4},damp[7]={1500,3000,2600,3200,3000,2200,3400},wet[7]={0,.25,.75,.35,.5,.45,.55};rvinit(t60[m],damp[m]);
  if(m==SLEEP){osc(174,.050,0,71,.25);osc(87,.030,.1,83,.2);osc(261,.010,.2,97,.5);}
  if(m==RELAX)osc(432,.0045,.3,47,.5);
  if(m==CHILL)osc(528,.004,0,34,.6);
  if(m==BREATHE){osc(198,.035,0,60,0);osc(396,.022,0,60,0);osc(148.5,.040,0,60,0);osc(297,.018,0,60,0);osc(594,.032,0,60,0);osc(445.5,.046,0,60,0);}
  if(m==UNWIND||m==FOCUS)osc(285,.0035,.4,31,.5);
  if(m==COZY)osc(136.1,.012,.3,43,.4);
  /* chill pad: each chord fades into the next */
  static const float CH[4][5]={{88,176,264,330,440},{132,198,264,330,396},{110,165,264,330,440},{99,198,297,396,495}};  /* F C Am G, C=264 */
  static const float SC[10]={264,297,330,396,440,528,594,660,792,880};
  int pad=no;if(m==CHILL)FOR(c,4)FOR(v,4)osc(CH[c][v+1],.060f/(1+.35f*v),0,19+3*v+c,.3);
  if(m!=UNWIND&&m!=FOCUS)FOR(i,no)os[i].pr=os[i].pl=m==CHILL?fmod(os[i].fl*SR*T0,1):os[i].pl;   /* in step left/right, so one phone speaker does not cancel them */
  Pk p1={0},p2={0};Fl a1={0},a2={0},a3={0},a4={0};
  /* surf voices */
  struct{double st;float amp,pan,gl,gh,gb,bub;Fl lo[2],hi[2],hh[2],bk[2];}wv[3];memset(wv,0,sizeof wv);FOR(i,3)wv[i].st=-99;double nwave=-3;int wi=0;
  double nbeat=.15,ncr=T0,npop=T0+2.5,nem=T0,nchime=8;int beat=0,mel=4,clus=0,kch=0;float cla=1;
  if(T0>8){kch=ceil((T0-8)/4);nchime=8+4*kch;}if(T0>1){nwave=T0-1.6;nbeat=T0+.15;beat=((int)(T0/12))*8;}nroof=nglass=nplink=T0;
  float eI=0,eO=0,fr=600,f2=1800,bn=0,flut=0,flz=0,mg=0,fout=1,lpk=1,rlev=1,dens=1,z[4]={0},hpL=0,hpR=0,hpk=kk(45),sl=0,sr=0;
  int blk=512,bi=0;float*out=malloc(blk*8);
  long tot=(T0+DUR)*SR;
  for(long n=T0*SR;n<tot;n++){double t=(double)n/SR;int upd=(n&63)==0;float l=0,r=0,rl=0,rr=0,cl_=0,cr_=0;
    if(upd||n==(long)(T0*SR)){
      float fo=cl((t-(FULL-420))/420);fout=powf(fmaxf(cosf(fo*M_PI/2),0),1.6f)*ss(0,.06f,t);
      float hr=t/FULL;fout*=1-.18f*ss(0,.55f,hr);mg=fout*(.40f+.60f*ss(0,7,t));
      float a=m==SLEEP?3800:12500,b=m==SLEEP?2400:m==CHILL?6500:8000;lpk=kk(mix(a,b,ss(0,.6f,hr)));
      if(m==SLEEP){fset(&a1,1500,.5f);fset(&a2,1500,.5f);}
      if(m==RELAX){fset(&a1,230,.6f);fset(&a2,230,.6f);fset(&a3,1500,.5f);fset(&a4,1650,.5f);FOR(i,3){float p=t-wv[i].st;   /* build, break, wash, draw back */
        float bu=ss(0,3.6f,p)*ss(0,3.6f,p)*expf(-fmaxf(0,p-3.6f)/1.7f);float br=ss(2.9f,4.5f,p)*expf(-fmaxf(0,p-4.3f)/1.5f);
        float wa=ss(3.4f,5.6f,p)*expf(-fmaxf(0,p-5.2f)/2.0f);float ba=p>6&&p<13?sinf(M_PI*(p-6)/7):0;
        wv[i].gl=bu*.45f+br*.50f;wv[i].gh=br*.16f+wa*.20f;wv[i].gb=ba*ba*.30f;
        float fl=260+240*bu+1500*br;float fb=mix(4300,1700,cl((p-6)/7));FOR(c,2){fset(&wv[i].lo[c],fl*(1+.05f*c),.6f);fset(&wv[i].hi[c],950+200*c,.6f);fset(&wv[i].hh[c],4200,.6f);fset(&wv[i].bk[c],fb*(1+.06f*c),.9f);}}}
      if(m==CHILL){float cy=fmod(t/12.0,4);FOR(c,4){float d=cy-c;if(d<-1)d+=4;if(d>2.5)d-=4;float e=d<0?ss(-.12f,.08f,d):d<.08f?ss(-.12f,.08f,d):1-ss(.88f,1.12f,d);FOR(v,4)mul[pad+c*4+v]=e;}fset(&a1,500,.5f);fset(&a2,500,.5f);}
      if(m==BREATHE){float p=fmod(t,10);
        eI=p<4?powf(sinf(M_PI/2*cl(p/3.5f)),1.7f)*(1-.60f*ss(3.0f,4,p)):.40f*(1-ss(4,4.7f,p));          /* in: rises in pitch and level */
        eO=p>=4?ss(3.9f,5.5f,p)*powf(cl((10-p)/5.4f),1.25f):0;if(eO>1)eO=1;                                  /* out: a long falling sigh */
        fr=p<4?mix(480,1250,p/4):mix(760,250,ss(0,1,(p-4)/6));f2=p<4?mix(1500,3700,p/4):mix(1700,700,(p-4)/6);
        fset(&a1,fr,1.5f);fset(&a2,fr*1.05f,1.5f);fset(&a3,f2,1.3f);fset(&a4,f2*1.06f,1.3f);
        mul[0]=mul[1]=eI+.10f;mul[2]=mul[3]=eO+.10f;mul[4]=eI*eI;mul[5]=powf(eO,1.5f);   /* soft tone a phone can play: higher in, lower out */}
      if(m==UNWIND||m==FOCUS){dens=1+.16f*sinf(TAU*t/83)+.10f*sinf(TAU*t/31+2);rlev=.92f+.08f*sinf(TAU*t/67);
        if(m==FOCUS)rlev*=.56f+.44f*ss(200,232,t);
        fset(&r1,6500,.55f);fset(&r2,6500,.55f);fset(&r3,1700,.6f);fset(&r4,1700,.6f);fset(&r5,620,.6f);fset(&r6,660,.6f);}
      if(m==COZY){fset(&a1,330,.6f);fset(&a2,345,.6f);fset(&a3,900,.6f);fset(&a4,950,.6f);
        op(&flz,G()*3.2f,.075f);op(&flut,flz,.10f);bn=fmaxf(.45f,.74f+.12f*tanhf(1.6f*flut)+.05f*sinf(TAU*t/19));}
    }
    float w1=N(),w2=N(),o1,o2;oscs(t,upd,&o1,&o2);
    if(m==SLEEP){op(&sl,w1,.022f);op(&sr,w2,.022f);l=frun(&a1,sl*1.35f+pink(&p1,w1)*.16f).lp+o1;r=frun(&a2,sr*1.35f+pink(&p2,w2)*.16f).lp+o2;}
    else if(m==RELAX){float q1=pink(&p1,w1),q2=pink(&p2,w2);float hs[2]={frun(&a3,q1).bp*.045f,frun(&a4,q2).bp*.045f};  /* sea further out */
      l=frun(&a1,q1).lp*.13f+hs[0]+o1;r=frun(&a2,q2).lp*.13f+hs[1]+o2;
      if(t>=nwave){wv[wi].st=nwave;wv[wi].amp=.74f+.26f*U();wv[wi].pan=.25f+.5f*U();wi=(wi+1)%3;nwave+=9.5+3.5*U();}
      FOR(i,3){if(t-wv[i].st>15)continue;float in[2]={i&1?q2:q1,i&1?q1:q2},wh[2]={w1,w2},o[2];
        if(U()<.006f)wv[i].bub=.55f+.9f*U();                                                              /* foam fizzing */
        FOR(c,2){op(&z[2+c],wv[i].bub,.01f);o[c]=frun(&wv[i].lo[c],in[c]).lp*wv[i].gl+frun(&wv[i].hh[c],frun(&wv[i].hi[c],wh[c]).hp).lp*wv[i].gh*(.6f+.4f*z[2+c])+frun(&wv[i].bk[c],in[c]).bp*wv[i].gb*z[2+c];}
        l+=o[0]*wv[i].amp*(1.3f-.6f*wv[i].pan);r+=o[1]*wv[i].amp*(.7f+.6f*wv[i].pan);}
      rl=l*.3f;rr=r*.3f;}
    else if(m==CHILL){
      if(t>=nbeat){now=t;int b=beat%8;const float*c=CH[(beat/8)%4];                                             /* 8 slow beats to a chord */
        if(b==0){note(c[0],.050f,3.4f,0,.42f);FOR(v,3)note(c[1+v],.031f,2.8f,.20f+.30f*v+.03f*U(),.35f+.12f*v);}
        else{if(b==4)note(c[0]*(c[0]<120?2:1),.040f,2.6f,.02f*U(),.42f);
          if(U()<(b==4?.45f:.66f)){int k=mel+(int)floorf(U()*5)-2;if(k<0)k=1;if(k>9)k=7;if(k==mel&&U()<.6f)k=k>5?k-1:k+1;mel=k;float a=(.046f+.018f*U())*(k>6?.72f:1);note(SC[k],a,1.9f+.8f*U(),.05f*U(),.3f+.045f*k);
            if(U()<.20f){int j=k>1?k-2:k+2;note(SC[j],a*.7f,1.9f,.75f+.03f*U(),.3f+.045f*j);}}}
        beat++;nbeat+=1.5;}
      l=o1*.5f+frun(&a1,pink(&p1,w1)).lp*.012f;r=o2*.5f+frun(&a2,pink(&p2,w2)).lp*.012f;rl=o1*.6f;rr=o2*.6f;}
    else if(m==BREATHE){float q1=pink(&p1,w1),q2=pink(&p2,w2);float a=eI*.44f+eO*.67f+.060f,b=eI*.30f+eO*.14f+.025f;
      l=frun(&a1,q1).bp*a+frun(&a3,q1).bp*b;r=frun(&a2,q2).bp*a+frun(&a4,q2).bp*b;rl=l*.7f+o1;rr=r*.7f+o2;l+=o1*.8f;r+=o2*.8f;}
    else if(m==COZY){float q1=pink(&p1,w1),q2=pink(&p2,w2);l=frun(&a1,q1).lp*.15f*bn+frun(&a3,q1).bp*.12f*bn*bn+o1;r=frun(&a2,q2).lp*.15f*bn+frun(&a4,q2).bp*.12f*bn*bn+o2;
      while(t>=ncr){snap(1500*powf(3.2f,U()),1+1.6f*U(),fminf(.30f,cla*.22f*expf(.40f*G())),.0010f+.0035f*U()*U(),.25f);      /* crackle, in bursts */
        if(clus>0){clus--;ncr+=.012+wait_(18);}else{cla=.6f+.4f*U();if(U()<.42f)clus=3+U()*6;ncr+=wait_(4.6f);}}
      while(t>=nem){snap(3200+2600*U(),2,.05f+.06f*U(),.0010f,.2f);nem+=wait_(13);}                       /* embers ticking */
      if(t>=npop){snap(520+520*U(),1.6f,.080f+.035f*U(),.009f+.008f*U(),.8f);snap(1900+900*U(),1.2f,.12f,.003f,.4f);npop=t+3+wait_(.22f);}  /* wood pops */
    }
    else{rain(t,w1,w2,dens,&l,&r);l+=o1;r+=o2;}
    if(m==FOCUS&&t>=nchime&&kch<=48){int k=kch&3;const float lo=570,hi=855;                               /* up, stay, down, stay */
      if(kch==48){chime(427.5,.046f,3.6f,0,.5f);chime(570,.032f,3.2f,.35f,.4f);chime(855,.030f,2.6f,.70f,.6f);}
      else if(k==0){chime(lo,.039f,1.1f,0,.44f);chime(hi,.036f,1.3f,.42f,.56f);}
      else if(k==2){chime(hi,.036f,1.1f,0,.56f);chime(lo,.039f,1.3f,.42f,.44f);}
      else chime(k==1?hi:lo,.025f,.9f,0,.5f);
      kch++;nchime=8+4*kch;}
    float el=0,er=0,wl=0,wr=0;FOR(i,nev){Ev*e=&ev[i];if(!e->on)continue;float v=evrun(e);
      if(e->type==CHIME){cl_+=v*e->pl*.9f;cr_+=v*e->pr*.9f;continue;}
      el+=v*e->pl;er+=v*e->pr;wl+=v*e->pl*e->wet;wr+=v*e->pr*e->wet;}
    if(m==UNWIND||m==FOCUS){l=(l+el)*rlev;r=(r+er)*rlev;wl*=rlev;wr*=rlev;}else{l+=el;r+=er;}
    rl+=wl;rr+=wr;float vl,vr,x=0;
    /* chimes skip the opening fade so the first one is as clear as the rest */
    float c=mg>1e-6f?fout/mg:1;l+=cl_*c;r+=cr_*c;rl+=cl_*.5f*c;rr+=cr_*.5f*c;(void)x;
    rv(rl,rr,&vl,&vr);l+=vl*wet[m];r+=vr*wet[m];
    static float y[4];op(&y[0],l,lpk);op(&y[1],y[0],lpk);op(&y[2],r,lpk);op(&y[3],y[2],lpk);l=y[1];r=y[3];
    op(&hpL,l,hpk);op(&hpR,r,hpk);l-=hpL;r-=hpR;
    out[2*bi]=tanhf(l*mg*gain);out[2*bi+1]=tanhf(r*mg*gain);if(++bi==blk){fwrite(out,8,blk,stdout);bi=0;}}
  if(bi){fwrite(out,8,bi,stdout);}
  return 0;}
