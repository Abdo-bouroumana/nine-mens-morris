/* A small path tracer: distance fields for shapes, noise for materials. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <omp.h>
typedef struct { float x,y,z; } V;
static inline V v(float x,float y,float z){V a={x,y,z};return a;}
static inline V add(V a,V b){return v(a.x+b.x,a.y+b.y,a.z+b.z);} static inline V sub(V a,V b){return v(a.x-b.x,a.y-b.y,a.z-b.z);}
static inline V mul(V a,float s){return v(a.x*s,a.y*s,a.z*s);} static inline V had(V a,V b){return v(a.x*b.x,a.y*b.y,a.z*b.z);}
static inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} static inline V cross(V a,V b){return v(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static inline float len(V a){return sqrtf(dot(a,a));} static inline V nrm(V a){return mul(a,1/len(a));}
static inline float cl(float x,float a,float b){return x<a?a:x>b?b:x;} static inline float mix(float a,float b,float t){return a+(b-a)*t;}
static inline V mixv(V a,V b,float t){return add(mul(a,1-t),mul(b,t));} static inline float sst(float a,float b,float x){x=cl((x-a)/(b-a),0,1);return x*x*(3-2*x);}
static inline float mn(float a,float b){return a<b?a:b;} static inline float mx(float a,float b){return a>b?a:b;}
static inline float smin(float a,float b,float k){float h=cl(.5f+.5f*(b-a)/k,0,1);return mix(b,a,h)-k*h*(1-h);}
/* random + noise */
typedef unsigned U; static inline float rnd(U*s){*s=*s*747796405u+2891336453u;U w=((*s>>((*s>>28)+4))^*s)*277803737u;w=(w>>22)^w;return (w>>8)*(1.f/16777216.f);}
static inline float h3(int x,int y,int z){U h=(U)x*374761393u+(U)y*668265263u+(U)z*2147483647u*3u;h=(h^(h>>13))*1274126177u;h^=h>>16;return (h&0xffffff)*(1.f/16777216.f);}
static float noise(V p){int x=(int)floorf(p.x),y=(int)floorf(p.y),z=(int)floorf(p.z);float a=p.x-x,b=p.y-y,c=p.z-z;a=a*a*(3-2*a);b=b*b*(3-2*b);c=c*c*(3-2*c);
 return mix(mix(mix(h3(x,y,z),h3(x+1,y,z),a),mix(h3(x,y+1,z),h3(x+1,y+1,z),a),b),mix(mix(h3(x,y,z+1),h3(x+1,y,z+1),a),mix(h3(x,y+1,z+1),h3(x+1,y+1,z+1),a),b),c);}
static float fbm(V p,int o){float s=0,a=.5f;for(int i=0;i<o;i++){s+=a*noise(p);p=add(mul(p,2.03f),v(1.7f,9.2f,3.1f));a*=.5f;}return s;}
/* lettering */
typedef struct{int w,h;float*d;}Tex; static Tex T[24];
static void load(int i,const char*n){char f[200];sprintf(f,"txt/%s.sdf",n);FILE*q=fopen(f,"rb");if(!q){printf("missing %s\n",f);exit(1);}int k=fread(&T[i].w,4,1,q)+fread(&T[i].h,4,1,q);T[i].d=malloc(4*T[i].w*T[i].h);k+=fread(T[i].d,4,T[i].w*T[i].h,q);fclose(q);}
static float textd(int i,float x,float y,float H){const Tex*t=&T[i];float s=H/t->h,u=x/s+t->w*.5f,w=t->h*.5f-y/s,cu=cl(u,0,t->w-1.01f),cw=cl(w,0,t->h-1.01f),o=hypotf(u-cu,w-cw);int a=(int)cu,b=(int)cw;float p=cu-a,q=cw-b;const float*d=t->d+b*t->w+a;
 float z=mix(mix(d[0],d[1],p),mix(d[t->w],d[t->w+1],p),q);return (o-z)*s;}
/* shapes */
static inline float box(V p,V b,float r){V q=v(fabsf(p.x)-b.x+r,fabsf(p.y)-b.y+r,fabsf(p.z)-b.z+r);return len(v(mx(q.x,0),mx(q.y,0),mx(q.z,0)))+mn(mx(q.x,mx(q.y,q.z)),0)-r;}
static inline float cylY(V p,float r,float h,float b){float a=hypotf(p.x,p.z)-r+b,c=fabsf(p.y)-h+b;return mn(mx(a,c),0)+hypotf(mx(a,0),mx(c,0))-b;}
static inline float cylZ(V p,float r,float h,float b){return cylY(v(p.x,p.z,p.y),r,h,b);}
static inline float seg(float x,float y,float ax,float ay,float bx,float by){float px=x-ax,py=y-ay,dx=bx-ax,dy=by-ay,t=cl((px*dx+py*dy)/(dx*dx+dy*dy),0,1);return hypotf(px-dx*t,py-dy*t);}
static inline float cap(V p,V a,V b,float r){V pa=sub(p,a),ba=sub(b,a);float h=cl(dot(pa,ba)/dot(ba,ba),0,1);return len(sub(pa,mul(ba,h)))-r;}
static inline float torus(V p,float R,float r){return hypotf(hypotf(p.x,p.y)-R,p.z)-r;}
static inline float rect2(float x,float y,float a,float b){float dx=fabsf(x)-a,dy=fabsf(y)-b;return fabsf(mn(mx(dx,dy),0)+hypotf(mx(dx,0),mx(dy,0)));}
static inline void rot(float*a,float*b,float t){float c=cosf(t),s=sinf(t),x=*a*c-*b*s,y=*a*s+*b*c;*a=x;*b=y;}
enum{TABLE,OAK,SIGN,BONE,EBONY,GOLD,IRON,WAX,STONE,LEATHER,VELVET,BRASS,BURNT,PEWTER,BEAM,WICK,HOTGOLD,PAINT,HOTPLATE,WORN,HOTRED,PARCH,INK,REDINK};
typedef struct{float d;int m;float k;}H; /* k: per object seed */
static inline void U_(H*h,float d,int m,float k){if(d<h->d){h->d=d;h->m=m;h->k=k;}}
static const float PT[24][2]={{-3,3},{0,3},{3,3},{-2,2},{0,2},{2,2},{-1,1},{0,1},{1,1},{-3,0},{-2,0},{-1,0},{1,0},{2,0},{3,0},{-1,-1},{0,-1},{1,-1},{-2,-2},{0,-2},{2,-2},{-3,-3},{0,-3},{3,-3}};
static float lines(float x,float y){float d=1e9f;for(int k=1;k<=3;k++)d=mn(d,rect2(x,y,k,k));float a=fabsf(x),b=fabsf(y);d=mn(d,mn(seg(a,y,1,0,3,0),seg(x,b,0,1,0,3)));return d;}
static float piece(V p,float r,float h){float q=hypotf(p.x,p.z),d=cylY(p,r,h,h*.55f);d+=.018f*sst(.03f,.0f,fabsf(q-r*.62f))*(p.y>0);d+=.018f*sst(.05f,.0f,q-r*.16f)*(p.y>0);return d;}
static int SC,HOT; 
/* ---------- scene A: the tavern table ---------- */
static void board_(H*h,V p,float w,float hh,int t,float TH,float seed,int hot);static float SGY=.33f,SGZ=-3.72f,SGA=1.5708f,KEY=125,FILL=24,LEFT=52;
static float plaque(H*h,V p,int t,float seed,float TH,int hot){float d=box(p,v(1.95f,.17f,.56f),.05f);if(d>.35f){U_(h,d,SIGN,seed);return d;}
 float e=textd(t,p.x,-p.z,TH);d-=.008f*fbm(v(p.x*1.2f+seed,p.y*9,p.z*9),2);float cut=mx(-(p.y-.11f),e);d=mx(d,-mx(e,.105f-p.y));
 if(p.y>.09f&&e<.015f)U_(h,d,hot?HOTGOLD:PAINT,seed);else U_(h,d,mn(1.95f-fabsf(p.x),.56f-fabsf(p.z))<.040f+.045f*noise(v(p.x*5,p.z*5,seed))?WORN:SIGN,seed);(void)cut;
 for(int s=-1;s<=1;s+=2){V q=v(p.x-s*1.72f,p.y-.17f,p.z);U_(h,len(v(q.x,q.y*1.7f,q.z))-.085f,IRON,0);}return d;}

