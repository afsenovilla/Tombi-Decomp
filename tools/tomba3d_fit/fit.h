/* tools/tomba3d_fit: the model drawn as classes of colour over a drawing, and how far the two are apart (run.sh) */
#define T3D_FIT
#include "../../port2/runtime/tomba3d.c"
#include <stdarg.h>
#include <math.h>
int port_frame; void port_printf(const char*f,...){} char*CURRENT_OT;void*NEXT_PRIM;unsigned char*PLAYER_EXT;int PLAYER_ANIM_TABLE[90];
#define N 128
#define NP 15
enum {BG,HAIRC,SKINC,CLOTHC,WHITEC,DARKC,NC};
typedef struct { float q[NP][4], x, y, cost; } P;
static u8 cls[11][136][256];
/* Kind of colour (skin, hair and so on) of a pixel. */
static u8 ctex(int r,int g,int b){ int hi=fmax(r,fmax(g,b)),lo=fmin(r,fmin(g,b));
  if(hi<48)return DARKC; if(lo>200)return WHITEC; if(g>r)return CLOTHC; if(b>g+8)return HAIRC; return SKINC; }
static int cur_frame;
/* Tells whether a frame shows the hand open. */
static int openhand(int f){return f==52||f>=106&&f<=108||f>=118&&f<=122||f>=201&&f<=205||f>=320&&f<=323||f>=61&&f<=64||f>=71&&f<=94||f>=101&&f<=104||f>=109&&f<=117||f>=125&&f<=129||f>=136&&f<=138||f>=192&&f<=195||f>=206&&f<=208||f>=209&&f<=214||f>=223&&f<=227||f>=250&&f<=252||f>=281&&f<=287||f>=290&&f<=319&&f!=293||f>=329&&f<=334||f==338||f>=340&&f<=345||f>=53&&f<=59||f>=219&&f<=221;}
/* Tells whether a frame shows the mouth open. */
static int openmouth(int f){static signed char m[400];if(!m[0]){FILE*q=fopen("build/t3dfit/faces.txt","r");int a,b,c;while(fscanf(q,"%d %d %d",&a,&b,&c)==3)m[a]=open_head(c)?1:-1;fclose(q);}return m[f]>0;}
/* Mesh that a part of the body uses in a frame. */
static int part_mesh(int i,int f){return i==1&&openmouth(f)?18:(i==4||i==7)&&openhand(f)?OPEN_HAND+(i==7):i;}
/* Loads the model and prepares the tables. */
static void init(const char*d){ port_tomba3d_path=d; if(load()<0)exit(1);
  for(int k=0;k<clut_n;k++)for(int v=0;v<136;v++)for(int u=0;u<256;u++){int i=tex[v][u/4]>>(u%4*4)&15,c=tex[CLUTS+k][i]; cls[k][v][u]=ctex((c&31)<<3,(c>>5&31)<<3,(c>>10&31)<<3); if(k==eye_row&&i==0)cls[k][v][u]=DARKC;} }
/* Multiplies two rotations. */
static void qmul(float*o,const float*a,const float*b){float r[4]={a[0]*b[0]-a[1]*b[1]-a[2]*b[2]-a[3]*b[3],a[0]*b[1]+a[1]*b[0]+a[2]*b[3]-a[3]*b[2],a[0]*b[2]-a[1]*b[3]+a[2]*b[0]+a[3]*b[1],a[0]*b[3]+a[1]*b[2]-a[2]*b[1]+a[3]*b[0]};memcpy(o,r,16);}
/* Rotation round an axis. */
static void qaxis(float*o,float x,float y,float z,float a){float s=sinf(a/2);o[0]=cosf(a/2);o[1]=x*s;o[2]=y*s;o[3]=z*s;}
/* Brings a rotation to length 1. */
static void qnorm(float*q){float n=1/sqrtf(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]);for(int i=0;i<4;i++)q[i]*=n;}
/* Angle between two rotations. */
static float qang(const float*a,const float*b){float d=fabsf(a[0]*b[0]+a[1]*b[1]+a[2]*b[2]+a[3]*b[3]);return d>=1?0:2*acosf(d);}
static const int SWAP[NP]={0,1,5,6,7,2,3,4,8,12,13,14,9,10,11};
/* Pose seen from the other side. */
static void mirrorz(P*o,const P*a){P r=*a;for(int i=0;i<NP;i++){const float*q=a->q[SWAP[i]];r.q[i][0]=q[0];r.q[i][1]=-q[1];r.q[i][2]=-q[2];r.q[i][3]=q[3];}*o=r;}
/* no part of an arm turns about its own bone (z), and a hand bends no more than 28 degrees, 50 an open one: the drawings do not
   say how an arm is turned, and hands went round the wrist (table.py arms() does the same to what is written) */
