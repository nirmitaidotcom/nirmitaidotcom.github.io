// A removable powder-coated instrument cover, lifted vertically off the base.
constexpr U enamel=0x135053;
static U decal[1020*208];
API U* logoBuffer(){return decal;}
static float reveal=1;
static bool openRequested=true;
bool lifting(){return openRequested?reveal<1:reveal>0;}
float rise(){return 8*smooth(reveal);}
constexpr float caseX=2.31f,caseW=4.67f,caseD=2.07f;
void shellLayer(float low,float high,float lowerInset,float upperInset,U color,bool cap=false){
  constexpr float corner=.31f;
  V prev1{},prev2{};
  for(int s=0;s<=4;s++)for(int k=0;k<=(s==4?0:10);k++){
    float a=(s+k*.1f)*pi*.5f;
    V center={caseX+((s+1)%4<2?1:-1)*(caseW-corner),0,(s%4<2?1:-1)*(caseD-corner)};
    V n=X*cos_(a)+Z*sin_(a);
    V b=center+n*(corner-lowerInset)+Y*low,t=center+n*(corner-upperInset)+Y*high;
    if(s||k){
      quad(prev1,b,t,prev2,color);
      if(cap)tri(prev2,t,{caseX,high,0},color);
    }
    prev1=b;prev2=t;
  }
}
void enclosure(){
  shellLayer(.139f,.201f,.094f,.01f,graphite);
  shellLayer(.201f,.377f,.01f,.01f,graphite);
  shellLayer(.377f,.414f,.01f,.045f,alloy,true);
  if(reveal>=1)return;
  float h=rise();
  shellLayer(h+.416f,h+.45f,.048f,.01f,black);
  shellLayer(h+.45f,h+.491f,.014f,.014f,fire);
  shellLayer(h+.491f,h+.54f,.01f,0,enamel);
  shellLayer(h+.54f,h+3.612f,0,0,enamel);
  shellLayer(h+3.612f,h+3.641f,.027f,.027f,black);
  shellLayer(h+3.641f,h+3.723f,0,0,porcelain);
  for(int j=0;j<10;j++){
    float a=pi*j/20,b=pi*(j+1)/20;
    shellLayer(h+3.723f+.15f*sin_(a),h+3.723f+.15f*sin_(b),
               .15f*(1-cos_(a)),.15f*(1-cos_(b)),porcelain,j==9);
  }
  // Recessed side grips, rear vents and a front indicator.
  for(int i:{-1,1}){
    float x=caseX+caseW*i;
    box({x,h+2.96f,0},.016f,.327f,1.66f,black);
    box({x+i*.013f,h+3.084f,0},.036f,.073f,1.673f,alloy);
    for(int k=0;k<12;k++)box({x,h+1.305f,(k-5.5f)*.18f},.017f,.908f,.069f,black);
    for(int k:{-1,1})bolt({x,h+3.337f,k*1.49f},X*i,.042f);
  }
  box({caseX+3.63f,h+.96f,caseD},.724f,.113f,.027f,black);
  box({caseX+3.63f,h+.96f,caseD+.018f},.63f,.042f,.016f,0x9dffef);
}
V imprint(V p,V color){
  if(absf(p.z-caseD)>.002f)return color;
  int x=int((p.x-caseX)*245+510),y=int((rise()+2.124f-p.y)*245+104);
  if(x<0||x>=1020||y<0||y>=208)return color;
  U value=decal[1020*y+x];
  return mix(color,{float(value&255),float(value>>8&255),float(value>>16&255)},float(value>>24)/255);
}