/* everything that can move, worked out once per picture by pose() */
static float AT=0,BX,BR,PX,SX,CX,CZ,SGO;static int PAGE=0,NP,SEL=-1,NDEST=0,DEST[24];static struct{V p;int dark;}PC[64];static int LIT=1,WIN=0,RULES=0;
static float ez(float a,float b){float x=cl((AT-a)/(b-a),0,1);return x*x*x*(x*(x*6-15)+10);}
#define SG .70f
static V onboard(int pt){float x=PT[pt][0]*SG,z=-PT[pt][1]*SG;rot(&x,&z,-BR);return v(BX+x,.58f,1.05f+z);}
static V slot(int side,int low,int k){return v((side?4.15f:-3.95f)+(k%3-1)*.6f,.14f,(low?2.02f:-.22f)+(k/3-1)*.6f);}
static void pose(const char*state){float e=ez(.04f,.72f);BX=mix(-2.75f,.1f,e);BR=mix(.14f,0,e);PX=8.5f*ez(0,.40f);SGO=3.2f*ez(.08f,.85f);SX=6.8f*(1-ez(.34f,.80f));float c=ez(.1f,.95f);CX=mix(6.0f,7.5f,c);CZ=mix(-1.2f,-2.4f,c);NP=0;
 if(state){int hx,ho,cx,co;char b[40];sscanf(state,"%24s %d %d %d %d",b,&hx,&ho,&cx,&co);for(int i=0;i<24;i++)if(b[i]=='X'||b[i]=='O'){PC[NP].p=onboard(i);PC[NP++].dark=b[i]=='O';}
  for(int i=0;i<hx;i++){PC[NP].p=slot(0,0,i);PC[NP++].dark=0;}for(int i=0;i<ho;i++){PC[NP].p=slot(1,0,i);PC[NP++].dark=1;}for(int i=0;i<cx;i++){PC[NP].p=slot(1,1,i);PC[NP++].dark=0;}for(int i=0;i<co;i++){PC[NP].p=slot(0,1,i);PC[NP++].dark=1;}return;}
 static const int bw[5]={0,4,9,12,16},bk[4]={22,5,13,19};static const float ow[4][3]={{.45f,.1f,2.9f},{.42f,.3f,3.1f},{-5.95f,.1f,1.6f},{-10.5f,.1f,.6f}},ok[5][3]={{.55f,.1f,3.45f},{-5.9f,.1f,2.5f},{.6f,.1f,.9f},{11.5f,.1f,.0f},{11.8f,.1f,1.0f}};
 for(int d=0;d<2;d++)for(int i=0;i<9;i++){int nb=d?4:5;V a;if(i<nb)a=onboard(d?bk[i]:bw[i]);else{const float*q=d?ok[i-nb]:ow[i-nb];a=v(q[0],q[1],q[2]);}
  static const int ord[9]={0,1,3,4,2,6,7,5,8};float s0=.20f+.022f*ord[i]+.01f*d,s=ez(s0,s0+.56f);V b=slot(d,0,i);V q=mixv(a,b,s);q.y+=1.15f*4*s*(1-s)*(i<nb||fabsf(a.x)<9?1:.35f);PC[NP].p=q;PC[NP++].dark=d;}}
/* the wood grain must travel with its object, so noise is looked up where the object started */
static V matp(V p,int m,float k){if(m==BONE||m==EBONY){int i=(int)k;V q=sub(p,PC[i].p);return add(q,v(i*1.37f,.58f,i*.71f));}
 if(k==3){V q=sub(p,v(BX,0,1.05f));rot(&q.x,&q.z,BR);rot(&q.x,&q.z,-.14f);return add(q,v(-2.75f,0,1.05f));}
 if(k==11||k==23||k==37||k==41){p.x-=PX;return p;}if(k==61||k==62||k==65||k==71||k==73||k==66){p.x+=SX;return p;}if(k==63||k==64||k==67||k==68||k==72||k==74){p.x-=SX;return p;}if(k==17)p.z+=SGO;return p;}
static void plq(H*h,V p,float w,float dd,int t,float seed,float TH,int hot){float d=box(p,v(w,.17f,dd),.05f);if(d>.35f){U_(h,d,SIGN,seed);return;}
 float e=textd(t,p.x,-p.z,TH);d-=.008f*fbm(v(p.x*1.2f+seed,p.y*9,p.z*9),2);d=mx(d,-mx(e,.105f-p.y));
 if(p.y>.09f&&e<.015f)U_(h,d,hot?HOTGOLD:PAINT,seed);else U_(h,d,mn(w-fabsf(p.x),dd-fabsf(p.z))<.040f+.045f*noise(v(p.x*5,p.z*5,seed))?WORN:SIGN,seed);
 float nx=w>1.5f?w-.23f:w-.13f;V q=v(fabsf(p.x)-nx,p.y-.17f,p.z);U_(h,len(v(q.x,q.y*1.7f,q.z))-(w>1.5f?.085f:.05f),IRON,0);}
