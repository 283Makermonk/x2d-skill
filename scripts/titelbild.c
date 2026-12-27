/* Titelbild aus einer STL rendern (1600x1200, weiches Licht, Schatten).
   gcc -O3 -march=native -ffast-math -fopenmp titelbild.c -o titelbild -lm
   ./titelbild teil.stl bild.ppm [R G B [Azimut Hoehe]]   (Farbe linear 0..1, Winkel in Grad) */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct{float x,y,z;}V;
typedef struct{V a,e1,e2,n,c;}Tri;
typedef struct{V lo,hi;int l,r,s,n;}Node;
static Tri*T;static Node*N;static int nt,nn;
static inline V add(V a,V b){return (V){a.x+b.x,a.y+b.y,a.z+b.z};}
static inline V sub(V a,V b){return (V){a.x-b.x,a.y-b.y,a.z-b.z};}
static inline V mul(V a,float s){return (V){a.x*s,a.y*s,a.z*s};}
static inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline V nrm(V a){float l=sqrtf(dot(a,a));return l>0?mul(a,1/l):a;}
static V cr(V a,V b){return (V){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static V mn(V a,V b){return (V){fminf(a.x,b.x),fminf(a.y,b.y),fminf(a.z,b.z)};}
static V mx(V a,V b){return (V){fmaxf(a.x,b.x),fmaxf(a.y,b.y),fmaxf(a.z,b.z)};}
static float rnd(unsigned*s){*s^=*s<<13;*s^=*s>>17;*s^=*s<<5;return (*s&0xffffff)/16777216.f;}
static int axis;
static int cmp(const void*p,const void*q){const float*a=&((const Tri*)p)->c.x,*b=&((const Tri*)q)->c.x;return (a[axis]>b[axis])-(a[axis]<b[axis]);}
static int build(int s,int n){
 int id=nn++;V lo={1e30f,1e30f,1e30f},hi={-1e30f,-1e30f,-1e30f};
 for(int i=s;i<s+n;i++){V a=T[i].a,b=add(a,T[i].e1),c=add(a,T[i].e2);lo=mn(lo,mn(a,mn(b,c)));hi=mx(hi,mx(a,mx(b,c)));}
 N[id]=(Node){lo,hi,0,0,s,n};
 if(n>4){V d=sub(hi,lo);axis=d.x>d.y?(d.x>d.z?0:2):(d.y>d.z?1:2);qsort(T+s,n,sizeof(Tri),cmp);
  int l=build(s,n/2),r=build(s+n/2,n-n/2);N[id].l=l;N[id].r=r;N[id].n=0;}
 return id;}
static int mesh(V o,V d,float*t,V*nor){
 V i={1/d.x,1/d.y,1/d.z};int st[64],sp=0,hit=0;st[sp++]=0;
 while(sp){Node*b=&N[st[--sp]];
  V a=sub(b->lo,o),c=sub(b->hi,o);a=(V){a.x*i.x,a.y*i.y,a.z*i.z};c=(V){c.x*i.x,c.y*i.y,c.z*i.z};
  V p=mn(a,c),q=mx(a,c);
  if(fmaxf(fmaxf(p.x,p.y),fmaxf(p.z,0))>fminf(fminf(q.x,q.y),fminf(q.z,*t)))continue;
  if(!b->n){st[sp++]=b->l;st[sp++]=b->r;continue;}
  for(int k=b->s;k<b->s+b->n;k++){Tri*r=&T[k];V pv=cr(d,r->e2);float det=dot(r->e1,pv);if(fabsf(det)<1e-9f)continue;
   float iv=1/det;V tv=sub(o,r->a);float u=dot(tv,pv)*iv;if(u<-1e-5f||u>1.00001f)continue;
   V qv=cr(tv,r->e1);float v=dot(d,qv)*iv;if(v<-1e-5f||u+v>1.00001f)continue;
   float s=dot(r->e2,qv)*iv;if(s>1e-3f&&s<*t){*t=s;*nor=dot(r->n,d)>0?mul(r->n,-1):r->n;hit=1;}}}
 return hit;}
static int scene(V o,V d,float*t,V*n){int id=0;
 if(d.z<-1e-6f){float s=-o.z/d.z;if(s>1e-3f&&s<*t){*t=s;*n=(V){0,0,1};id=1;}}
 if(mesh(o,d,t,n))id=2;return id;}
static void load(const char*p){
 FILE*f=fopen(p,"rb");if(!f){perror(p);exit(1);}
 fseek(f,0,SEEK_END);long len=ftell(f);rewind(f);char*b=malloc(len+1);
 if(fread(b,1,len,f)!=(size_t)len)exit(1);b[len]=0;fclose(f);
 unsigned n=0;if(len>=84)memcpy(&n,b+80,4);
 if(len>=84&&84+50L*n==len){nt=n;T=malloc(nt*sizeof(Tri));
  for(int i=0;i<nt;i++){V v[3];memcpy(v,b+96+50L*i,36);T[i].a=v[0];T[i].e1=v[1];T[i].e2=v[2];}}
 else{int cap=1024,k=0;V*v=malloc(cap*sizeof(V));char*s=b;
  while((s=strstr(s,"vertex"))){s+=6;if(k==cap)v=realloc(v,(cap*=2)*sizeof(V));if(sscanf(s,"%f %f %f",&v[k].x,&v[k].y,&v[k].z)==3)k++;}
  nt=k/3;T=malloc(nt*sizeof(Tri));for(int i=0;i<nt;i++){T[i].a=v[3*i];T[i].e1=v[3*i+1];T[i].e2=v[3*i+2];}}
 if(nt<1){fprintf(stderr,"keine Dreiecke\n");exit(1);}}
int main(int argc,char**argv){
 if(argc<3){fprintf(stderr,"titelbild teil.stl bild.ppm [R G B]\n");return 1;}
 load(argv[1]);
 V lo={1e30f,1e30f,1e30f},hi={-1e30f,-1e30f,-1e30f};
 for(int i=0;i<nt;i++){V v[3]={T[i].a,T[i].e1,T[i].e2};for(int k=0;k<3;k++){lo=mn(lo,v[k]);hi=mx(hi,v[k]);}}
 V sh={(lo.x+hi.x)/2,(lo.y+hi.y)/2,lo.z},d0=sub(hi,lo);
 for(int i=0;i<nt;i++){V a=sub(T[i].a,sh),b=sub(T[i].e1,sh),c=sub(T[i].e2,sh);
  T[i].a=a;T[i].e1=sub(b,a);T[i].e2=sub(c,a);T[i].n=nrm(cr(T[i].e1,T[i].e2));T[i].c=mul(add(a,add(b,c)),1.f/3);}
 N=malloc(2*nt*sizeof(Node));build(0,nt);
 int W=1600,H=1200,S=8;unsigned char*img=malloc(W*H*3);
 float az=(argc>7?atof(argv[6]):32)*M_PI/180,el=(argc>7?atof(argv[7]):34)*M_PI/180,rad=0.5f*sqrtf(dot(d0,d0));
 V dir={sinf(az)*cosf(el),-cosf(az)*cosf(el),sinf(el)},tg={0,0,d0.z*0.3f};
 V f=mul(dir,-1),r=nrm(cr(f,(V){0,0,1})),u=cr(r,f);float fov=tanf(9.6f*M_PI/180);
 /* Abstand so, dass alle Ecken ins Bild passen */
 float dist=0;
 for(int i=0;i<nt;i++){V v[3]={T[i].a,add(T[i].a,T[i].e1),add(T[i].a,T[i].e2)};
  for(int k=0;k<3;k++){V p=sub(v[k],tg);float z=dot(p,dir);
   float need=z+fmaxf(fabsf(dot(p,r))/(fov*W/H),fabsf(dot(p,u))/fov)/0.82f;if(need>dist)dist=need;}}
 V eye=add(tg,mul(dir,dist));
 V L=nrm((V){0.62f,-0.18f,0.70f}),t1=nrm(cr(L,(V){0,0,1})),t2=cr(L,t1);
 V col={0.93f,0.27f,0.045f},bg={0.80f,0.80f,0.79f};
 if(argc>5)col=(V){atof(argv[3]),atof(argv[4]),atof(argv[5])};
 #pragma omp parallel for schedule(dynamic)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){unsigned seed=(y*W+x)*2654435761u+1;V sum={0,0,0};
  for(int i=0;i<S;i++)for(int j=0;j<S;j++){
   float px=(2*(x+(i+rnd(&seed))/S)/W-1)*fov*W/H,py=(1-2*(y+(j+rnd(&seed))/S)/H)*fov;
   V d=nrm(add(f,add(mul(r,px),mul(u,py))));float t=1e9f;V n;int id=scene(eye,d,&t,&n);V c=bg;
   if(id){V p=add(eye,mul(d,t)),po=add(p,mul(n,0.02f));
    float a=rnd(&seed)*6.2832f,rr=sqrtf(rnd(&seed))*0.22f;
    V ld=nrm(add(L,add(mul(t1,rr*cosf(a)),mul(t2,rr*sinf(a)))));
    float ts=1e9f;V m;float lit=0;if(dot(n,ld)>0&&!scene(po,ld,&ts,&m))lit=dot(n,ld);
    float u1=rnd(&seed),ph=rnd(&seed)*6.2832f,s=sqrtf(u1);
    V a1=nrm(cr(n,fabsf(n.z)<0.9f?(V){0,0,1}:(V){1,0,0})),a2=cr(n,a1);
    V ad=add(mul(n,sqrtf(1-u1)),add(mul(a1,s*cosf(ph)),mul(a2,s*sinf(ph))));
    float far=rad*0.6f,ta=far;V m2;float ao=scene(po,ad,&ta,&m2)?ta/far:1;
    float amb=0.34f*(0.3f+0.7f*ao);
    if(id==1){float k=(amb+0.8f*lit)/(0.34f+0.8f*L.z);float fade=fminf(1,fmaxf(0,(sqrtf(p.x*p.x+p.y*p.y)-rad)/(rad*1.6f)));k=k+(1-k)*fade;c=mul(bg,k);}
    else{float k=amb+0.92f*lit;V h=nrm(sub(L,d));float spc=lit>0?0.10f*powf(fmaxf(0,dot(n,h)),30):0;
     c=(V){col.x*k+spc,col.y*k+spc,col.z*k+spc};}}
   sum=add(sum,c);}
  V c=mul(sum,1.f/(S*S));float v[3]={c.x,c.y,c.z};
  for(int k=0;k<3;k++)img[(y*W+x)*3+k]=(unsigned char)(255*powf(fminf(1,fmaxf(0,v[k])),1/2.2f)+0.5f);}
 FILE*o=fopen(argv[2],"wb");fprintf(o,"P6\n%d %d\n255\n",W,H);fwrite(img,1,W*H*3,o);fclose(o);return 0;}
