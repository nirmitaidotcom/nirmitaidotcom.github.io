// Doggu's body and face are procedural. No model or texture fetches.
static int trick=0;
static float age=0,lookX=0,lookY=0;
float roundPower(float x,float k){return x*(1-k)+(x<0?-1:1)*root(absf(x))*k;}
void shell(V center,V u,V v,V w,U col,float squareness=0,int n=24){
  V row[65];
  for(int j=0;j<=n/2;j++){
    float a=pi*(2.f*j/n-.5f),r=roundPower(cos_(a),squareness);
    V p=center+v*roundPower(sin_(a),squareness),prior{},old{};
    for(int i=0;i<=n;i++){
      float t=tau*i/n;
      V pt=p+(u*roundPower(cos_(t),squareness)+w*roundPower(sin_(t),squareness))*r;
      if(i&&j)quad(old,row[i],pt,prior,col);
      if(j)old=row[i];
      row[i]=pt;prior=pt;
    }
  }
}
void dogScene(float cycle=0,float stride=0,float alert=0,float greeting=0){
  count=0;
  const U cream=0xfff7e7,rubber=0x153235,visor=0x092024,led=0x9dffef;
  float t=age,excite=smooth(t/.23f)*smooth((2.6f-t)/.53f);
  float wave=trick==2?excite:0,bow=trick==3?excite:0,pet=trick==1?excite:0;
  float bounce=pet*.06f*sin_(t*10);
  bounce+=.038f*stride*sin_(cycle*2*tau);
  float pitch=bow*.33f;
  V trunk{0,1.03f-.22f*bow+bounce,-.03f};
  V axis={0,-sin_(pitch),cos_(pitch)},vertical=cross(axis,X);
  shell(trunk,X*.57f,vertical*.51f,axis*.94f,cream,.59f,40);
  for(int i:{-1,1}){
    for(int j:{-1,1}){
      float shake=(i==1&&j==1)?wave:0;
      V hip=trunk+X*(i*.431f)+axis*(j*.58f)-vertical*.027f;
      V foot={i*(.492f+.14f*shake),.154f+shake*(.875f+.104f*sin_(t*12)),j*.65f+shake*.846f+bow*(j==1?.434f:0)};
      // Diagonal pairs share a stance. Each planted foot tracks the floor
      // for half the stride, then lifts and swings forward for the next step.
      if(stride>0){
        float phase=cycle+(i==j?.5f:0);
        phase-=floorf_(phase);
        float swing=clamp(phase*2-1);
        foot.z+=stride*.80f*(.5f-min(1,2*phase)+smooth(swing));
        foot.y+=stride*.204f*sin_(pi*swing);
      }
      V knee=mix(hip,foot,.47f)+Z*(j==1?-.166f:.175f)+Y*(shake*.096f);
      rod(hip,knee,.185f,rubber);rod(knee,foot,.139f,alloy);
      shell(hip,X*.262f,Y*.276f,Z*.276f,cream,.08f);
      drum(hip+X*(i*.208f),hip+X*(i*.278f),.173f,rubber,.014f);
      rod(hip+X*(i*.278f),hip+X*(i*.286f),.114f,teal);
      rod(hip+X*(i*.286f),hip+X*(i*.294f),.067f,fire);
      drum(knee-X*.162f,knee+X*.162f,.164f,graphite,.026f);
      V toe=unit({0,shake*.85f,1-shake*.6f}),ankle=cross(toe,X);
      shell(foot+toe*.043f,X*.23f,ankle*.171f,toe*.278f,cream,.51f,24);
      shell(foot-ankle*.104f+toe*.04f,X*.207f,ankle*.062f,toe*.263f,rubber,.53f);
      for(int k=-1;k<=1;k++){
        V pad=foot-ankle*.161f+toe*.172f+X*(k*.109f);
        shell(pad,X*.037f,ankle*.015f,toe*.044f,fire,0,12);
      }
    }
  }
  float wag=-.29f+.69f*greeting+stride*.46f*sin_(cycle*tau)+excite*.96f*sin_(t*14);
  V tail=trunk-axis*.79f;
  for(int j=0;j<8;j++){
    float a=.28f+j*.243f;
    V end=tail+V{sin_(wag)*.115f,sin_(a)*.152f,-cos_(a)*.161f};
    rod(tail,end,.094f,j>4?fire:cream,16);
    shell(end,X*.095f,Y*.095f,Z*.095f,j>4?fire:cream,0,14);
    tail=end;
  }
  shell(tail,X*.136f,Y*.156f,Z*.122f,fire,.1f);
  V neck=trunk+axis*.64f;
  drum(neck+Y*.17f,neck+Y*.514f,.407f,teal);
  drum(neck+Y*.274f,neck+Y*.391f,.452f,fire);
  V bell=neck+Z*.425f+Y*.179f;
  drum(bell,bell+Z*.088f,.128f,alloy,.012f);
  rod(bell+Z*.088f,bell+Z*.1f,.084f,ink);
  rod(bell+Z*.1f,bell+Z*.11f,.041f,fire);
  float roll=.089f+stride*.038f*sin_(cycle*tau)+pet*.223f*sin_(t*4.4f)+wave*.138f-bow*.182f;
  float yaw=.112f+lookX*.26f+pet*.134f*sin_(t*5.2f);
  float nod=.052f+alert*.46f+lookY*.14f+bow*.19f+pet*.07f*cos_(t*10);
  V front={sin_(yaw)*cos_(nod),sin_(nod),cos_(yaw)*cos_(nod)},side=unit(cross(Y,front));
  V u=side*cos_(roll)+cross(front,side)*sin_(roll),v=cross(front,u);
  V head=neck+Y*(.92f-.193f*bow)+Z*(.106f+.357f*bow)+X*(lookX*.06f);
  shell(head,u*.946f,v*.699f,front*.686f,cream,.736f,60);
  shell(head+front*.378f,u*.876f,v*.578f,front*.361f,rubber,.82f,52);
  shell(head+front*.433f,u*.84f,v*.539f,front*.33f,visor,.83f,56);
  V face=head+front*.758f;
  for(int s:{-1,1}){
    V socket=head+u*(s*.875f)+v*.238f;
    drum(socket-u*.144f,socket+u*.144f,.258f,teal);
    float angle=.286f+pet*.257f*sin_(t*12)+wave*.18f;
    V down=u*(s*sin_(angle))-v*cos_(angle);
    V flap=v*(s*sin_(angle))+u*cos_(angle);
    V ear=socket+down*.294f+front*.07f;
    shell(ear,flap*.18f,down*.549f,front*.326f,fire,.584f,32);
    shell(ear+flap*(s*.158f),flap*.043f,down*.351f,front*.221f,0xbb3d1e,.38f);
    V eye=face+u*(.348f*s+.051f*lookX)+v*(.071f+.054f*lookY);
    if(pet>.48f||bow>.56f){
      for(int k=0;k<10;k++){
        auto arch=[&](float x){return eye+u*(x*.133f)+v*(.084f-.109f*x*x);};
        rod(arch(k*.2f-1),arch(k*.2f-.796f),.032f,led,12);
      }
    }else{
      shell(eye,u*.095f,v*.148f,front*.046f,led,.39f,26);
      shell(eye-u*.022f+v*.049f+front*.044f,u*.036f,v*.039f,front*.009f,0xffffff,0,16);
    }
    for(int i=0;i<3;i++){
      V q=face+u*(s*(.451f+.047f*i))-v*.142f-front*.016f;
      rod(q,q+u*.017f+v*.048f,.013f,0xff9477,10);
    }
  }
  V nose=face-v*.07f;
  shell(nose,u*.113f,v*.064f,front*.061f,0x416063,.28f);
  for(int s:{-1,1})cable(nose-v*.061f,nose-v*.176f,nose-v*.192f+u*(s*.106f),nose-v*.114f+u*(s*.163f),.014f,led);
  if(excite>.15f)shell(nose-v*.207f+front*.013f,u*.069f,v*(.099f*excite),front*.026f,0xff8067,.29f);
}