static void plate(H*h,V p,float w,float dd,int t,float seed,float TH,int hot){float d=box(p,v(w,.16f,dd),.07f);if(d>.35f){U_(h,d,SIGN,seed);return;}
 float r1=rect2(p.x,p.z,w-.095f,dd-.095f),e=textd(t,p.x,-p.z,TH);d=mx(d,-mx(r1-.017f,.12f-p.y));d=mx(d,-mx(e,.10f-p.y));U_(h,d,(p.y>.085f&&e<.012f)?(hot?HOTGOLD:PAINT):(p.y>.085f&&r1<.019f)?(hot?HOTGOLD:PAINT):SIGN,seed);}
static void tray(H*h,V p,float seed,float floor_){float d=box(p,v(1.03f,.12f,1.03f),.05f);if(d>.3f){U_(h,d,SIGN,seed);return;}float in=mx(mx(fabsf(p.x),fabsf(p.z))-.92f,-.05f-p.y);d=mx(d,-in);
 float gx=cl(roundf(p.x/.6f),-1,1)*.6f,gz=cl(roundf(p.z/.6f),-1,1)*.6f,q=hypotf(p.x-gx,p.z-gz)-.285f;float dim=mx(q,-.08f-p.y);d=mx(d,-dim);int fl_=mx(fabsf(p.x),fabsf(p.z))<.915f&&p.y<.09f;
 U_(h,d,(!fl_&&mx(fabsf(p.x),fabsf(p.z))>.985f-.03f*noise(v(p.x*5,p.z*5,seed)))?WORN:SIGN,fl_?floor_:seed);}
static H mapA(V p){H h={1e9f,0,0};
 float pl=floorf(p.z/1.7f),zz=p.z-(pl+.5f)*1.7f;float gap=.85f-fabsf(zz);if(p.y>.12f)h.d=p.y-.03f;else{h.d=p.y+.05f*sst(.05f,.0f,gap)-.03f*fbm(v(p.x*.5f+pl*7,0,p.z*7),3)+.012f;h.d*=.8f;}h.m=TABLE;h.k=pl;
 {V q=sub(p,v(BX,.24f,1.05f));rot(&q.x,&q.z,BR);float d=box(q,v(2.62f,.24f,2.62f),.07f);if(d<.5f){float S=SG,l=lines(q.x/S,-q.z/S)*S;d=mx(d,-mx(l-.035f,.2f-q.y));float hole=1e9f;{int gx=(int)roundf(q.x/S),gy=(int)roundf(-q.z/S),ax=abs(gx),ay=abs(gy);if(ax<4&&ay<4&&ax+ay&&(ax==ay||!ax||!ay))hole=hypotf(q.x-gx*S,q.z+gy*S);}d=mx(d,-mx(hole-.075f,.17f-q.y));
   U_(&h,d,(q.y>.17f&&(l<.045f||hole<.085f))?BURNT:mn(2.62f-fabsf(q.x),2.62f-fabsf(q.z))<.045f+.06f*noise(v(q.x*4,q.z*4,1))?WORN:SIGN,3);}else U_(&h,d,SIGN,3);}
 for(int i=0;i<NP;i++){V c=sub(p,PC[i].p);float b=c.x*c.x+c.y*c.y+c.z*c.z;if(h.d>0&&b>(h.d+.36f)*(h.d+.36f))continue;b=sqrtf(b)-.36f;if(b<h.d)U_(&h,b>.25f?b:piece(c,.27f,.1f),PC[i].dark?EBONY:BONE,i);}
 if(SEL>=0){V c=sub(p,onboard(SEL));U_(&h,hypotf(hypotf(c.x,c.z)-.345f,c.y+.085f)-.03f,HOTGOLD,0);}for(int i=0;i<NDEST;i++){V c=sub(p,onboard(DEST[i]));c.y+=.09f;U_(&h,cylY(c,.125f,.02f,.015f),HOTGOLD,0);}
 if(PX<8.4f){static const float z3[3]={.15f,1.5f,2.85f},x3[3]={3.25f,3.33f,3.22f},a3[3]={-.02f,.025f,-.012f},sd[4]={11,23,37,41};
  if(PAGE<2)for(int i=0;i<3;i++){V q=sub(p,v(x3[i]+PX,.17f,z3[i]));rot(&q.x,&q.z,a3[i]);static const float th[2][3]={{.88f,.722f,.90f},{.566f,.540f,.468f}};plq(&h,q,1.95f,.56f,PAGE?5+i:1+i,sd[i],th[PAGE][i],HOT==i);}
  else for(int i=0;i<4;i++){V q=sub(p,v(x3[i%3]+PX,.17f,-.06f+i*1.09f));rot(&q.x,&q.z,a3[i%3]*.8f);static const float th[4]={.776f,.672f,.664f,.669f};plq(&h,q,1.95f,.475f,i==3?7:8+i,sd[i],th[i],HOT==i);}}
 if(SX<6.7f){float L=-3.95f-SX,R=4.15f+SX;plate(&h,sub(p,v(L,.16f,-1.72f)),1.03f,.36f,11,71,.49f,LIT==1);plate(&h,sub(p,v(R,.16f,-1.72f)),1.03f,.36f,PAGE==9?6:12,72,PAGE==9?.40f:.49f,LIT==2);
  tray(&h,sub(p,v(L,.12f,-.22f)),61,65);tray(&h,sub(p,v(L,.12f,2.02f)),62,66);tray(&h,sub(p,v(R,.12f,-.22f)),63,67);tray(&h,sub(p,v(R,.12f,2.02f)),64,68);
  plq(&h,sub(p,v(L,.17f,3.56f)),1.03f,.35f,13,73,.50f,HOT==5);plq(&h,sub(p,v(R,.17f,3.56f)),1.03f,.35f,14,74,.53f,HOT==6);}
 if(WIN)plate(&h,sub(p,v(.1f,.93f,1.0f)),2.45f,.58f,14+WIN,75,WIN==4?.52f:.60f,1);
 if(RULES){V q=sub(p,v(.1f,.80f,1.02f));rot(&q.x,&q.z,.012f);float ex=.05f*noise(v(q.x*1.7f,q.z*1.7f,2))+.02f*noise(v(q.x*9,q.z*9,5)),d=box(q,v(4.86f-ex,.022f,3.16f-ex),.02f);if(d>.2f)U_(&h,d,PARCH,0);else{int m=PARCH;if(q.y>0){if(textd(19,q.x,-q.z,6.30f)<0)m=INK;else if(textd(20,q.x,-q.z,6.30f)<0)m=REDINK;}U_(&h,d,m,0);}}
 static const float co[7][3]={{5.85f,.05f,1.0f},{6.15f,.05f,1.5f},{5.75f,.05f,1.95f},{5.95f,.13f,1.4f},{6.3f,.05f,2.5f},{.55f,.05f,-.9f},{.85f,.05f,-.5f}};if(PX<8.4f)for(int i=0;i<7;i++){V c=sub(p,v(co[i][0]+PX,co[i][1],co[i][2]));float b=len(c)-.3f;if(b<h.d){float q=hypotf(c.x,c.z);U_(&h,b>.25f?b:cylY(c,.23f,.04f,.015f)+.008f*sst(.02f,0,fabsf(q-.18f)),GOLD,i);}}
 {V c=sub(p,v(CX,0,CZ));float b=len(sub(c,v(0,.9f,0)))-1.4f;if(b<h.d){if(b>.4f)U_(&h,b,WAX,0);else{float a=atan2f(c.z,c.x),q=hypotf(c.x,c.z);float top=1.55f+.05f*sinf(a*2+1);float dr=.05f*sst(.35f,.9f,noise(v(a*2.2f+5,c.y*.6f,0)))*sst(0,1.2f,c.y);
   float d=cylY(sub(c,v(0,top*.5f+.05f,0)),.36f+dr,top*.5f,.06f);d=mx(d,-(len(sub(c,v(0,top+.1f,0)))-.24f));U_(&h,d*.8f,WAX,0);U_(&h,cap(c,v(0,top-.12f,0),v(.02f,top+.14f,0),.022f),WICK,0);
   float dish=cylY(sub(c,v(0,.05f,0)),.72f,.05f,.03f);dish=mn(dish,hypotf(q-.72f,c.y-.12f)-.05f);U_(&h,dish,IRON,0);V r=sub(c,v(-.95f,.14f,0));U_(&h,hypotf(hypotf(r.x,r.z)-.2f,r.y)-.045f,IRON,0);}}}
 {V c=sub(p,v(-6.75f,0,-.75f));float q=hypotf(c.x,c.z),b=mx(q-1.3f,c.y-2.4f);if(b<h.d){if(b>.4f)U_(&h,b,PEWTER,0);else{float a=atan2f(c.z,c.x),st=fabsf(fmodf(a+10,.4488f)-.2244f);float R1=.92f-.09f*c.y/2.f;float d=mx(q-R1+.02f*sst(.03f,0,st),mx(c.y-2.0f,-c.y));d=mx(d,-mx(q-R1+.13f,1.55f-c.y));U_(&h,d*.8f,OAK,71);
   for(int i=0;i<2;i++){float y=c.y-(.35f+i*1.2f);U_(&h,mx(fabsf(q-R1-.02f)-.035f,fabsf(y)-.12f),IRON,0);}V e=sub(c,v(1.02f,1.0f,.35f));rot(&e.x,&e.z,.33f);U_(&h,hypotf(hypotf(e.x*1.35f,e.y)-.55f,e.z)-.09f,OAK,72);}}}
 {V c=sub(p,v(.1f,SGY,SGZ-SGO));rot(&c.y,&c.z,SGA);board_(&h,c,5.62f,1.27f,0,1.17f,17,0);U_(&h,box(sub(c,v(0,0,-.13f)),v(5.63f,1.28f,.20f),.09f),SIGN,17);}
 return h;}
