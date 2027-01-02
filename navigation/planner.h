#pragma once
// Horizontal plane in metres. +Z points towards the cutaway edge of the room.
struct Point {
  float x,z;
  Point operator+(Point b) const {return {x+b.x,z+b.z};}
  Point operator-(Point b) const {return {x-b.x,z-b.z};}
  Point operator*(float s) const {return {x*s,z*s};}
};
float inner(Point a,Point b){return a.x*b.x+a.z*b.z;}
float norm(Point a){return root(inner(a,a));}
struct Rect {
  float left,back,right,front;
  float distance(Point p) const {
    float dx=max(0,max(left-p.x,p.x-right)),dz=max(0,max(back-p.z,p.z-front));
    return root(dx*dx+dz*dz);
  }
};
constexpr Rect room{-3.6f,-2.5f,3.6f,2.5f};
constexpr Rect furniture[]={
  {-3.60f,-2.50f,-.92f,-1.82f},  // kitchen cabinets
  {-3.50f,-.63f,-1.80f,.20f},    // island
  {-3.50f,.74f,-2.82f,2.31f},    // desk
  {-2.77f,1.25f,-2.18f,1.80f},   // desk chair
  { .10f,-2.50f,2.68f,-1.44f},   // sofa
  { .84f,-.71f,2.f,-.08f},       // coffee table
  {2.62f,-.85f,3.37f,-.10f},     // ottoman
  {2.82f,-2.37f,3.39f,-1.8f},    // floor lamp
  {-.71f,-2.26f,-.18f,-1.69f},   // planter
  {2.77f,1.65f,3.30f,2.22f},     // planter
  {.36f,2.23f,1.04f,2.38f}       // dock backstop
};
// Conservative swept radius includes ears and tail, even when turning.
constexpr float radius=.43f;
constexpr Point stops[]={{-1.49f,-1.215f},{.24f,-.82f},{-1.55f,1.53f},{.70f,1.78f}};
constexpr int fixedCount=sizeof(furniture)/sizeof(Rect);
constexpr int maxNodes=2+12*(fixedCount+1);
bool parcel=false;
Rect packageBox;
Point pos=stops[3],goal=stops[3],heading={-.46f,.8879f};
Point waypoints[maxNodes]; // reverse order, last is next
int remaining=0;
bool blocked=false;
float speed=0,phase=0,walking=0,settling=0;
Rect obstacle(int i){return i<fixedCount?furniture[i]:packageBox;}

float roomGap(Point p){
  return min(min(p.x-room.left,room.right-p.x),min(p.z-room.back,room.front-p.z));
}
float clearance(Point p){
  float d=roomGap(p);
  for(int i=0;i<fixedCount+parcel;i++)d=min(d,obstacle(i).distance(p));
  return d;
}

// Sweep a disk against the entire segment, including its end caps.
// Two crossed strips and four circular corners form the expanded rectangle.
bool strip(Point a,Point v,Rect r){
  float lo=0,hi=1;
  auto clip=[&](float origin,float delta,float low,float high){
    if(absf(delta)<1e-7f)return low<=origin&&origin<=high;
    float t=(low-origin)/delta,u=(high-origin)/delta;
    lo=max(lo,min(t,u));hi=min(hi,max(t,u));
    return lo<=hi;
  };
  return clip(a.x,v.x,r.left,r.right)&&clip(a.z,v.z,r.back,r.front);
}
bool clearLine(Point a,Point b){
  Point v=b-a;
  float inv=1/max(inner(v,v),1e-10f);
  for(int i=0;i<fixedCount+parcel;i++){
    Rect r=obstacle(i);
    if(strip(a,v,{r.left-radius,r.back,r.right+radius,r.front})||
       strip(a,v,{r.left,r.back-radius,r.right,r.front+radius}))return false;
    for(float x:{r.left,r.right})for(float z:{r.back,r.front}){
      Point d=Point{x,z}-a;
      Point gap=d-v*clamp(inner(d,v)*inv);
      if(inner(gap,gap)<=radius*radius)return false;
    }
  }
  return true;
}

float distanceLeft(){
  float d=0;
  Point a=pos;
  for(int i=remaining-1;i>=0;i--){d+=norm(waypoints[i]-a);a=waypoints[i];}
  return d;
}

// Dijkstra on a visibility graph rebuilt at each request or world change.
// Three samples per corner keep the sweep clear of the rounded offsets.
bool plan(){
  remaining=0;
  speed=0;
  blocked=true;
  if(clearance(pos)<=radius||clearance(goal)<=radius)return false;
  Point nodes[maxNodes]={pos,goal};
  int n=2;
  if(!clearLine(pos,goal)){
    for(int i=0;i<fixedCount+parcel;i++){
      Rect r=obstacle(i);
      for(int sx:{-1,1})for(int sz:{-1,1}){
        Point p{sx<0?r.left:r.right,sz<0?r.back:r.front};
        for(int j=0;j<=2;j++){
          Point q=p+Point{sx*cos_(j*pi/4),sz*sin_(j*pi/4)}*(radius+.055f);
          if(clearance(q)>radius+.003f)nodes[n++]=q;
        }
      }
    }
  }
  bool done[maxNodes]={};
  int parent[maxNodes]={};
  float best[maxNodes]={};
  for(int i=1;i<n;i++)best[i]=1e6f;
  for(;;){
    int u=-1;
    for(int i=0;i<n;i++)if(!done[i]&&(u==-1||best[i]<best[u]))u=i;
    if(u<0||best[u]>=1e6f)return false;
    if(u==1)break;
    done[u]=true;
    for(int i=1;i<n;i++)if(!done[i]){
      float cost=best[u]+norm(nodes[u]-nodes[i]);
      if(cost<best[i]&&clearLine(nodes[u],nodes[i])){best[i]=cost;parent[i]=u;}
    }
  }
  for(int i=1;i;i=parent[i])waypoints[remaining++]=nodes[i];
  blocked=false;
  return true;
}

