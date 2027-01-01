namespace std {template<class E> struct initializer_list { const E *data; __SIZE_TYPE__ size_; constexpr const E* begin() const {return data;} constexpr const E* end() const {return data+size_;} };}
// Nirmit inspection lab. Freestanding C++20, no runtime or asset dependencies.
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
constexpr int maxPixels=1800*1350,S=896;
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
constexpr float datum=1.292f,scaleMM=.04f,optical=datum+15*scaleMM;
constexpr int nx=1024,ny=928;
static U sensor[nx*ny];
static int current=0,target=0,readings[2];
static float clockT=0;
static bool running=false,paused=false,dog=false,hero=false,aligned=false;
struct PartSpec { int diameter,height,dTolerance,hTolerance; float scanY; };
// Drawing dimensions and tolerances in hundredths of a millimetre.
// Each scan window is centred on a straight cylindrical land, in mm.
constexpr PartSpec specs[]={{1600,3000,5,8,6},{2400,1800,8,5,2.5f},{1200,3200,4,10,8}};
constexpr float dia[]={16.02f,16.19f,15.99f, 24.04f,24.24f,23.98f, 12.01f,12.14f,11.99f};
constexpr float height[]={29.98f,30.01f,29.77f, 18.01f,17.98f,17.84f, 32.05f,32.02f,31.72f};
constexpr float pxPerMm=24,centerX=nx*.5f,seatY=ny*.5f+15*pxPerMm;
constexpr U turned=0xa9b5bb,granite=0x394449,graphite=0x263138,glass=0x0f2241;

