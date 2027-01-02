// Doggu and the room use matching orthographic views. Only a small patch
// around each moving object is rasterized. Depth is measured from the floor.
constexpr int maxPixels=512*512;
#include "../interactive-lab/src/mesh.h"
#include "../interactive-lab/src/doggu.h"
#include "planner.h"

static Byte surface[840*1200];
API Byte *surfaces(){return surface;}
constexpr float roomWidth=8.45f, elevation=.72f;
const V eye={.0692818f,elevation,.69051f};
const V right={.9950042f,0,-.0998334f};
const V up={-.0718801f,.6939741f,-.716403f};

void cardboard(){
  count=0;
  box({0,.175f,0},.55f,.35f,.444f,0xb67741);
  box({0,.352f,0},.548f,.006f,.442f,0xe1ab71);
  box({0,.356f,0},.064f,.005f,.446f,0x996037);
  for(int s:{-1,1})box({0,.30f,s*.223f},.064f,.114f,.004f,0x935930);
  box({-.146f,.358f,.048f},.14f,.004f,.178f,0xfff9e9);
  for(int i=0;i<9;i++)box({-.192f+i*.011f,.361f,.093f},.003f+(i%3)*.002f,.003f,.043f,ink);
  for(int i=0;i<3;i++)box({-.146f,.361f,-.017f+.022f*i},.09f,.003f,.004f,0x433a2b);
}

API U *render(int size,int isBox){
  if(size<16||size>512)return nullptr;
  W=H=size;
  const float ppm=W/1.22f,unitSize=isBox?1:.22f;
  Point location=isBox?Point{readHome(6,0),readHome(7,0)}:pos;
  float floorY=location.x>-.3f&&location.x<3.22f&&location.z<.59f?.024f:0;
  if(absf(location.x-.7f)<.389f&&absf(location.z-1.84f)<.36f)floorY=.057f;
  V center{location.x,floorY,location.z};
  V offset=center-Y*.8f;
  float sx=600+dot(right,offset)*1200/roomWidth;
  float sy=420-dot(up,offset)*1200/roomWidth;
  if(isBox)cardboard();
  else {
    float excited=settling>0?sin_(settling*pi/1.6f):0;
    lookX=excited*.48f;
    dogScene(phase,walking,1-.72f*walking,excited*sin_(settling*15));
  }
  auto local=[&](V v){
    if(isBox)return v;
    return V{v.x*heading.z-v.z*heading.x,v.y,v.x*heading.x+v.z*heading.z};
  };
  camera=local(eye);
  sun=local(unit({-.74f,1,-.21f}));
  halfway=unit(camera+sun);
  view={local(right),local(up),camera,unitSize*ppm,W*.5f,H*.5f+ppm*.23f};
  for(int i=0;i<W*H;i++)depth[i]=-99;
  for(int i=0;i<count;i++){
    auto &p=faces[i];
    U color=shade(unit(cross(p.b-p.a,p.c-p.a)),p.color);
    raster<false>(view.project(p.a),view.project(p.b),view.project(p.c),color);
  }
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
    int i=y*W+x;
    float dx=(x+.5f-view.ox)/ppm,dy=(y+.5f-view.oy)/ppm;
    int u=int(sx+dx*1200/roomWidth),v=int(sy+dy*1200/roomWidth);
    float cover=(u>=0&&u<1200&&v>=0&&v<840)?surface[v*1200+u]*.01f:0;
    float d=depth[i];
    if(d>-20){
      float height=floorY-dy*up.y+d*elevation*unitSize;
      if(height+.012f<cover){image[i]=0;continue;}
      U pixel=image[i];
      V c={float(pixel&255),float(pixel>>8&255),float(pixel>>16&255)};
      image[i]=pack(c*(1-.15f*clamp(1-height*3)-occlusion(x,y,d)));
    }else{
      // Local contact shadows, elongated a little away from the window.
      V p=view.right*dx-view.up*dy;
      p=p-camera*(p.y/elevation);
      float a=absf(p.x),b=absf(p.z);
      float f;
      if(isBox){
        float rx=max(0,a-.26f),rz=max(0,b-.21f);
        f=1/(1+290*(rx*rx+rz*rz));
      }else{
        f=.79f/(1+36*p.x*p.x+21*p.z*p.z);
        float rx=a-.11f,rz=b-.143f;
        f+=.6f/(1+430*(rx*rx+rz*rz));
      }
      image[i]=cover>.08f?0:0x181b24u|(U(136*clamp(f-.10f))<<24);
    }
  }
  return image;
}