API int go(int id,float x,float z){
  if(id<0||id>4)return 0;
  Point p=id==4?Point{x,z}:stops[id];
  if(clearance(p)<radius+.001f)return 0;
  goal=p;
  settling=0;
  return plan()?1:2;
}

bool fits(Rect box){
  if(box.distance(pos)<radius+.07f||box.distance(goal)<radius+.035f)return false;
  for(auto obj:furniture)
    if(box.left<obj.right+.02f&&box.right>obj.left-.02f&&
       box.back<obj.front+.02f&&box.front>obj.back-.02f)return false;
  for(auto p:stops)if(box.distance(p)<=radius+.01f)return false;
  return true;
}
Point along(float d){
  Point a=pos;
  for(int i=remaining-1;i>=0;i--){
    Point b=waypoints[i];
    float span=norm(b-a);
    if(span>d)return a+(b-a)*(d/span);
    a=b;d-=span;
  }
  return goal;
}

API int toggleParcel(){
  if(parcel){
    parcel=false;
    if(remaining||blocked)plan();
    return 0;
  }
  // Try the middle of the remaining path first. Reject a drop on the
  // robot, a destination or furniture. Leave too-short trips undisturbed.
  float d=distanceLeft();
  for(int i=0;i<15;i++){
    float t=.5f+((i+1)/2)*(i%2?-.05f:.05f);
    Point p=remaining?along(t*d):Point{-.53f,.33f};
    if(!remaining&&i>0)p={i%2?.09f:-.91f,1.06f-(i/2)*.295f};
    Rect r{p.x-.275f,p.z-.222f,p.x+.275f,p.z+.222f};
    if(!fits(r))continue;
    parcel=true;packageBox=r;
    if(remaining)plan();
    return 1;
  }
  return -1;
}

API void resetHome(){
  parcel=false;blocked=false;remaining=0;
  pos=goal=stops[3];heading={-.46f,.8879f};
  speed=phase=walking=settling=0;
}

void tick(float dt){
  if(!remaining && !settling){walking=max(0,walking-7*dt);return;}
  Point delta=remaining?waypoints[remaining-1]-pos:Point{pos.x<0?.37f:-.46f,1};
  float d=norm(delta);
  Point dir=d>1e-5f?delta*(1/d):heading;
  float turn=heading.z*dir.x-heading.x*dir.z;
  float facing=inner(heading,dir);
  float angle=(turn<0?-1:1)*min(3.8f*dt,facing<0?pi:absf(turn));
  if(facing>.9999f)heading=dir;
  else heading={heading.x*cos_(angle)+heading.z*sin_(angle),
                heading.z*cos_(angle)-heading.x*sin_(angle)};
  // Turn back to the caller once Doggu reaches the requested point.
  if(!remaining){
    settling=max(0,settling-dt);
    phase+=.135f*absf(angle)/.352f;
    walking=clamp(walking+(absf(angle)>.0001f?7:-7)*dt);
    return;
  }
  float limit=remaining>1?.39f:0;
  float target=min(.86f,root(limit*limit+2*1.6f*d))*clamp((facing-.75f)*4);
  speed=clamp(target,speed-2.7f*dt,speed+1.65f*dt);
  float step=min(d,speed*dt);
  pos=pos+dir*step;
  phase+=(step+.135f*absf(angle))/.352f;
  phase-=floorf_(phase);
  walking=clamp(walking+(step>0||absf(angle)>.0001f?7:-7)*dt);
  if(step>=d){
    pos=waypoints[--remaining];
    if(!remaining){speed=0;settling=1.6f;}
  }
}
API void advance(float seconds){
  float dt=clamp(seconds,0,.15f);
  while(dt>0){float slice=min(dt,.012f);tick(slice);dt-=slice;}
}
API float readHome(int key,int i){
  switch(key){
    case 0:return pos.x;
    case 1:return pos.z;
    case 2:return remaining;
    case 3:return blocked;
    case 4:return distanceLeft();
    case 5:return speed;
    case 6:return (packageBox.left+packageBox.right)*.5f;
    case 7:return (packageBox.back+packageBox.front)*.5f;
    case 8:return i>=0&&i<remaining?waypoints[remaining-1-i].x:0;
    case 9:return i>=0&&i<remaining?waypoints[remaining-1-i].z:0;
    case 10:return settling>0||walking>0;
    case 11:return clearance(pos);
    case 12:return goal.x;
    case 13:return goal.z;
    case 14:return parcel;
  }
  return 0;
}