/* ---------- scene B: the inn sign ---------- */
static void chain(H*h,V p,float x,float y0,float y1){V q=v(fabsf(p.x)-x,p.y,p.z-.62f);if(fabsf(q.x)>.4f||q.y>y0+.2f||q.y<y1-.2f){return;}float n=roundf((y0-y1)/.19f),s=(y0-y1)/n;int i=(int)cl(floorf((y0-q.y)/s),0,n-1);for(int k=i-1;k<=i+1;k++){if(k<0||k>=n)continue;V c=v(q.x,q.y-(y0-(k+.5f)*s),q.z);if(k&1){float t=c.x;c.x=c.z;c.z=t;}float yy=mx(fabsf(c.y)-.06f,0);U_(h,hypotf(hypotf(c.x,yy)-.062f,c.z)-.022f,IRON,0);}}
static void board_(H*h,V p,float w,float hh,int t,float TH,float seed,int hot){float d=box(p,v(w,hh,.13f),SC==0?.09f:.05f);if(d>.35f){U_(h,d,SIGN,seed);return;}
 float edge=.035f*(fbm(v(p.x*2.5f+seed,p.y*2.5f,0),2)-.4f);d+=edge*sst(.25f,0,mn(w-fabsf(p.x),hh-fabsf(p.y)));float r=rect2(p.x,p.y,w-.17f,hh-.17f);d=mx(d,-mx(r-(SC==0?.032f:.02f),.1f-p.z));
 float e=textd(t,p.x,p.y,TH);d=mx(d,-mx(e,.075f-p.z));U_(h,d,(p.z>.06f&&e<.012f)?(hot?HOTGOLD:PAINT):(p.z>.06f&&r<.034f?(SC==0?PAINT:BURNT):(SC==0&&mn(w-fabsf(p.x),hh-fabsf(p.y))<.052f+.05f*noise(v(p.x*5,p.y*5,3))?WORN:SIGN)),seed);
 for(int s=-1;s<=1;s+=2)for(int g=-1;g<=1;g+=2){V q=v(p.x-s*(w-.3f),p.y-g*(hh-.3f),p.z-.13f);if(hh>.6f)U_(h,len(v(q.x,q.y,q.z*1.6f))-.07f,IRON,0);}}
