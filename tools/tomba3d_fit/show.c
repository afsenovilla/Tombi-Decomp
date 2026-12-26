/* tools/tomba3d_fit: pairs of drawing and model, as a .ppm (run.sh) */
#include "fit.h"
/* show IN OUT.rgb cols zoom [frames]: pairs sprite, model */
int main(int c,char**v){init(getenv("T2_DISC"));sprites();static P p[400];static u8 have[400];loadp(v[1],p,have);static int ey[400],mo[400];{FILE*f=fopen("build/t3dfit/faces.txt","r");int a,b,c;while(fscanf(f,"%d %d %d",&a,&b,&c)==3)ey[a]=b,mo[a]=c;}int cols=atoi(v[3]),z=atoi(v[4]),w=66,h=66;int list[400],n=0;
 for(int i=0;i<nspr;i++){int want=c<6;for(int j=5;j<c;j++)if(atoi(v[j])==spr[i].frame)want=1;if(want&&have[spr[i].frame])list[n++]=i;}
 int rows=(n+cols-1)/cols,W=cols*w*2*z,H=rows*h*z;u8*im=malloc(W*H*3);for(int i=0;i<W*H;i++)im[3*i]=58,im[3*i+1]=62,im[3*i+2]=84;
 for(int k=0;k<n;k++){Spr*s=&spr[list[k]];P*q=&p[s->frame];int bx=k%cols*w*2*z,by=k/cols*h*z;int ox=(s->box[0]+s->box[2])/2-w/2,oy=(s->box[1]+s->box[3])/2-h/2;
  for(int y=0;y<h*z;y++)for(int x=0;x<w*z;x++){int u=ox+x/z,t=oy+y/z;if(u<0||t<0||u>=N||t>=N)continue;u8*a=s->rgba+4*(t*N+u);if(a[3])memcpy(im+3*((by+y)*W+bx+x),a,3);}
  M3 rot[NP];float pos[NP][3];skel(q,rot,pos);float*Z=malloc(4*w*z*h*z);for(int i=0;i<w*z*h*z;i++)Z[i]=1e9;
  for(int i=0;i<NP;i++){const Mesh*g=&mesh[part_mesh(i,s->frame)];float sc=i==1?HEAD:1;
   for(int f=0;f<g->n;f++){const Face*e=&g->f[f];float V[4][3];for(int j=0;j<e->n;j++){float r[3];for(int a=0;a<3;a++)r[a]=rot[i][a][0]*e->v[j][0]*sc+rot[i][a][1]*e->v[j][1]*sc+rot[i][a][2]*e->v[j][2]*sc+pos[i][a];proj(r,V[j]);V[j][2]=r[2];V[j][0]=(V[j][0]-X0-ox)*z;V[j][1]=(V[j][1]-Y0-oy)*z;}
    for(int k2=0;k2<e->n-2;k2++){static const u8 half[2][3]={{0,1,2},{1,3,2}};const u8*Q=half[k2];float*A=V[Q[0]],*B=V[Q[1]],*C=V[Q[2]];float D=(B[0]-A[0])*(C[1]-A[1])-(B[1]-A[1])*(C[0]-A[0]);if(D<=0)continue;
     for(int y=fmax(0,floor(fmin(A[1],fmin(B[1],C[1]))));y<=fmax(A[1],fmax(B[1],C[1]))&&y<h*z;y++)for(int x=fmax(0,floor(fmin(A[0],fmin(B[0],C[0]))));x<=fmax(A[0],fmax(B[0],C[0]))&&x<w*z;x++){float X=x+.5,Y=y+.5,a=((B[0]-X)*(C[1]-Y)-(B[1]-Y)*(C[0]-X))/D,b=((C[0]-X)*(A[1]-Y)-(C[1]-Y)*(A[0]-X))/D,d=1-a-b;if(a<0||b<0||d<0)continue;float zz=a*A[2]+b*B[2]+d*C[2];if(zz>=Z[y*w*z+x])continue;
      int u=a*e->uv[Q[0]][0]+b*e->uv[Q[1]][0]+d*e->uv[Q[2]][0]+.01,t=a*e->uv[Q[0]][1]+b*e->uv[Q[1]][1]+d*e->uv[Q[2]][1]+.01;if(i==1){int r=e->clut==eye_row?ey[s->frame]:e->clut==skin_row&&mo[s->frame]!=2?mo[s->frame]:0;if(r){u+=(e->clut==eye_row?EYE_STEP:MUZZLE_STEP)*(r%3);t+=48*(r/3);}}int px=tex[CLUTS+e->clut][tex[t][u/4]>>(u%4*4)&15];if(!px)continue;Z[y*w*z+x]=zz;
      for(int r=0;r<3;r++){float l=a*e->c[Q[0]][r]+b*e->c[Q[1]][r]+d*e->c[Q[2]][r];int o=(px>>5*r&31)*8.22f*l/128;im[3*((by+y)*W+bx+w*z+x)+r]=o>255?255:o;}}}}}
  free(Z);}
 FILE*o=fopen(v[2],"wb");fprintf(o,"P6 %d %d 255\n",W,H);fwrite(im,3,W*H,o);for(int k=0;k<n;k++)printf("%d ",spr[list[k]].frame);}