static void arms(P*p,int f){for(int s=2;s<=5;s+=3){for(int i=s;i<s+3;i++){float*q=p->q[i],w=q[0],z=q[3],n=sqrtf(w*w+z*z);if(n<1e-4f)w=1,z=0;else w/=n,z/=n;
    float u[4]={w,0,0,-z},t[4]={w,0,0,z};qmul(q,q,u);if(i<s+2)qmul(p->q[i+1],t,p->q[i+1]);}
  float*h=p->q[s+2];if(h[0]<0)for(int a=0;a<4;a++)h[a]=-h[a];float m=(openhand(f)?25:14)*M_PI/180,l=sqrtf(h[1]*h[1]+h[2]*h[2]);if(l>sinf(m)){float k=sinf(m)/l;h[0]=cosf(m);h[1]*=k;h[2]*=k;}h[3]=0;}}
/* Limb that a part belongs to; -1 for the body. */
static int limb(int i){return i>=2&&i<=4?0:i>=5&&i<=7?1:i>=9&&i<=11?2:i>=12?3:-1;}
/* Position and rotation of every part of a pose. */
static void skel(const P*p,M3*rot,float(*pos)[3]){
  for(int i=0;i<NP;i++){int up=tree[i][0];M3 r;matrix(r,p->q[i]);
    if(up<0||up==0&&0){memcpy(rot[i],r,sizeof r);pos[i][0]=p->x/SCALE+(i==8?0:0);pos[i][1]=p->y/SCALE;pos[i][2]=0;continue;}
    mul(rot[i],rot[up],r); float t[3]={tree[i][1],tree[i][2],tree[i][3]};
    for(int a=0;a<3;a++)pos[i][a]=pos[up][a]+rot[up][a][0]*t[0]+rot[up][a][1]*t[1]+rot[up][a][2]*t[2];}}