static H mapB(V p){H h={1e9f,0,0};
 if(p.z>.42f){h.d=p.z-.36f;h.m=STONE;h.k=.5f;}else{float row=floorf(p.y/.92f),yy=p.y-(row+.5f)*.92f,ox=(fmodf(row+200,2)*.95f)+.35f*h3((int)row,3,1),W=1.9f,col=floorf((p.x+ox)/W),xx=p.x+ox-(col+.5f)*W;float r1=h3((int)col,(int)row,7);float dx=fabsf(xx)-W*.5f+.045f,dy=fabsf(yy)-.46f+.04f;float in=mx(dx,dy);float rough=fbm(v(p.x*1.3f,p.y*1.3f,4),2)*1.2f;float bump=.10f*r1+.16f*rough;float d=p.z-bump+.22f*sst(-.07f,.05f,in)+.05f;h.d=d*.62f;h.m=STONE;h.k=r1;}
 {V q=sub(p,v(0,3.72f,.62f));float d=box(q,v(6.9f,.27f,.27f),.05f);if(d<.3f)d+=.03f*fbm(v(q.x*.7f,q.y*6,q.z*6),3);U_(&h,d*.85f,BEAM,9);for(int s=-1;s<=1;s+=2){V c=v(q.x-s*3.1f,q.y,q.z);U_(&h,box(c,v(.13f,.32f,.32f),.02f),IRON,0);}}
 chain(&h,p,3.1f,3.42f,2.98f);chain(&h,p,1.55f,1.28f,.92f);chain(&h,p,1.55f,-.10f,-.42f);chain(&h,p,1.55f,-1.44f,-1.76f);
 {V q=sub(p,v(0,2.13f,.62f));board_(&h,q,4.35f,.86f,0,.88f,17,0);}
 {V q=sub(p,v(0,.41f,.62f));if(HOT==0)rot(&q.x,&q.y,.03f);board_(&h,q,2.05f,.52f,1,.80f,31,HOT==0);q=sub(p,v(0,-.93f,.62f));board_(&h,q,2.05f,.52f,2,.68f,43,HOT==1);q=sub(p,v(0,-2.27f,.62f));board_(&h,q,2.05f,.52f,3,.82f,57,HOT==2);}
 for(int s=-1;s<=1;s+=2){V q=v(p.x-s*4.75f,p.y+.55f,p.z);float b=box(sub(q,v(0,0,.5f)),v(.6f,1.7f,.8f),0);if(b<h.d){if(b>.3f){U_(&h,b,IRON,0);continue;}
   U_(&h,box(sub(q,v(0,-.2f,.12f)),v(.17f,.62f,.05f),.03f),IRON,0);U_(&h,cap(q,v(0,-.45f,.15f),v(0,-.35f,.68f),.045f),IRON,0);U_(&h,cap(q,v(0,.1f,.15f),v(0,.18f,.72f),.045f),IRON,0);
   float t=cl((q.y+1.25f)/2.0f,0,1);V a=v(q.x,q.y+.25f,q.z-(.68f+.12f*t));float d=cylY(a,.07f+.06f*t,1.0f,.03f);U_(&h,d*.9f,BEAM,80);V c=sub(q,v(0,.86f,.8f));float cg=mx(fabsf(hypotf(c.x,c.z)-(.2f+.12f*cl(c.y+.2f,0,1)))-.025f,fabsf(c.y)-.24f);float a2=atan2f(c.z,c.x),bars=fabsf(fmodf(a2+10,.785f)-.39f)-.13f;cg=mn(mx(cg,-bars*.3f),mn(torus(v(c.x,c.z,c.y+.2f),.22f,.035f),torus(v(c.x,c.z,c.y-.22f),.31f,.035f)));U_(&h,cg*.8f,IRON,0);}}
 {V q=sub(p,v(0,-4.35f,0));U_(&h,q.y,STONE,.3f);}
 return h;}
/* ---------- scene C: the game box ---------- */
static H mapC(V p){H h={1e9f,0,0}; /* the lid lies in the xy plane, seen from +z */
 float ax=fabsf(p.x),ay=fabsf(p.y);
 {float d=box(sub(p,v(0,0,-.5f)),v(5.75f,3.78f,.5f),.12f);float f1=rect2(p.x,p.y,5.12f,3.2f);
  float pan=mx(ax-3.50f,ay-1.98f);d=mx(d,-mx(pan,-.16f-p.z));   /* recessed panel */
  float mold=.05f*sst(.16f,0,fabsf(mx(ax-5.42f,ay-3.45f)));U_(&h,d-mold,(pan<0&&p.z<-.1f)?VELVET:LEATHER,2);
  float A=5.12f,B=3.2f,a2=4.38f,b2=2.66f,a3=3.64f,b3=2.12f;float l=mn(f1,mn(rect2(p.x,p.y,a2,b2),rect2(p.x,p.y,a3,b3)));l=mn(l,mn(seg(ax,p.y,a3,0,A,0),seg(p.x,ay,0,b3,0,B)));
  float in=mx(l-.045f,fabsf(p.z)-.035f);U_(&h,in,BRASS,0);
  float X[3]={A,a2,a3},Y[3]={B,b2,b3};static const int kind[27]={1,0,2,0,0,2,0,1,0, 0,2,0,1,0,0,2,0,1, 2,1,0,0,0,1,0,0,2};for(int k=0;k<3;k++){int u=(int)cl(roundf(p.x/X[k]),-1,1),w=(int)cl(roundf(p.y/Y[k]),-1,1);if(!u&&!w)continue;int i=k*9+(u+1)*3+w+1;V c=v(p.x-u*X[k],p.y-w*Y[k],p.z);int kd=kind[i];float b=len(c)-.4f;if(b>h.d)continue;if(b>.3f){U_(&h,b,BRASS,0);continue;}
    if(kd==0)U_(&h,cylZ(c,.12f,.06f,.03f),BRASS,0);else{V e=v(c.x,c.z-.12f,c.y);U_(&h,piece(e,.29f,.11f),kd==1?BONE:EBONY,i);}}}
 /* iron corners */
 {V c=v(ax-5.75f,ay-3.78f,p.z);float t=mx(mx(c.x-.06f,c.y-.06f),-(c.x+c.y+1.15f));float d=mx(t,fabsf(p.z+.45f)-.52f);U_(&h,d*.8f,IRON,0);static const float rv[3][2]={{-.2f,-.2f},{-.72f,-.17f},{-.17f,-.72f}};for(int i=0;i<3;i++)U_(&h,len(v(c.x-rv[i][0],c.y-rv[i][1],(p.z-.07f)*1.4f))-.075f,BRASS,0);}
 {V c=sub(p,v(0,1.18f,-.1f));float e=mn(textd(0,c.x+1.36f,c.y,.70f),textd(4,c.x-1.93f,c.y+.012f,.67f));float z=fabsf(c.z)-.09f;float d=mn(mx(e+.03f,z+.03f),0)+hypotf(mx(e+.03f,0),mx(z+.03f,0))-.03f;U_(&h,d*.9f,GOLD,5);}
 for(int i=0;i<3;i++){V c=sub(p,v(0,.28f-i*.76f,-.1f));float d=box(c,v(1.75f,.31f,.08f),.04f);float nx=ax-1.75f;d=mx(d,-(hypotf(nx,c.y)-.12f));if(d>.3f){U_(&h,d,BRASS,i);continue;}float e=textd(1+i,c.x,c.y,i==2?.55f:.42f);if(i==2)e=textd(3,c.x,c.y+.05f,.55f);d=mx(d,-mx(e,.045f-c.z));U_(&h,d,(c.z>.03f&&e<.008f)?BURNT:(HOT==i?HOTPLATE:BRASS),i+1);}
 U_(&h,p.z+1.0f,TABLE,floorf(p.y/1.7f));
 return h;}
