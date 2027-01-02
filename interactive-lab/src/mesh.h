#pragma once
namespace std {template<class E> struct initializer_list { const E *data; __SIZE_TYPE__ size_; constexpr const E* begin() const {return data;} constexpr const E* end() const {return data+size_;} };}
// Shared lab geometry and shading. Freestanding C++20, no runtime or asset dependencies.
using U = unsigned;
using Byte = unsigned char;
#define API extern "C" __attribute__((visibility("default")))
extern "C" void *memset(void *p,int v,__SIZE_TYPE__ n){
  auto b=(Byte*)p;for(__SIZE_TYPE__ i=0;i<n;i++)b[i]=v;return p;
}
extern "C" void *memcpy(void *p,const void *q,__SIZE_TYPE__ n){
  auto a=(Byte*)p;auto b=(const Byte*)q;for(__SIZE_TYPE__ i=0;i<n;i++)a[i]=b[i];return p;
}
constexpr float pi=3.141592654f,tau=pi*2;
float min(float a,float b){return a<b?a:b;}
float max(float a,float b){return a>b?a:b;}
float clamp(float x,float a=0,float b=1){return max(a,min(x,b));}
float absf(float x){return __builtin_fabsf(x);}
float root(float x){return __builtin_sqrtf(max(x,0));}
float floorf_(float x){return __builtin_floorf(x);}
float sin_(float x){
  x-=floorf_(x/tau+.5f)*tau;
  x=x>pi/2?pi-x:x< -pi/2?-pi-x:x;
  float a=x*x;
  return x*(1-a*(.16666667f-a*(.008333333f-a*(.0001984127f-a*(.00000275573f-a*.00000002505f)))));
}
float cos_(float x){return sin_(x+pi/2);}
float smooth(float t){t=clamp(t);return t*t*t*(10+t*(-15+6*t));}
struct V {
  float x=0,y=0,z=0;
  V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
  V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
  V operator*(float k)const{return{x*k,y*k,z*k};}
  V operator-()const{return {-x,-y,-z};}
};
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
float len(V a){return root(dot(a,a));}
V unit(V a){return a*(1/max(.000001f,len(a)));}
V mix(V a,V b,float t){return a+(b-a)*t;}
V rgb(U c){return {float(c>>16),float(c>>8&255),float(c&255)};}
U pack(V c){return 0xff000000u | U(clamp(c.x,0,255)) | U(clamp(c.y,0,255))<<8 | U(clamp(c.z,0,255))<<16;}
constexpr U porcelain=0xf8f6e9,alloy=0xb2c5c4,ink=0x113638,coal=0x203337,black=0x0f2329,
  fire=0xff692d,mint=0x69d8b0,red=0xf56449,chrome=0xd7e6e5,teal=0x0d6462;