// One axial section (all lengths in mm). Rotate it for the 3D model and
// project it along X for an ideal object-side telecentric image.
struct Band {float low,high,r0,r1; U material;};
struct Part {
  Band bands[9]{};
  Part(int sample){
    float r=dia[sample]/2,h=height[sample];
    if(sample/3==1){ // Bronze through-bushing with a 5 mm flange.
      constexpr U bronze=0xd7974b;
      bands[0]={0,.3f,r-.3f,r,bronze};
      bands[1]={.3f,4.65f,r,r,bronze};
      bands[2]={4.65f,5,r,r-.35f,bronze};
      bands[3]={5,h-.5f,7,7,bronze};
      bands[4]={h-.5f,h,7,6.5f,bronze};
      return;
    }
    if(sample/3==2){ // Straight shank with a truncated conical tip.
      bands[0]={0,.35f,r-.35f,r,turned};
      bands[1]={.35f,18,r,r,turned};
      bands[2]={18,h,r,2,turned};
      return;
    }
    bands[0]={0,.2625f,r-.2625f,r,turned};
    bands[1]={.2625f,11.625f,r,r,turned};
    bands[2]={11.625f,12,r,r-.375f,chrome};
    bands[3]={12,17,5.5f,5.5f,turned};
    bands[4]={17,18,4.925f,4.925f,graphite};
    bands[5]={18,20.775f,5.5f,5.5f,turned};
    bands[6]={20.775f,21,5.5f,5.275f,chrome};
    bands[7]={21,h-.325f,4,4,turned};
    bands[8]={h-.325f,h,4,3.675f,chrome};
  }
  float radius(float y)const{
    for(auto b:bands)if(y>=b.low && y<b.high)
      return b.r0+(b.r1-b.r0)*((y-b.low)/(b.high-b.low));
    return 0;
  }
};
constexpr float supportRadius=4.f,supportHeight=5.f;
void support(){
  drum(Y*1.014f,Y*(datum-scaleMM*supportHeight),.414f,turned,.009f);
  rod(Y*(datum-scaleMM*supportHeight),Y*datum,supportRadius*scaleMM,graphite,64);
}
// Integrate projected pixel coverage. Only the narrow support reaches
// into the field below the seat. The rest of the fixture is outside it.
void exposure(int sample){
  Part part(sample);
  for(int y=0;y<ny;y++){
    constexpr int samples=64;float halfWidths[samples];
    for(int k=0;k<samples;k++){
      float heightMM=(seatY-y-(k+.5f)/samples)/pxPerMm;
      halfWidths[k]=(heightMM<0?supportRadius:part.radius(heightMM))*pxPerMm;
    }
    for(int x=0;x<nx;x++){
      float edge=absf(x+.5f-centerX)-.5f;
      float area=0;
      for(float width:halfWidths)area+=clamp(width-edge);
      float tone=249-227*(area/samples);
      sensor[y*nx+x]=pack({tone+.5f,tone+.5f,tone+.5f});
    }
  }
}
float inkFraction(int index){
  return clamp((249.f-float(sensor[index]&255))/227);
}
// Use only image intensities, image scale and the known fixture datum.
// Horizontal scans cross the straight base. Vertical scans stop at the
// reference plane instead of mistaking the support for part of the shaft.
static float leftPx,rightPx,topPx;
void measure(int sample){
  exposure(sample);
  leftPx=rightPx=topPx=0;
  for(int i=0;i<28;i++){
    int row=int(seatY-specs[sample/3].scanY*pxPerMm)-14+i;
    int left=0,right=nx-1;
    while(left<nx && !inkFraction(row*nx+left))left++;
    while(right>left && !inkFraction(row*nx+right))right--;
    int column=nx/2-27+2*i,top=0;
    while(top<ny && !inkFraction(top*nx+column))top++;
    if(left>=right || top>=seatY){readings[0]=readings[1]=-1;return;}
    leftPx+=left+1-inkFraction(row*nx+left);
    rightPx+=right+inkFraction(row*nx+right);
    topPx+=top+1-inkFraction(top*nx+column);
  }
  leftPx/=28;rightPx/=28;topPx/=28;
  readings[0]=int(.5f+100*(rightPx-leftPx)/pxPerMm);
  readings[1]=int(.5f+100*(seatY-topPx)/pxPerMm);
}
API float lineAt(int index){
  return index==0?leftPx:index==1?rightPx:index==2?topPx:index==3?seatY:seatY-specs[current/3].scanY*pxPerMm;
}
void annulus(V p,float inner,float outer,U color){
  V last=X;
  for(int i=1;i<=160;i++){
    V radial=X*cos_(i*tau/160)+Z*sin_(i*tau/160);
    quad(p+last*inner,p+radial*inner,p+radial*outer,p+last*outer,color);
    last=radial;
  }
}
void workpiece(V p,int sample){
  Part part(sample);
  bool bored=sample/3==1;
  for(auto b:part.bands)if(b.high>b.low)
    frustum(p+Y*(scaleMM*b.low),p+Y*(scaleMM*b.high),b.r0*scaleMM,b.r1*scaleMM,b.material,160,!bored);
  if(bored){
    const auto &b=part.bands;
    float bore=3*scaleMM;
    frustum(p,p+Y*(b[4].high*scaleMM),bore,bore,0x583818,96,false);
    annulus(p,bore,b[0].r0*scaleMM,b[0].material);
    annulus(p+Y*(b[2].high*scaleMM),b[3].r0*scaleMM,b[2].r1*scaleMM,b[2].material);
    annulus(p+Y*(b[4].high*scaleMM),bore,b[4].r1*scaleMM,b[4].material);
  }
}
void optics(){
  V center=Y*optical;
  auto tube=[&](float a,float b,float radius,U color,int sides=96){
    rod(center+X*a,center+X*b,radius,color,sides);
  };
  constexpr U anodized=0x222a30,rim=0x424b50;
  // Large aperture object-side telecentric objective, retaining rings and barrel.
  tube(1.54f,1.588f,1.035f,anodized);
  tube(1.536f,1.54f,.955f,black);
  tube(1.532f,1.536f,.885f,glass);
  tube(1.528f,1.532f,.765f,0x102941);
  tube(1.525f,1.528f,.42f,0x0a1925);
  tube(1.588f,1.615f,1.016f,rim);
  tube(1.615f,1.705f,1.035f,anodized);
  tube(1.705f,1.733f,1.035f,fire);
  tube(1.733f,2.61f,1.035f,anodized);
  for(int i=0;i<4;i++)tube(1.82f+i*.047f,1.837f+i*.047f,1.039f,black);
  tube(2.61f,2.658f,1.02f,rim);
  frustum(center+X*2.658f,center+X*3.65f,1.015f,.502f,graphite,112);
  tube(3.65f,3.71f,.51f,rim);
  tube(3.71f,4.13f,.493f,anodized);
  for(int i=0;i<72;i++){
    V p=center+(Y*cos_(i*tau/72)+Z*sin_(i*tau/72))*.495f;
    rod(p+X*3.744f,p+X*4.08f,.011f,black,5);
  }
  tube(4.13f,4.22f,.451f,alloy);
  tube(4.22f,4.37f,.428f,black);
  rod({3.92f,optical+.47f,0},{3.92f,optical+.62f,0},.048f,chrome);
  rod({3.92f,optical+.59f,0},{3.92f,optical+.677f,0},.077f,coal);
  // Rigid lens cradle and adjustment stage.
  tube(2.254f,2.56f,1.103f,0x43515a);
  box({2.405f,.627f,0},.75f,.4f,1.44f,graphite);
  box({2.405f,.493f,0},1.035f,.146f,1.81f,alloy);
  for(int s:{-1,1}){
    bolt({2.405f,.569f,s*.803f},Y,.067f);
    box({2.405f,optical+.999f,s*.38f},.302f,.146f,.273f,rim);
    bolt({2.405f,optical+1.076f,s*.38f},Y,.049f);
  }
  V body=center+X*5.12f;
  box(body,1.49f,1.36f,1.52f,0x126060);
  box(body-X*.697f,.156f,1.395f,1.552f,anodized);
  box(body+X*.688f,.167f,1.385f,1.554f,graphite);
  for(int k=0;k<10;k++)box(body+Z*(k*.145f-.653f)+Y*.708f,1.225f,.086f,.064f,teal);
  box(body+Z*.765f,.928f,.522f,.019f,ink);
  box(body+Z*.781f+Y*.094f,.72f,.021f,.014f,mint);
  for(int k=0;k<13;k++)box(body+Z*.78f-Y*.068f+X*(k*.036f-.342f),k%3?.021f:.008f,.124f,.014f,alloy);
  box(body+Z*.783f-Y*.07f+X*.265f,.158f,.06f,.017f,0x9dffef);
  for(int i:{-1,1})for(int j:{-1,1}){
    bolt(body+Z*.763f+X*(i*.541f)+Y*(j*.559f),Z,.043f);
    bolt(body+X*.775f+Z*(i*.646f)+Y*(j*.564f),X,.047f);
  }
  for(int k=0;k<7;k++)box(body+X*.78f+Z*.43f+Y*(k*.097f-.29f),.015f,.042f,.304f,black);
  for(int i:{-1,1}){
    V port=body+X*.777f+Y*(i*.297f)-Z*.212f;
    rod(port,port+X*.125f,.159f,alloy,12);rod(port+X*.125f,port+X*.305f,.124f,black);
    for(int j=0;j<4;j++)rod(port+X*(.16f+j*.036f),port+X*(.18f+j*.036f),.134f,rim);
    cable(port+X*.295f,port+X*1.28f+Y*(i*.104f),port+X*.641f-Z*1.58f,{5.51f+.26f*i,.458f,-1.479f},.058f,black);
  }
  V stage=X*5.05f;
  box(stage+Y*.513f,1.76f,.178f,1.825f,alloy);
  box(stage+Y*.655f,1.39f,.119f,1.51f,anodized);
  box(stage+Y*.773f,1.55f,.122f,1.64f,graphite);
  box(stage+Y*(.834f+optical-.704f)*.5f,1.16f,optical-.704f-.834f,1.35f,alloy);
  box(stage+Y*(optical-.73f),1.36f,.111f,1.464f,coal);
  for(int s:{-1,1}){
    rod(stage+Z*(s*.75f)+Y*.693f,stage+Z*(s*.99f)+Y*.693f,.123f,anodized);
    bolt(stage+Z*(s*.99f)+Y*.693f,Z*s,.067f);
    for(int k:{-1,1})bolt(stage+Z*(s*.811f)+X*(k*.781f)+Y*.607f,Y,.058f);
  }
}
constexpr U diffusePanel=0xfffffe;
void backlight(){
  V p={-1.009f,optical,0};
  box(p-X*.14f,.31f,2.902f,2.874f,0x273237);
  box(p+X*.029f,.074f,2.784f,2.768f,alloy);
  box(p+X*.081f,.062f,2.738f,2.72f,graphite);
  box(p+X*.116f,.024f,2.51f,2.497f,diffusePanel);
  for(int s:{-1,1}){
    for(int k:{-1,1}){
      bolt(p+X*.113f+Y*(s*1.307f)+Z*(k*1.292f),X,.032f);
      bolt(p-X*.3f+Y*(s*1.32f)+Z*(k*1.305f),-X,.048f);
    }
    box(p-X*.29f+Z*(s*.881f)-Y*.86f,.226f,1.37f,.166f,alloy);
    box(V{-1.382f,.495f,s*.881f},.783f,.146f,.385f,coal);
    bolt({-1.636f,.568f,s*.881f},Y,.071f);
  }
  for(int i=0;i<13;i++)box(p-X*.321f+Z*(i*.153f-.927f),.068f,1.89f,.05f,black);
  cable(p-X*.331f+Z*.409f,p-X*1.12f+Z*.41f,p-X*.906f-Y*.902f,{-1.61f,.423f,.439f},.044f,black);
}
void bench(){
  for(int i:{-1,1})for(int j:{-1,1}){
    V p=X*(2.04f+i*3.69f)+Z*(j*1.331f);
    rod(p,p+Y*.13f,.188f,graphite);rod(p+Y*.13f,p+Y*.187f,.143f,alloy);
  }
  box({2.04f,.282f,0},8.438f,.228f,3.70f,granite);
  box({2.04f,.408f,0},8.398f,.025f,3.65f,0x586368);
  for(int i=-5;i<=15;i++)for(int j=-4;j<=4;j++){
    V p=Y*.421f+X*(i*.392f)+Z*(j*.409f);
    if(absf(p.x)<.8f&&absf(p.z)<.8f)continue;
    if(absf(p.x+1.1f)<.66f&&absf(p.z)<1.37f)continue;
    if(absf(p.x-2.4f)<.6f&&absf(p.z)<1.04f)continue;
    if(absf(p.x-5.05f)<1&&absf(p.z)<1.04f)continue;
    rod(p,p+Y*.002f,.041f,alloy,12);rod(p+Y*.002f,p+Y*.004f,.032f,black,12);
  }
  optics();backlight();
  drum(Y*.422f,Y*.567f,.775f,graphite);
  drum(Y*.567f,Y*.612f,.709f,alloy,.009f);
  drum(Y*.612f,Y*.786f,.623f,coal);
  rod(Y*.786f,Y*.826f,.562f,fire,96);
  drum(Y*.826f,Y*1.014f,.531f,graphite);
  support();
  for(int i=0;i<36;i++){
    V radial=X*sin_(i*tau/36)+Z*cos_(i*tau/36);
    block(Y*.614f+radial*.664f,radial*(i%3?.018f:.032f),Y*.002f,cross(radial,Y)*.004f,graphite);
  }
}
// Sections of a nitrile work glove follow the flexion of the digits.
constexpr U blue=0x2977b3;
struct Section {V p;float w,d;};
void loft(V offset,std::initializer_list<Section> sections,U color,V across=X){
  Section points[64]; int size=0;
  for(auto k=sections.begin();k!=sections.end()-1;k++){
    auto a=k==sections.begin()?*k:k[-1],b=*k,c=k[1],d=k+2==sections.end()?k[1]:k[2];
    for(int j=0;j<3;j++){
      float t=j/3.f;
      auto interp=[=](auto p,auto q,auto r,auto s){return q+((r-p)+(p*2-q*5+r*4-s+(q*3-p-r*3+s)*t)*t)*(.5f*t);};
      points[size++]={interp(a.p,b.p,c.p,d.p),interp(a.w,b.w,c.w,d.w),interp(a.d,b.d,c.d,d.d)};
    }
  }
  points[size++]=*(sections.end()-1);
  struct Range{Section *b,*e;Section*begin(){return b;}Section*end(){return e;}} curve{points,points+size};
  constexpr int n=28;
  V prior[n];
  for(auto k=curve.begin();k!=curve.end();k++){
    V dir=unit((k+1==curve.end()?k:k+1)->p-(k==curve.begin()?k:k-1)->p);
    V normal=unit(cross(dir,across)),wide=unit(cross(normal,dir)),edge[n];
    for(int j=0;j<n;j++){
      float t=tau*j/n;
      edge[j]=offset+k->p+wide*(cos_(t)*k->w)+normal*(sin_(t)*k->d);
    }
    for(int j=0;j<n;j++){
      int l=(j+1)%n;
      if(k!=curve.begin())quad(prior[j],edge[j],edge[l],prior[l],color);
      if(k==curve.begin()||k+1==curve.end())tri(k->p+offset,edge[j],edge[l],color);
    }
    for(int j=0;j<n;j++)prior[j]=edge[j];
  }
}
void hand(V p,float spread){
  V anchor=p+Y*2.033f;
  loft(anchor,{{{.34f,.94f,.114f},.63f,.24f},{{.36f,1.1f,.31f},.844f,.37f},
    {{.36f,1.07f,.69f},.956f,.411f},{{.38f,.994f,1.09f},.89f,.437f},
    {{.42f,.962f,1.51f},.74f,.421f},{{.45f,1.001f,1.94f},.655f,.427f},
    {{.49f,1.064f,2.17f},.664f,.464f},{{.52f,1.12f,2.28f},.681f,.458f},
    {{.54f,1.142f,2.38f},.66f,.467f},{{.58f,1.15f,2.45f},.705f,.501f}},blue);
  V wrist=anchor+V{.58f,1.15f,2.45f};
  V sleeve=unit({.19f,.16f,1});
  frustum(wrist-sleeve*.02f,wrist+sleeve*18,.70f,.995f,0x254953,54);
  drum(wrist-sleeve*.09f,wrist+sleeve*.15f,.746f,0x173944);
  for(int j=0;j<4;j++)rod(wrist+sleeve*(j*.051f-.077f),wrist+sleeve*(j*.051f-.056f),.752f,coal,48);
  float f=spread*.34f;
  // Thumb pad closes against the near side of the upper journal.
  loft(anchor,{{{-.111f,.762f,1.38f},.327f,.313f},{{-.361f,.574f,1.245f},.329f,.281f},
    {{-.461f,.31f,1.04f+f*.46f},.27f,.227f},{{-.412f,.169f,.872f+f*.86f},.227f,.212f},
    {{-.317f,.072f,.72f+f},.226f,.202f},{{-.225f,.017f,.629f+f},.217f,.185f},
    {{-.115f,0,.534f+f},.19f,.179f},{{-.016f,.001f,.505f+f},.169f,.171f},
    {{.087f,.008f,.51f+f},.131f,.127f},{{.145f,.015f,.52f+f},.046f,.051f}},blue,Y);
  for(int i=0;i<4;i++){
    float x=-.307f+.444f*i,d=i==0?.0f:i==1?.03f:.13f*(i-1);
    float r=.193f-.011f*i,dx=i==0?.25f:i==1?.053f:-.093f;
    float z=-.51f-f+d+(i>1?.12f:0);
    loft(anchor,{{{x,.963f,.59f},r*1.16f,r*1.42f},{{x,1.07f,.29f},r*1.11f,r*1.08f},
      {{x,1.12f,.05f},r,r},{{x+dx*.23f,1.072f,z*.56f},r,r},
      {{x+dx*.53f,.951f,z*.94f},r*1.055f,r*1.07f},{{x+dx*.72f,.777f,z-.111f},r*.99f,r},
      {{x+dx*.86f,.506f+d*.5f,z-.135f},r*.88f,r*.924f},
      {{x+dx*.89f,.374f+d,z-.111f},r*.944f,r*.907f},{{x+dx,.093f+d,z-.03f},r*.91f,r*.93f},
      {{x+dx,.018f+d,z},r*.84f,r*.861f},{{x+dx,-.071f+d,z+.015f},r*.641f,r*.63f},
      {{x+dx,-.12f+d,z+.027f},r*.17f,r*.17f}},blue);
  }
}
#include "enclosure.h"
constexpr float duration=5.2f;
void scene(){
  count=0;
  if(aligned){support();workpiece(Y*datum,current);return;}
  enclosure();
  bench();
  if(!running){workpiece(Y*datum,current);return;}
  // The same motion is reversed for unloading. Fingers open before retracting.
  float t=clockT<2.6f?clockT:duration-clockT;
  float retreat=1-smooth(t/.91f),spread=1-smooth((t-.88f)/.36f);
  float raise=smooth((t-1.25f)/.82f),leave=smooth((t-1.62f)/.98f);

  V movement=Y*(1.09f*raise+2.5f*leave)+Z*(5.7f*leave);
  V pos=Y*datum+movement;
  V posWorld{pos.x,pos.y,-pos.z};
  int sample=clockT<2.6f?current:target;
  workpiece(posWorld,sample);
  float gripY=height[sample]-4.65f;
  float radius=Part(sample).radius(gripY)*scaleMM;
  int start=count;
  if(retreat<.998f)hand({},spread);
  for(int i=start;i<count;i++)for(V* v:{&faces[i].a,&faces[i].b,&faces[i].c}){float k=clamp((1.05f-absf(v->z))*2)*clamp((2.72f-v->y)*3);
    float z=v->z+(v->z<0?-1:1)*k*(radius/.695f-.327f)*(1-spread);
    *v=posWorld+V{-.695f*v->x,gripY*scaleMM+.695f*(v->y-2.033f),-.695f*z}+Y*(retreat*3.81f)+Z*(-retreat*retreat*6.6f);}
}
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
float cast(V p){
  V q=light.project(p);
  int u=q.x,v=q.y;
  if(u<12||u>=S-12||v<12||v>=S-12)return 0;
  int idx=v*S+u;
  float delta=sunZ[idx]-q.z;
  int r=delta>.52f?5:2;
  float dark=0;
  for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
    float diff=sunZ[idx+(j*S+i)*r]-q.z;
    dark+=clamp((diff-.031f)*20);
  }
  return dark*(1.f/9);
}
float grid(float x){return clamp(1-absf(x-floorf_(x+.5f))*view.scale*.99f);}
float pad(float x,float z,float a,float b){
  float dx=max(0,absf(x)-a),dz=max(0,absf(z)-b);
  return 1/(1+11*(dx*dx+dz*dz));
}
void composite(){
  V step=view.right*(1/view.scale);
  for(int y=0;y<H;y++){
    V row=view.up*((view.oy-y-.5f)/view.scale)+step*(.5f-view.ox);
    for(int x=0;x<W;x++){
      int j=y*W+x;
      float d=depth[j];
      V ray=row+step*x;
      if(d< -20){
        if(aligned){image[j]=0xfff8f8f8u;continue;}
        V p=ray-camera*(ray.y/camera.y);
        float ambient=dog?.207f*pad(p.x,p.z,.46f,.654f):.224f*pad(p.x-2.04f,p.z,4.09f,1.77f);
        float k=.928f+.05f*(1-float(y)/H)-.029f*max(grid(p.x),grid(p.z));
        if(hero){
          float weight=clamp(ambient+.16f*cast(p))*clamp((1.74f-absf(p.x)) * 2)*clamp((1.74f-absf(p.z)) * 2);
          weight*=clamp(min(min(x,W-1-x),min(y,H-1-y))/(.11f*W));
          image[j]=(U(weight*250)<<24)|0x312f09;continue;
        }
        image[j]=pack(V{231,241,235}*(k-ambient-.127f*cast(p)));
      }else{
        U c=image[j];
        V base={float(c&255),float((c>>8)&255),float((c>>16)&255)};
        float f=1-.18f*cast(ray+camera*d)-occlusion(x,y,d);
        if(absf(base.z-base.x)<24&&base.x>77){
          float band=sin_(ray.y*900+camera.y*d*900);
          f+=band*.012f;
        }
        V pos=ray+camera*d;
        if(!dog && reveal<1)base=imprint(pos,base);
        if(!dog&&pos.x>-.9f&&pos.x<1.65f){
          float light=clamp((1.6f-pos.x)*.44f)*clamp(1.75f-absf(pos.y-optical))*clamp(1.58f-absf(pos.z));
          base=base+V{16,19,21}*light;
        }
        image[j]=c==0xfffeffffu?0xfffcffffu:pack(base*f);
      }
    }
  }
}
#include "doggu.h"
static float az=.55f,el=.34f,zoom=1;
void paint(){
  if(dog)dogScene();else scene();
  camera={sin_(az)*cos_(el),sin_(el),cos_(az)*cos_(el)};
  if(aligned)camera=X;
  V right=unit(cross(Y,camera)),up=cross(camera,right);
  float scale=(dog?min(W/5.32f,H/3.94f):min(W/10.69f,H/6.45f))*zoom;
  V center=dog?V{0,1.34f,0}:V{2.21f,1.51f,0};
  if(hero){scale=min(W/3.99f,H/3.64f);center={-.19f,1.32f,.27f};}
  if(!dog&&reveal<1){
    float u=smooth(reveal);
    scale=min(W/(11.68f-.99f*u),H/(7.55f-1.10f*u))*zoom;
    center=mix({caseX,1.96f,0},center,u);
  }
  if(aligned){scale=min(W/float(nx),H/float(ny))*pxPerMm/scaleMM;center=Y*optical;}
  view={right,up,camera,scale,W*.5f-dot(center,right)*scale,H*.5f+dot(center,up)*scale};
  sun=unit({-.58f,1,.42f});
  halfway=unit(sun+camera);
  V r=unit(cross(Y,sun));
  light={r,cross(sun,r),sun,S/13.f,S*.42f,S*.44f};
  for(int i=0;i<W*H;i++)depth[i]=-99;
  for(int i=0;i<S*S;i++)sunZ[i]=-99;
  for(int i=0;i<count;i++){
    auto &p=faces[i];
    raster<true>(light.project(p.a),light.project(p.b),light.project(p.c),0);
    U color=shade(unit(cross(p.b-p.a,p.c-p.a)),p.color);
    raster<false>(view.project(p.a),view.project(p.b),view.project(p.c),color);
  }
  composite();
}
API void control(int cmd,float v,float w){
  switch(cmd){
    case 0:if(!running){aligned=false;target=int(clamp(v,0,8));running=true;paused=false;clockT=0;}break;
    case 2:if(running)paused=!paused;break;
    case 3:aligned=false;running=false;paused=false;clockT=0;current=target=0;measure(0);break;
    case 4:az+=v;el=clamp(el+w,.06f,1.4f);break;
    case 5:aligned=false;az=dog?.72f:.55f;el=dog?.24f:.34f;zoom=1;break;
    case 6:zoom=clamp(zoom*v,.72f,2);break;
    case 7:dog=bool(v);hero=v==2;control(5,0,0);break;
    case 8:trick=int(v);age=0;break;
    case 10:if(!dog&&!running)aligned=!aligned;break;
    case 11:if(!running){current=target=int(clamp(v,0,8));measure(current);}break;
    case 12:if(!running){control(5,0,0);openRequested=v>0;if(w)reveal=v>0?1:0;}break;
    case 9:lookX=clamp(v,-1,1);lookY=clamp(w,-1,1);break;
  }
}
API int state(int key){
  switch(key){
    case 0:return target;case 1:return readings[0];case 2:return readings[1];case 5:return paused;
    case 6:return running?(clockT<1.24f?1:clockT<2.6f?2:clockT<4?3:clockT<5?4:5):0;
    case 7:case 8:{
      int k=key-7;
      auto s=specs[current/3];
      return absf(readings[k]-(k?s.height:s.diameter))<=(k?s.hTolerance:s.dTolerance);
    }
    case 9:return int(clockT*1000/duration);case 10:return trick;case 11:return aligned;
    case 16:return lifting()?1:(reveal<1?0:2);
    case 12:return specs[target/3].diameter;
    case 13:return specs[target/3].height;
    case 14:return specs[target/3].dTolerance;
    case 15:return specs[target/3].hTolerance;
  }
  return 0;
}
API U* feed(){return sensor;}
API U* frame(int width,int height,float seconds){
  W=width;H=height;
  if(W<=0||H<=0||W>2400||H>2000||W*H>maxPixels)return nullptr;
  if(!dog&&lifting())reveal=clamp(reveal+(openRequested?1:-1)*clamp(seconds,0,.12f)/1.62f);
  else if(running&&!paused&&!dog){
    clockT+=clamp(seconds,0,.1f);
    if(clockT>=duration){current=target;running=false;clockT=0;measure(current);}
  }
  if(dog&&trick){age+=clamp(seconds,0,.1f);if(age>=2.6f){trick=0;age=0;}}
  paint();return image;
}