static H map(V p){return SC==0?mapA(p):SC==1?mapB(p):mapC(p);}
/* ---------- materials ---------- */
typedef struct{V a;float r,m;V e;}M;
static float grain(V p,int ax,float k,float*lines_){V q=ax==0?p:v(p.y,p.x,p.z);float w=fbm(v(q.x*.35f+k*3.1f,q.y*1.6f+k,q.z*1.6f),3);float g=fbm(v(q.x*.9f+k*5,q.y*14+w*9,q.z*14+w*9),3);*lines_=noise(v(q.x*2.2f+k,q.y*70+w*26,q.z*70+w*26));return g*.62f+w*.5f;}
static float bumpf(int m,V p,float k){p=matp(p,m,k);float l;switch(m){case TABLE:case OAK:case BEAM:case SIGN:case WORN:{float g=grain(p,0,k,&l);return .020f*g+.0045f*l;}case STONE:return .075f*fbm(mul(p,4.5f),4)+.012f*noise(mul(p,38));case IRON:return .022f*fbm(mul(p,7),3)+.003f*noise(mul(p,60));case LEATHER:{float a=fbm(mul(p,3),2),b=noise(add(mul(p,24),v(a*5,a*7,0)));return .010f*sst(.25f,.6f,b)+.012f*a;}case VELVET:return .004f*noise(mul(p,90));case GOLD:case HOTGOLD:return .010f*fbm(mul(p,9),3);case BRASS:return .006f*fbm(mul(p,8),3)+.0012f*noise(v(p.x*9,p.y*120,p.z*30));case BONE:return .003f*noise(mul(p,26));case WAX:return .01f*fbm(mul(p,5),2);default:return .004f*noise(mul(p,30));}}
static M mat(int m,V p,float k){p=matp(p,m,k);M o={v(.5f,.5f,.5f),.8f,0,v(0,0,0)};float l,g;switch(m){
 case TABLE:g=grain(p,0,k,&l);o.a=mixv(v(.026f,.019f,.015f),v(.118f,.082f,.056f),sst(.25f,.85f,g));o.a=mul(o.a,(.75f+.4f*l)*(.8f+.4f*h3((int)k,5,2)));o.r=.46f+.25f*l;break;
 case OAK:g=grain(p,0,k,&l);o.a=mul(mixv(v(.13f,.062f,.024f),v(.42f,.235f,.10f),sst(.25f,.85f,g)),.75f+.4f*l);o.r=.5f+.2f*l;break;
 case SIGN:g=grain(p,0,k,&l);o.a=mul(mixv(v(.075f,.036f,.017f),v(.30f,.155f,.065f),sst(.22f,.85f,g)),.75f+.42f*l);{V lo=v(.075f,.036f,.017f),hi=v(.30f,.155f,.065f);if(k==17||k==71||k==72||k==75){lo=v(.098f,.019f,.011f);hi=v(.38f,.086f,.042f);}else if(k==3||(k>=65&&k<=68)){lo=v(.17f,.092f,.038f);hi=v(.56f,.355f,.170f);}else{lo=v(.034f,.017f,.010f);hi=v(.150f,.074f,.038f);}o.a=mul(mixv(lo,hi,sst(.22f,.85f,g)),.75f+.42f*l);}o.r=.5f+.2f*l;break;
 case WORN:g=grain(p,0,k,&l);{V c=k==17?v(.62f,.20f,.095f):k==3?v(.74f,.52f,.28f):v(.46f,.27f,.135f);o.a=mul(c,.62f+.5f*l+.25f*g);}o.r=.55f;break;
 case BEAM:g=grain(p,0,k,&l);o.a=mul(mixv(v(.035f,.02f,.012f),v(.14f,.08f,.042f),sst(.25f,.8f,g)),.7f+.5f*l);o.r=.75f;break;
 case BURNT:o.a=v(.012f,.007f,.004f);o.r=.8f;break;
 case BONE:g=fbm(mul(p,6),3);o.a=mixv(v(.62f,.50f,.33f),v(.86f,.77f,.60f),g*1.3f);o.r=.32f;break;
 case EBONY:g=fbm(v(p.x*3,p.y*20,p.z*20),3);o.a=mixv(v(.012f,.009f,.009f),v(.055f,.028f,.022f),g);o.r=.28f;break;
 case GOLD:g=fbm(mul(p,5),3);o.a=mixv(v(.72f,.42f,.13f),v(1.0f,.72f,.30f),g*1.4f);o.r=.27f+.2f*g;o.m=1;break;
 case PARCH:g=fbm(mul(p,1.1f),4);l=noise(v(p.x*40,p.y*40,p.z*40));o.a=mul(mixv(v(.50f,.37f,.20f),v(.80f,.67f,.45f),sst(.25f,.7f,g)),.92f+.12f*l);{float ed=mn(4.86f-fabsf(p.x-.1f),3.16f-fabsf(p.z-1.02f));o.a=mul(o.a,.45f+.55f*sst(0,.42f,ed+.15f*g));}o.r=.9f;break;
 case INK:o.a=v(.030f,.017f,.010f);o.r=.9f;break;
 case REDINK:o.a=v(.33f,.022f,.014f);o.r=.9f;break;
 case HOTRED:o.a=v(.9f,.12f,.06f);o.r=.4f;o.e=v(1.5f,.12f,.04f);break;
 case HOTPLATE:g=fbm(mul(p,4),4);o.a=v(1.0f,.74f,.34f);o.r=.3f+.2f*(1-g);o.m=.8f;o.e=v(.26f,.10f,.02f);break;
 case PAINT:g=fbm(mul(p,8),3);o.a=mixv(v(.80f,.50f,.16f),v(1.0f,.76f,.36f),g*1.3f);o.r=.38f;o.m=.18f;break;
 case HOTGOLD:o.a=v(1.0f,.72f,.30f);o.r=.32f;o.m=.6f;o.e=v(1.5f,.62f,.14f);break;
 case BRASS:g=fbm(mul(p,4),4);o.a=mixv(v(.58f,.36f,.14f),v(.86f,.60f,.27f),sst(.2f,.75f,g));o.r=.34f+.14f*(1-g);o.m=1;break;
 case IRON:g=fbm(mul(p,5),3);o.a=mixv(v(.10f,.095f,.095f),v(.26f,.24f,.225f),g);{float rs=sst(.55f,.75f,fbm(add(mul(p,3),v(7,3,1)),3));o.a=mixv(o.a,v(.17f,.07f,.03f),rs*.7f);o.m=.9f-.6f*rs;}o.r=.45f;break;
 case PEWTER:o.a=v(.4f,.38f,.35f);o.r=.4f;o.m=1;break;
 case WAX:o.a=v(.86f,.74f,.52f);o.r=.4f;{float y=p.y;o.e=mul(v(1.0f,.42f,.12f),.75f*sst(.5f,1.7f,y));}break;
 case WICK:o.a=v(.01f,.01f,.01f);o.r=1;break;
 case STONE:g=fbm(mul(p,1.8f),4);l=noise(mul(p,24));o.a=mixv(v(.060f,.058f,.060f),v(.23f,.215f,.20f),g*1.1f);o.a=mul(o.a,(.72f+.5f*k)*(.82f+.3f*l));{float ms=sst(.56f,.72f,fbm(add(mul(p,.9f),v(3,8,0)),4))*sst(0.5f,-3.5f,p.y);o.a=mixv(o.a,v(.055f,.075f,.025f),ms*.75f);}o.r=.88f;break;
 case LEATHER:g=fbm(mul(p,2.2f),4);o.a=mixv(v(.050f,.020f,.012f),v(.15f,.055f,.028f),g*1.15f);o.r=.42f+.2f*g;break;
 case VELVET:g=fbm(mul(p,7),3);o.a=mul(v(.115f,.008f,.012f),.5f+.9f*g);o.r=.95f;break;}
 return o;}
