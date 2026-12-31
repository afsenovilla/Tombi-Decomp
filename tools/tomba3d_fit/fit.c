/* tools/tomba3d_fit: first pass: every drawing against all the poses of the second game, then joint by joint (run.sh) */
#include "fit.h"
#include <time.h>
static unsigned rs=1;static float rnd(void){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return (rs&0xffffff)/16777216.f;}
/* Random number near 0, with a bell shape. */
static float gau(void){return (rnd()+rnd()+rnd()-1.5f)*1.6f;}
static P lib[2400];static int nlib;
/* Tells whether two poses are practically equal. */
static int same(const P*a,const P*b){for(int i=1;i<NP;i++)if(qang(a->q[i],b->q[i])>(i==1?.25f:.3f))return 0;return 1;}
/* Collects the poses from which to start. */
static void library(void){for(int k=0;k<pose_n;k++)for(int m=0;m<2;m++){P p={0};for(int i=0;i<NP;i++)memcpy(p.q[i],poses[k].rot[i],16);
   for(int i=0;i<NP;i++){int bad=0;for(int a=0;a<4;a++)if(!(fabsf(p.q[i][a])<=1.01f))bad=1;if(bad)goto no;}
   /* body relative to the root turn */ if(m)mirrorz(&p,&p);
   {int d=0;for(int j=0;j<nlib&&!d;j++){float r[4],s[4],a[4]={lib[j].q[0][0],-lib[j].q[0][1],-lib[j].q[0][2],-lib[j].q[0][3]},b[4]={p.q[0][0],-p.q[0][1],-p.q[0][2],-p.q[0][3]};qmul(r,a,lib[j].q[8]);qmul(s,b,p.q[8]);d=qang(r,s)<.3f&&same(&lib[j],&p);}
   if(!d)lib[nlib++]=p;} no:;}}
/* Cost of a pose in its best position. */
static float eval1(P*p,const Spr*s,const u8*half,int nh2,Buf*b){float cx=0,cy=0;P q=*p;q.x=q.y=0;render(&q,b,.5f,48,0,0,48,&cx,&cy);
  p->x=(s->box[0]+s->box[2]+1)/2.f+X0-cx;p->y=(s->box[1]+s->box[3]+1)/2.f+Y0-cy;int c=0;for(int i=0;i<48*48;i++){int m=b->c[i],t=half[i];if(m!=t)c+=(m==DARKC||t==DARKC)&&m&&t?0:(!m||!t)?3:2;}return c;}
/* Improves a pose by trying small changes. */
static void refine(P*p,const Spr*s,const P*anchor,Buf*b,const P*nbr[2],float nw,int it,float amp){float c=cost(p,s,anchor,b,nbr,nw);
  for(int k=0;k<it;k++){P t=*p;float a=amp*(1-.9f*k/it)*(rnd()<.2f?2:1);int m=rnd()*19;
    if(m<NP){float d[4];float x=gau(),y=gau(),z=gau();float l=sqrtf(x*x+y*y+z*z)+1e-6f;qaxis(d,x/l,y/l,z/l,l*a);qmul(t.q[m],t.q[m],d);if(m==0&&rnd()<.6f)qmul(t.q[8],t.q[8],d);
       if(rnd()<.35f){int n=rnd()*NP;qaxis(d,0,0,1,gau()*a);if(n<2||n>4&&n<0)qmul(t.q[n],t.q[n],d);else{x=gau();y=gau();z=gau();l=sqrtf(x*x+y*y+z*z)+1e-6f;qaxis(d,x/l,y/l,z/l,l*a);qmul(t.q[n],t.q[n],d);}qnorm(t.q[n]);}qnorm(t.q[m]);qnorm(t.q[8]);}
    else {t.x+=gau()*4*a;t.y+=gau()*4*a;if(rnd()<.5f){int n=rnd()*2;float d[4];qaxis(d,0,0,1,gau()*a);qmul(t.q[n*8],d,t.q[n*8]);qnorm(t.q[n*8]);}}
    float e=cost(&t,s,anchor,b,nbr,nw);if(e<c){c=e;*p=t;}}
  p->cost=c;}