constexpr int S=896;
static U image[maxPixels];
static float depth[maxPixels],sunZ[S*S];
static int W,H;
static V sun,camera,halfway;
struct View {
  V right,up,eye;
  float scale,ox,oy;
  V project(V p)const{return {ox+dot(p,right)*scale,oy-dot(p,up)*scale,dot(p,eye)};}
};
View view,light;
struct Face {V a,b,c;U color;};
static Face faces[86000];
static int count;
void tri(V a,V b,V c,U col){
  if(count<int(sizeof(faces)/sizeof(Face)))faces[count++]={a,b,c,col};
}
void quad(V a,V b,V c,V d,U col){tri(a,b,c,col);tri(a,c,d,col);}
void block(V p,V u,V v,V w,U col){
  V a=p-u-v,b=p+u-v,c=p+u+v,d=p-u+v;
  quad(a+w,b+w,c+w,d+w,col);quad(a-w,d-w,c-w,b-w,col);
  quad(a-w,b-w,b+w,a+w,col);quad(b-w,c-w,c+w,b+w,col);
  quad(c-w,d-w,d+w,c+w,col);quad(d-w,a-w,a+w,d+w,col);
}
void box(V p,float x,float y,float z,U c){block(p,X*(x/2),Y*(y/2),Z*(z/2),c);}
void frustum(V a,V b,float r,float r2,U c,int n=32,bool caps=true){
  V w=unit(b-a),u=unit(cross(w,absf(w.y)>.94f?X:Y)),v=cross(w,u),old=u;
  for(int i=1;i<=n;i++){
    float t=tau*i/n;
    V k=u*cos_(t)+v*sin_(t),p=a+old*r,q=a+k*r,h=b+k*r2,j=b+old*r2;
    quad(p,q,h,j,c);
    if(caps){tri(a,q,p,c);tri(b,j,h,c);}
    old=k;
  }
}
void rod(V a,V b,float r,U c,int n=28){frustum(a,b,r,r,c,n);}
void drum(V a,V b,float r,U c,float bevel=.02f,int n=80){
  V d=unit(b-a)*min(bevel,len(b-a)*.23f);
  frustum(a,a+d,r-bevel,r,c,n);frustum(a+d,b-d,r,r,c,n,false);frustum(b-d,b,r,r-bevel,c,n);
}
void cable(V a,V b,V c,V d,float r,U color){
  V last=a;
  for(int k=1;k<=20;k++){
    float t=k*.05f,s=1-t;
    V p=a*(s*s*s)+b*(3*t*s*s)+c*(3*t*t*s)+d*(t*t*t);
    V e=unit(p-last)*.007f;rod(last-e,p+e,r,color,10);last=p;
  }
}
void bolt(V p,V axis,float r=.035f){
  rod(p,p+axis*.018f,r,chrome,10);rod(p+axis*.018f,p+axis*.02f,r*.53f,coal,6);
}
constexpr U turned=0xa9b5bb,granite=0x394449,graphite=0x263138,glass=0x0f2241;
constexpr U diffusePanel=0xfffffe;
// Orthographic CPU rasterizer. Use a second depth buffer from the key light.
template<bool shadow> void raster(V a,V b,V c,U color){
  constexpr float eps=.00001f;
  const int w=shadow?S:W,h=shadow?S:H;
  auto z=shadow?sunZ:depth;
  V d=b-a,e=c-a;
  float det=d.x*e.y-d.y*e.x;
  if(absf(det)<eps)return;
  int x0=max(0,min(a.x,min(b.x,c.x))),x1=min(w-1,max(a.x,max(b.x,c.x)));
  int y0=max(0,min(a.y,min(b.y,c.y))),y1=min(h-1,max(a.y,max(b.y,c.y)));
  float inv=1/det,ux=e.y*inv,vx=-d.y*inv,uy=-e.x*inv,vy=d.x*inv;
  for(int y=y0;y<=y1;y++){
    float relY=y+.5f-a.y;
    float u=(x0+.5f-a.x)*ux+relY*uy,v=(x0+.5f-a.x)*vx+relY*vy;
    int ix=y*w+x0;
    for(int x=x0;x<=x1;x++,ix++,u+=ux,v+=vx){
      if(u<-.0000003f||v<-.0000003f||u+v>1.0000003f)continue;
      float distance=a.z+d.z*u+e.z*v;
      if(distance>z[ix]){
        z[ix]=distance;
        if(!shadow)image[ix]=color;
      }
    }
  }
}
U shade(V n,U col){
  if(dot(n,camera)<0)n=-n;
  float spec=max(0,dot(n,halfway)),f=1-max(0,dot(n,camera));
  spec*=spec;spec*=spec;spec*=spec;spec*=spec;spec*=spec;
  float lit=.72f+.12f*n.y+.245f*max(0,dot(n,sun))+.09f*n.x;
  V color=rgb(col)*lit;
  bool metal=col==alloy||col==chrome;
  V reflected=n*(2*dot(camera,n))-camera;
  float shine=metal?(.07f+.13f*sin_(10*reflected.y)+.06f*sin_(17*reflected.x)):0;
  float highlight=spec*(metal?124:52)+f*f*f*36;
  if(col==diffusePanel)return 0xfffeffffu;
  if(col==0x9dffef||col==0x78fff1)return pack(rgb(col));
  if(col==turned){
    float s=reflected.x*.76f+reflected.z*.64f;
    float t=sin_(s*6+reflected.y*3);
    float lightness=.72f+.245f*t+.155f*clamp((t-.8f)*5)+.09f*sin_(s*14.8f)+.033f*sin_(s*23);
    color=V{222,233,238}*lightness;
  }
  return pack(color*(1+shine)+V{highlight*.94f,highlight,highlight});
}
float occlusion(int x,int y,float d){
  float amount=0;
  int rad=max(2,view.scale*.079f);
  for(int i=0;i<8;i++){
    constexpr int xx[]={1,1,0,-1,-1,-1,0,1},yy[]={0,1,1,1,0,-1,-1,-1};
    int u=x+xx[i]*rad,v=y+yy[i]*rad;
    if(u<0||u>=W||v<0||v>=H)continue;
    float dist=depth[v*W+u]-d;
    amount+=clamp((dist-.045f)*7)*clamp(1.2f-dist);
  }
  return amount*.038f;
}