/* ---------- light ---------- */
typedef struct{V p,c;float r;}L; static L li[6];static int nl; typedef struct{V p;float s,seed;}F; static F fl[4];static int nf; static V amb0,amb1;
static float march(V o,V d,float tmax,H*out,int steps){float t=.004f;for(int i=0;i<steps;i++){H h=map(add(o,mul(d,t)));if(h.d<.0006f+.0004f*t){*out=h;return t;}t+=h.d*.92f;if(t>tmax)break;}return -1;}
static int shadow(V o,V d,float tmax){float t=.012f;for(int i=0;i<90;i++){float h=map(add(o,mul(d,t))).d;if(h<.0008f)return 1;t+=h*.95f;if(t>tmax)return 0;}return 0;}
static V normal(V p,float e){H a=map(add(p,v(e,-e,-e))),b=map(add(p,v(-e,-e,e))),c=map(add(p,v(-e,e,-e))),d=map(add(p,v(e,e,e)));return nrm(v(a.d-b.d-c.d+d.d,-a.d-b.d+c.d+d.d,-a.d+b.d-c.d+d.d));}
static V env(V d){float u=.5f+.5f*d.y;V c=mixv(amb0,amb1,u);float w=sst(.86f,.97f,dot(d,nrm(v(-.55f,.6f,.58f))));float w2=sst(.90f,.98f,dot(d,nrm(v(.7f,.45f,.55f))));c=add(c,mul(v(1.0f,.55f,.22f),w*1.3f));return add(c,mul(v(1.0f,.62f,.30f),w2*.8f));}
static V sphere_(U*s){float z=2*rnd(s)-1,a=6.2831853f*rnd(s),r=sqrtf(1-z*z);return v(r*cosf(a),r*sinf(a),z);}
static float ggx(float nh,float a){float a2=a*a,d=nh*nh*(a2-1)+1;return a2/(3.14159265f*d*d);}
static V trace(V o,V d,U*s,V*fa,V*fn,float*fz){V col=v(0,0,0),th=v(1,1,1);*fz=1e3f;
 for(int b=0;b<3;b++){H h;float t=march(o,d,40,&h,b?110:220);if(t<0){V e=env(d);if(b==0){*fa=v(1,1,1);*fn=v(0,0,0);e=mul(e,.12f);}return add(col,had(th,e));}
  V p=add(o,mul(d,t)),n=normal(p,.0012f+.0005f*t);{float e=.004f,b0=bumpf(h.m,p,h.k);V g=v((bumpf(h.m,add(p,v(e,0,0)),h.k)-b0)/e,(bumpf(h.m,add(p,v(0,e,0)),h.k)-b0)/e,(bumpf(h.m,add(p,v(0,0,e)),h.k)-b0)/e);g=sub(g,mul(n,dot(g,n)));n=nrm(sub(n,mul(g,.9f)));}
  if(dot(n,d)>0)n=nrm(sub(n,mul(d,1.02f*dot(n,d))));M m=mat(h.m,p,h.k);if(b==0){*fa=m.m>.5f?mixv(v(1,1,1),m.a,.5f):m.a;*fn=n;*fz=t;}
  col=add(col,had(th,b==0?m.e:mul(m.e,.6f)));V w=mul(d,-1);float nv=mx(dot(n,w),.02f),al=mx(m.r*m.r,.02f);V f0=mixv(v(.04f,.04f,.04f),m.a,m.m);V q=add(p,mul(n,.004f));
  int i0=0,i1=nl;float lw=1;if(b){i0=(int)(rnd(s)*nl)%nl;i1=i0+1;lw=nl;}for(int i=i0;i<i1;i++){V lp=add(li[i].p,mul(sphere_(s),li[i].r)),ld=sub(lp,q);float dist=len(ld);ld=mul(ld,1/dist);float nlg=dot(n,ld);if(nlg<=0)continue;V hv=nrm(add(ld,w));float nh=mx(dot(n,hv),0),vh=mx(dot(w,hv),0);float fr=powf(mx(1-vh,0),5);V fz_=add(f0,mul(sub(v(1,1,1),f0),fr));float kk=(m.r+1)*(m.r+1)/8;float G=1/((nlg*(1-kk)+kk)*(nv*(1-kk)+kk)*4);float sp=mn(ggx(nh,mx(al,.045f))*G,14);
   V br=add(mul(m.a,(1-m.m)/3.14159265f),mul(fz_,sp));V c=mul(had(br,li[i].c),lw*nlg/(dist*dist+.05f));if(mx(c.x,mx(c.y,c.z))*mx(th.x,mx(th.y,th.z))<.0008f)continue;if(shadow(q,ld,dist-.02f))continue;V add_=had(th,c);if(b){float mm=mx(add_.x,mx(add_.y,add_.z));if(mm>2.5f)add_=mul(add_,2.5f/mm);}col=add(col,add_);}
  float fr=.04f+.96f*powf(mx(1-nv,0),5);float ps=m.m>.5f?1:mix(fr,1,m.m)*(1-m.r*.6f);if(b==2)break;
  if(rnd(s)<ps){V r=sub(d,mul(n,2*dot(d,n)));r=nrm(add(r,mul(sphere_(s),al*.9f)));if(dot(r,n)<=0)break;d=r;if(m.m>.5f)th=had(th,f0);}
  else{d=nrm(add(n,mul(sphere_(s),.999f)));th=had(th,mul(m.a,1-m.m*.0f));}
  float mt=mx(th.x,mx(th.y,th.z));if(mt<.03f)break;o=q;}
 return col;}