/* Projects a point to the picture. */
static void proj(const float*v,float*o){float k=SCALE*FAR_AWAY/(FAR_AWAY+v[2]);o[0]=v[0]*k;o[1]=v[1]*k;}
/* class + part buffers, S pixels per game pixel (0.5, 1..), origin at (ox,oy) */
typedef struct { u8 c[N*N], id[N*N]; float z[N*N]; int x0,y0,x1,y1; } Buf;
/* Draws a pose. */
static void render(const P*p,Buf*b,float S,int n,float ox,float oy,int centre,float*cx,float*cy){
  M3 rot[NP];float pos[NP][3];skel(p,rot,pos); static __thread float V[2400][4][3]; static __thread const Face*F[2400]; static __thread u8 I[2400]; int m=0;
  float lo[2]={1e9,1e9},hi[2]={-1e9,-1e9};
  for(int i=0;i<NP;i++){const Mesh*g=&mesh[part_mesh(i,cur_frame)];float k=i==1?HEAD:1;
    for(int f=0;f<g->n;f++){const Face*s=&g->f[f];for(int j=0;j<s->n;j++){float w[3];for(int a=0;a<3;a++)w[a]=rot[i][a][0]*s->v[j][0]*k+rot[i][a][1]*s->v[j][1]*k+rot[i][a][2]*s->v[j][2]*k+pos[i][a];
        proj(w,V[m][j]);V[m][j][2]=w[2];for(int a=0;a<2;a++){if(V[m][j][a]<lo[a])lo[a]=V[m][j][a];if(V[m][j][a]>hi[a])hi[a]=V[m][j][a];}}F[m]=s;I[m++]=i;}}
  if(centre){ox=(lo[0]+hi[0])/2-*cx; oy=(lo[1]+hi[1])/2-*cy; *cx=ox;*cy=oy; ox-=centre;oy-=centre;}
  memset(b->c,0,n*n);memset(b->id,255,n*n);for(int i=0;i<n*n;i++)b->z[i]=1e9;
  for(int k=0;k<m;k++)for(int h=0;h<F[k]->n-2;h++){static const u8 half[2][3]={{0,1,2},{1,3,2}};const u8*q=half[h];float X[3],Y[3],Z[3];
    for(int j=0;j<3;j++){X[j]=(V[k][q[j]][0]-ox)*S-.5f;Y[j]=(V[k][q[j]][1]-oy)*S-.5f;Z[j]=V[k][q[j]][2];}
    float A=(X[1]-X[0])*(Y[2]-Y[0])-(Y[1]-Y[0])*(X[2]-X[0]);if(A<=0)continue;A=1/A;
    int x0=ceilf(fminf(X[0],fminf(X[1],X[2]))),x1=floorf(fmaxf(X[0],fmaxf(X[1],X[2]))),y0=ceilf(fminf(Y[0],fminf(Y[1],Y[2]))),y1=floorf(fmaxf(Y[0],fmaxf(Y[1],Y[2])));
    if(x0<0)x0=0;if(y0<0)y0=0;if(x1>=n)x1=n-1;if(y1>=n)y1=n-1;
    const u8(*T)[256]=cls[F[k]->clut];const u8(*uv)[2]=F[k]->uv;
    for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){float a=((X[1]-x)*(Y[2]-y)-(Y[1]-y)*(X[2]-x))*A,c=((X[2]-x)*(Y[0]-y)-(Y[2]-y)*(X[0]-x))*A,d=1-a-c;if(a<-1e-4||c<-1e-4||d<-1e-4)continue;
      float z=a*Z[0]+c*Z[1]+d*Z[2];int o=y*n+x;if(z>=b->z[o])continue;b->z[o]=z;b->id[o]=I[k];
      b->c[o]=T[(int)(a*uv[q[0]][1]+c*uv[q[1]][1]+d*uv[q[2]][1]+.01f)][(int)(a*uv[q[0]][0]+c*uv[q[1]][0]+d*uv[q[2]][0]+.01f)];}}}
/* sprites */
typedef struct { int frame; u8 rgba[N*N*4], c[N*N]; float dt[NC][N*N], edge[N*N]; int n[NC], box[4]; } Spr;
static Spr*spr; static int nspr, X0, Y0;
/* Distance of each pixel to the shape. */
static void dist(const u8*on,float*d,int n){for(int i=0;i<n*n;i++)d[i]=on[i]?0:99;
  for(int y=0;y<n;y++)for(int x=0;x<n;x++){float*q=d+y*n+x;if(x)*q=fminf(*q,q[-1]+1);if(y){*q=fminf(*q,q[-n]+1);if(x)*q=fminf(*q,q[-n-1]+1.41f);if(x<n-1)*q=fminf(*q,q[-n+1]+1.41f);}}
  for(int y=n-1;y>=0;y--)for(int x=n-1;x>=0;x--){float*q=d+y*n+x;if(x<n-1)*q=fminf(*q,q[1]+1);if(y<n-1){*q=fminf(*q,q[n]+1);if(x<n-1)*q=fminf(*q,q[n+1]+1.41f);if(x)*q=fminf(*q,q[n-1]+1.41f);}}}