#define TOP 10
/* Finds the pose that best matches one sprite. */
static P fitone(const Spr*s,int seed){cur_frame=s->frame;rs=seed*7919+17;Buf*b=malloc(sizeof*b);u8 half[48*48];memset(half,0,sizeof half);
  float bx=(s->box[0]+s->box[2]+1)/2.f,by=(s->box[1]+s->box[3]+1)/2.f;
  for(int y=0;y<48;y++)for(int x=0;x<48;x++){int n[NC]={0};for(int j=0;j<4;j++){int u=bx+(x-24)*2+(j&1)+0.f,v=by+(y-24)*2+(j>>1);if(u>=0&&v>=0&&u<N&&v<N)n[s->c[v*N+u]]++;else n[0]++;}int m=0;for(int c=1;c<NC;c++)if(n[c]>n[m])m=c;half[y*48+x]=m;}
  static struct{float c;P p;int l;}t[TOP];for(int i=0;i<TOP;i++)t[i].c=1e9;
  for(int l=0;l<nlib;l++)for(int yw=0;yw<16;yw++)for(int r=0;r<8;r++){ if(r&&(yw&1))continue; P p=lib[l];float a[4],c[4];qaxis(a,0,0,1,r*M_PI/4);qaxis(c,0,1,0,yw*M_PI/8);qmul(a,a,c);qmul(p.q[0],a,p.q[0]);qmul(p.q[8],a,p.q[8]);
     float vw=0;if(view[s->frame][0]<900){float d=seen(p.q[0],view[s->frame][0]),h[4];if(d<.6f)continue;qmul(h,p.q[0],p.q[1]);d+=seen(h,view[s->frame][1]);vw=40*(2-d);}
     float e=vw+eval1(&p,s,half,0,b);int w=-1;for(int i=0;i<TOP;i++)if(t[i].c<1e9&&t[i].l==l&&qang(t[i].p.q[0],p.q[0])<.8f)w=i;if(w<0){w=0;for(int i=1;i<TOP;i++)if(t[i].c>t[w].c)w=i;}
     if(e<t[w].c){t[w].c=e;t[w].p=p;t[w].l=l;}}
  P best;best.cost=1e9;const P*no[2]={0,0};
  for(int i=0;i<TOP;i++){P p=t[i].p,an=p;refine(&p,s,&an,b,no,0,500,.35f);
    for(int round=0;round<2;round++)for(int g=0;g<4;g++){static const int G[4]={2,5,9,12};float c=cost(&p,s,&an,b,no,0);P bp=p,ba=an;
      for(int l=0;l<nlib;l+=3){int k=l+(round+g)%3;if(k>=nlib)break;P q=p,a=an;for(int j=0;j<3;j++){memcpy(q.q[G[g]+j],lib[k].q[G[g]+j],16);memcpy(a.q[G[g]+j],lib[k].q[G[g]+j],16);}float e=cost(&q,s,&a,b,no,0);if(e<c-3){c=e;bp=q;ba=a;}}
      p=bp;an=ba;refine(&p,s,&an,b,no,0,250,.2f);}
    refine(&p,s,&an,b,no,0,1500,.25f);if(p.cost<best.cost)best=p;}
  free(b);return best;}
/* Fits the 3D model to the sprites. */
int main(int c,char**v){init(getenv("T2_DISC"));sprites();hints("tools/tomba3d_fit/hints.txt");views();library();int part=atoi(v[1]),of=atoi(v[2]);FILE*o=fopen(v[3],"w");
  fprintf(stderr,"lib %d\n",nlib);int k=0;clock_t t0=clock();
  for(int i=0;i<nspr;i++){int want=c<5;for(int j=4;j<c;j++)if(atoi(v[j])==spr[i].frame)want=1;if(!want||spr[i].frame==339||spr[i].frame>=346&&spr[i].frame<370||(k++%of)!=part)continue;P p=fitone(&spr[i],spr[i].frame);save(o,spr[i].frame,&p);fprintf(stderr,"%d %.0f  %.1fs\n",spr[i].frame,p.cost,(double)(clock()-t0)/CLOCKS_PER_SEC);}}