int main(int c,char**a){SC=atoi(a[1]);int W=atoi(a[2]),Hh=W*2/3,N=atoi(a[3]);HOT=c>5?atoi(a[5]):0;omp_set_num_threads(c>6?atoi(a[6]):7);const char*P=SC==0?"a":SC==1?"b":"c";char n[64];static const char*S[]={"title","play","rules","quit","morris"};for(int i=0;i<5;i++){sprintf(n,"%s_%s",P,(SC==2&&i==0)?"nine":S[i]);if(SC==0)sprintf(n,"b_%s",S[i]);load(i,n);}if(getenv("SGA"))SGA=atof(getenv("SGA"));if(getenv("SGY"))SGY=atof(getenv("SGY"));if(getenv("SGZ"))SGZ=atof(getenv("SGZ"));if(getenv("KEY"))KEY=atof(getenv("KEY"));if(getenv("FILL"))FILL=atof(getenv("FILL"));if(getenv("LEFT"))LEFT=atof(getenv("LEFT"));
 int cr[4]={0};if(c>10)for(int i=0;i<4;i++)cr[i]=atoi(a[7+i]);V eye,at,up=v(0,1,0);float fov;
 if(SC==0){static const char*M[]={"two","computer","back","easy","medium","hard","p1","p2","menu","rules2","win1","win2","winc","draw","ink","red"};for(int i=0;i<16;i++){char q[40];sprintf(q,"b_%s",M[i]);load(5+i,q);}
  if(getenv("AT"))AT=atof(getenv("AT"));if(getenv("PAGE"))PAGE=atoi(getenv("PAGE"));if(getenv("LIT"))LIT=atoi(getenv("LIT"));if(getenv("WIN"))WIN=atoi(getenv("WIN"));if(getenv("RULES"))RULES=1;if(getenv("SEL"))SEL=atoi(getenv("SEL"));if(getenv("DEST")){char*q=getenv("DEST");while(*q){DEST[NDEST++]=strtol(q,&q,10);while(*q==' ')q++;}}pose(getenv("STATE"));
  float e=ez(.06f,1.0f),D=mix(14.56f,11.3f,e),P=mix(.8997f,1.295f,e);at=v(.1f,0,mix(-.05f,1.0f,e));eye=add(at,v(0,D*sinf(P),D*cosf(P)));fov=37;fl[0]=(F){v(CX+.02f,1.98f,CZ),.42f,1};nf=1;
  li[0]=(L){v(CX,2.45f,CZ),mul(v(1,.56f,.22f),mix(125,185,e)),.14f};li[1]=(L){v(-8.5f,5.5f,2.5f),mul(v(1,.52f,.22f),mix(52,58,e)),1.4f};li[2]=(L){v(7.5f,8,-5),mul(v(.35f,.5f,1),8),1.2f};li[3]=(L){v(.5f,8.5f,mix(3.5f,1.2f,e)),mul(v(1,.7f,.42f),mix(24,50,e)),mix(1.2f,2.2f,e)};nl=4;amb0=v(.020f,.012f,.008f);amb1=v(.035f,.026f,.026f);}
 else if(SC==1){eye=v(0,.15f,14.2f);at=v(0,.36f,0);fov=32.5f;for(int s=0;s<2;s++){float x=s?4.75f:-4.75f;fl[s]=(F){v(x,.44f,.8f),.80f,s*3.f+1};li[s]=(L){v(x,1.0f,1.05f),mul(v(1,.50f,.17f),19),.2f};}nf=2;li[2]=(L){v(0,4.0f,9.5f),mul(v(1,.62f,.34f),80),1.8f};li[3]=(L){v(-5,8,6),mul(v(.3f,.45f,1),34),1.0f};nl=4;amb0=v(.010f,.008f,.010f);amb1=v(.018f,.024f,.045f);}
 else{eye=v(0,-.9f,15.4f);at=v(0,-.03f,0);fov=30.6f;nf=0;li[0]=(L){v(-5.4f,4.6f,3.4f),mul(v(1,.56f,.22f),62),.25f};li[1]=(L){v(6.5f,-3.5f,6.5f),mul(v(1,.5f,.2f),36),1.4f};li[2]=(L){v(4,6,5),mul(v(.4f,.55f,1),16),1.0f};li[3]=(L){v(0,1.5f,8.0f),mul(v(1,.72f,.45f),30),1.6f};nl=4;amb0=v(.02f,.012f,.008f);amb1=v(.04f,.028f,.022f);}
 V f=nrm(sub(at,eye)),r=nrm(cross(f,up)),u=cross(r,f);float k=tanf(fov*.5f*3.14159265f/180);if(getenv("PIX")){for(int i=0;i<24+36;i++){V w=i<24?onboard(i):slot((i-24)/18,((i-24)/9)%2,(i-24)%9);if(i<24)w.y=.50f;V e=sub(w,eye);float z=dot(e,f);printf("%d %.4f %.1f %.1f\n",i,1/z,(dot(e,r)/z/(k*1.5f)*.5f+.5f)*W,(.5f-dot(e,u)/z/k*.5f)*Hh);}return 0;}float*im=calloc((size_t)W*Hh*10,4);double t0=omp_get_wtime();
#pragma omp parallel for schedule(dynamic,2)
 for(int y=0;y<Hh;y++)for(int x=0;x<W;x++){if(c>10&&(x<cr[0]||y<cr[1]||x>=cr[2]||y>=cr[3]))continue;U s=(U)(y*W+x)*9781u+12345u;rnd(&s);V C=v(0,0,0),A=C,Nn=C;float Z=0;for(int i=0;i<N;i++){float sx=((x+rnd(&s))/W*2-1)*k*1.5f,sy=(1-(y+rnd(&s))/Hh*2)*k;V d=nrm(add(f,add(mul(r,sx),mul(u,sy))));V fa=v(1,1,1),fn=v(0,0,0);float fz;V q=trace(eye,d,&s,&fa,&fn,&fz);float m=mx(q.x,mx(q.y,q.z));if(m>12)q=mul(q,12/m);if(!(m==m))q=v(0,0,0);C=add(C,q);A=add(A,fa);Nn=add(Nn,fn);Z+=mn(fz,60);}
  float*o=im+((size_t)y*W+x)*10,z=1.f/N;o[0]=C.x*z;o[1]=C.y*z;o[2]=C.z*z;o[3]=A.x*z;o[4]=A.y*z;o[5]=A.z*z;o[6]=Nn.x*z;o[7]=Nn.y*z;o[8]=Nn.z*z;o[9]=Z*z;}
 FILE*q=fopen(a[4],"wb");int hd[2]={W,Hh};fwrite(hd,4,2,q);fwrite(im,4,(size_t)W*Hh*10,q);
 int cnt=nf;fwrite(&cnt,4,1,q);for(int i=0;i<nf;i++){V e=sub(fl[i].p,eye);float zc=dot(e,f);float o[5]={(dot(e,r)/zc/(k*1.5f)*.5f+.5f)*W,(.5f-dot(e,u)/zc/k*.5f)*Hh,fl[i].s/zc/k*.5f*Hh,zc,fl[i].seed};fwrite(o,4,5,q);}fclose(q);printf("scene %d %dx%d %d samples: %.1f s\n",SC,W,Hh,N,omp_get_wtime()-t0);return 0;}