/* Reads the sprites to match. */
static void sprites(void){FILE*f=fopen("build/t3dfit/spr.raw","rb");int h[4];fread(h,4,4,f);nspr=h[0];X0=h[2];Y0=h[3];spr=calloc(nspr,sizeof*spr);
  for(int k=0;k<nspr;k++){Spr*s=&spr[k];fread(&s->frame,4,1,f);fread(s->rgba,1,N*N*4,f);s->box[0]=s->box[1]=999;s->box[2]=s->box[3]=-999;static u8 on[N*N];
    float lum[N*N];
    for(int i=0;i<N*N;i++){u8*q=s->rgba+4*i;int c=q[3]?ctex(q[0],q[1],q[2]):0;int fr=s->frame,y=i/N,x=i%N;
      if(q[3]&&fr>=231&&fr<=249&&c==HAIRC&&y+Y0>=-1)c=CLOTHC;
      if(fr>=340&&fr<=345&&c==WHITEC&&(y+Y0>-8||x+X0<-14||x+X0>16||y+Y0<-24))c=0;
      s->c[i]=c;s->n[c]++;lum[i]=c?q[0]*.4+q[1]*.6:255;if(c){s->box[0]=fmin(s->box[0],x);s->box[1]=fmin(s->box[1],y);s->box[2]=fmax(s->box[2],x);s->box[3]=fmax(s->box[3],y);}}
    for(int c=0;c<NC;c++){for(int i=0;i<N*N;i++)on[i]=s->c[i]==c||(c!=BG&&s->c[i]==DARKC);dist(on,s->dt[c],N);}
    for(int i=0;i<N*N;i++){int e=0;if(s->c[i]&&i>N&&i<N*N-N){if(s->c[i]==SKINC&&lum[i]<105)e=1;int nb[4]={1,-1,N,-N};for(int j=0;j<4;j++)if(s->c[i+nb[j]]!=s->c[i])e=1;}on[i]=e;}dist(on,s->edge,N);}
  fclose(f);}
typedef struct {int frame,part;float x,y,w;} Hint; static Hint hint[4000];static int nh;
/* Reads the hand-made hints. */
static void hints(const char*fn){FILE*f=fopen(fn,"r");char l[200];if(!f)return;while(fgets(l,200,f)){Hint*h=&hint[nh];h->w=1;if(sscanf(l,"%d %d %f %f %f",&h->frame,&h->part,&h->x,&h->y,&h->w)>=4)nh++;}fclose(f);}
static float view[400][3];
/* Reads the hand-made directions of view. */
static void views(void){FILE*f=fopen("tools/tomba3d_fit/views.txt","r");char l[200];while(fgets(l,200,f)){int k;float a,b,c=0;if(sscanf(l,"%d %f %f %f",&k,&a,&b,&c)>=3)view[k][0]=a,view[k][1]=b,view[k][2]=c;}fclose(f);}
static float seen(const float*q,float Y){M3 R;matrix(R,q);Y*=M_PI/180;return -R[2][0]*sinf(Y)+R[2][2]*cosf(Y);}   /* cos of the angle off the wanted view */
static const float MARK[NP][3]={[1]={0,-45,0},[4]={0,0,22},[7]={0,0,-22},[3]={0,0,0},[6]={0,0,0},[11]={12,8,0},[14]={12,8,0},[10]={0,0,0},[13]={0,0,0},[8]={0,0,0}};
/* How different a pose's drawing is from the sprite. */
static float image_cost(const P*p,const Spr*s,Buf*b){render(p,b,1,N,X0,Y0,0,0,0);float c=0;
  int x0=1,y0=1;for(int i=N;i<N*N-N;i++){int m=b->c[i],t=s->c[i];if(!m&&!t)continue;
    if(m!=t){ if(t==DARKC&&m)c+=.15f; else if(m==DARKC&&t)c+=.2f; else { if(m){float d=s->dt[m][i];c+=.6f+.25f*(d>8?8:d);} if(t)c+=t==WHITEC?4.f:1.0f; } }
    if(m==SKINC&&t==SKINC){int a=b->id[i];for(int j=0;j<2;j++){int k=i+(j?N:1),e=b->id[k];if(b->c[k]!=SKINC||e==a)continue;int la=limb(a),le=limb(e);if(la==le||fabsf(b->z[i]-b->z[k])<12)continue;float d=fminf(s->edge[i],s->edge[k]);c+=.35f*(d>4?4:d);}}}
  return c;}
/* Total cost of a pose: picture, joints and neighbouring frames. */
static float cost(const P*p,const Spr*s,const P*anchor,Buf*b,const P*nbr[2],float nw){cur_frame=s->frame;float c=image_cost(p,s,b);
  static const float W[NP]={0,30,18,30,14,18,30,14,25,18,40,20,18,40,20};
  if(view[s->frame][0]<900){if(view[s->frame][2]){M3 R;matrix(R,p->q[0]);float Y=view[s->frame][0]*M_PI/180,L=view[s->frame][2]*M_PI/180;   /* the body leans L degrees the way it faces, the hips do not */
      c+=3000*(2-R[0][2]*sinf(Y)-R[2][2]*cosf(Y)-(cosf(L)*R[1][1]-sinf(L)*(R[0][1]*cosf(Y)-R[2][1]*sinf(Y))));matrix(R,p->q[8]);c+=1500*(2-R[1][1]-R[0][2]*sinf(Y)-R[2][2]*cosf(Y));}
    else c+=150*(1-seen(p->q[0],view[s->frame][0]));float h[4];qmul(h,p->q[0],p->q[1]);{M3 R;matrix(R,h);if(s->frame==42||s->frame==278||s->frame==279||s->frame>=131&&s->frame<=135||s->frame>=269&&s->frame<=275||s->frame==189)c+=(R[1][1]<0?900:0)+500*R[0][1]*R[0][1];}c+=(s->frame==42||s->frame==278||s->frame==279||s->frame>=131&&s->frame<=135||s->frame==189||s->frame>=269&&s->frame<=275||s->frame>=215&&s->frame<=218?2500:150)*(1-seen(h,view[s->frame][1]));}
  if(anchor)for(int i=1;i<NP;i++){float a=i==8?0:qang(p->q[i],anchor->q[i]);c+=W[i]*a*a;}
  {float r[4]={p->q[0][0],-p->q[0][1],-p->q[0][2],-p->q[0][3]},d[4];qmul(d,r,p->q[8]);float a=2*acosf(fminf(1,fabsf(d[0])));c+=12*a*a;}
  if(nw>0)for(int j=0;j<2;j++)if(nbr[j])for(int i=0;i<NP;i++){float a=qang(p->q[i],nbr[j]->q[i]);c+=nw*a*a*(i==0||i==8?2:1);}
  M3 rot[NP];float pos[NP][3];int done=0;
  for(int h=0;h<nh;h++)if(hint[h].frame==s->frame){if(!done)skel(p,rot,pos),done=1;int k=hint[h].part;float w[3],o[2];for(int a=0;a<3;a++)w[a]=pos[k][a]+rot[k][a][0]*MARK[k][0]+rot[k][a][1]*MARK[k][1]+rot[k][a][2]*MARK[k][2];proj(w,o);float dx=o[0]-hint[h].x,dy=o[1]-hint[h].y,d=dx*dx+dy*dy;c+=hint[h].w*4*(d<100?d:100+(sqrtf(d)-10)*20);}
  return c;}
/* Writes a pose. */
static void save(FILE*f,int fr,const P*p){fprintf(f,"%d",fr);for(int i=0;i<(int)(sizeof*p/4);i++)fprintf(f," %.5g",((float*)p)[i]);fprintf(f,"\n");fflush(f);}
/* Reads the poses of a file. */
static int loadp(const char*fn,P*o,u8*have){FILE*f=fopen(fn,"r");if(!f)return 0;int fr,n=0;while(fscanf(f,"%d",&fr)==1){for(int i=0;i<(int)(sizeof(P)/4);i++)fscanf(f,"%f",(float*)&o[fr]+i);have[fr]=1;n++;}fclose(f);return n;}
