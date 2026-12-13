// All animation times are seconds on the same clock as score.cjs.
constexpr double selectTime=.35,cutTime=1.00,copyA=1.383333333,copyB=1.716666666,fillTime=2.18333;
constexpr array<double,4> stamps={8.25,8.6,8.95,9.383333333};
const vector<double> clicks={selectTime,cutTime,copyA,copyB,fillTime,4.25,4.65,5.25,5.65,6.25,6.65,7.25,7.65,stamps[0],stamps[1],stamps[2],stamps[3]};
double age(double t){double h=1;for(double x:clicks)if(x<=t+1e-7)h=t-x;return max(0.,h);}
struct Key{double t;P p;double bend=0;};
P track(double t,vector<Key> keys){
 Key a=keys[0];if(t<=a.t)return a.p;
 for(size_t i=1;i<keys.size();i++){
 auto b=keys[i];if(t<=b.t){
 double u=sm((t-a.t)/(b.t-a.t));P v=(b.p-a.p);
 return a.p+v*u+P{-v.y,v.x}*(4*u*(1-u)*(b.bend+sin(u*pi*2)*.009));
 }a=b;
 }
 return a.p;
}
int nearby(P p){
 int id=-1;double r=1e8;
 for(int i=0;i<N;i++){double u=(tiles[i].pos-p).len();if(u<r){id=i;r=u;}}
 return id;
}
array<int,4> finish,corner;
array<int,3> seed;
array<double,N> birth;
P hero,origin;
void story(){
 hero=tiles[nearby(focusPoint)].pos;
 finish={nearby(hero+P{-11,-13}),nearby(hero+P{15,-6}),nearby(hero+P{-13,10}),nearby(hero)};
 corner={nearby({307,210}),nearby({827,285}),nearby({985,936}),nearby({145,1011})};
 seed[0]=nearby({676,790});origin=tiles[seed[0]].pos;
 seed[1]=nearby(origin+P{-10,0});seed[2]=nearby(origin+P{10,0});
 // Even sparse crops need four unique final stamps and three distinct clones.
 vector<int> taken;
 auto reserve=[&](int& index,P p){
  double best=1e9;
  for(int i=0;i<N;i++){
   if(find(taken.begin(),taken.end(),i)!=taken.end())continue;
   double d=(tiles[i].pos-p).len();if(d<best){index=i;best=d;}
  }
  taken.push_back(index);
 };
 reserve(finish[3],hero);reserve(finish[0],hero+P{-11,-12});
 reserve(finish[1],hero+P{14,-6});reserve(finish[2],hero+P{-13,11});
 reserve(seed[0],origin);reserve(seed[1],origin+P{-10,0});reserve(seed[2],origin+P{10,0});
 for(int i=0;i<N;i++){
 auto&a=tiles[i];P diff=a.pos-origin;double dist=diff.len();
 double wave=dist*(1+.145*sin(atan2(diff.y,diff.x)*3+dist*.029))+(a.key-.5)*(18+dist*.21);
 birth[i]=2.29+1.53*pow(sat(wave/186.),.79)*.92+a.key*.039;
 if(dist>215)birth[i]=2.42+1.35*(.68*a.key+.32*sat(dist/700));
 }
 for(int i:finish)birth[i]=100.;
 birth[seed[0]]=cutTime;birth[seed[1]]=copyA;birth[seed[2]]=copyB;
 for(int k=0;k<4;k++)birth[finish[k]]=stamps[k];
}
void grid(int x,int y,double stride=30){
 for(int j=y;j<1080;j+=stride)for(int i=x;i<1080;i+=stride)dot({double(i),double(j)},1.15,0xcdd6f4,.23);
}
void grips(double x,double y){
 for(int i:{-1,1})for(int j:{-1,0,1})dot({x+i*2.9,y+j*6.},1.25,0x9c9ca3);
}
void action(double t,P mouse){
 double d=ease(2.31,2.65,t);
 if(d>=1)return;
 push();place({0,d*160});panel(274,944,532,77,18);
 grips(296,982);bool masked=t>=cutTime;
 for(int j=0;j<2;j++){
 bool hot=!masked?(j==(t>=selectTime)):(j==(t>=copyB));double x=316+j*218;
 bool hover=mouse.x>x&&mouse.x<x+210&&mouse.y>955&&mouse.y<1011;
 box(x,956,210,53,11,hot?(hover?0x528bee:0x3975dd):(hover?0x53545c:0x35363b));
 if(hover&&age(t)<.08)box(x,956,210,53,11,0, .21);
 string text=masked?(j?"Fill canvas":"Duplicate"):(j?"Make mask":"Select subject");
 string icon=masked?(j?"fill":"duplicate"):(j?"mask":"magic");
 uiIcon(icon,{x+(text.size()>12?23.:34.),982},22,white);
 label(text,{x+120,982},20,white,1);
 }
 uiIcon("more",{774,982},23,muted);pop();
}
void intro(Img&img,double t){
 Painter pen(img);
 const P startAt={539,488};
 double cut=ease(cutTime,1.117,t),split=ease(copyA,1.7,t),fan=ease(copyB,2.025,t),pour=ease(fillTime,2.61,t);
 double fit=1.265+.048*ease(0,.96,t);
 double w0=mix(fit*313,380,ease(1.116,1.36,t))-101*split-50*fan;
 P c=startAt+P{0,32}*ease(1.116,1.36,t)+P{143,0}*(split-fan);
 double s=exp(mix(log(229./tiles[seed[0]].w),log(3.75),ease(fillTime,3.99,t)));
 View view={origin+P{-13,4}*ease(2.47,4.15,t),s};
 pen.clear(0x292a2f);
 setup(img);grid(8,12);
 if(cut<1){
 push();place(startAt);scale(fit);place({-346,-260});
 rect(105,0,482,571);cairo_clip(cr);
 paintPhoto(1-cut);
 if(t>=selectTime){
 double path=ease(selectTime,.81,t);
 push();place({175,0});scale(.5);
 if(path>.94){facePath(cr);rect(-200,-20,1270,1230);cairo_set_fill_rule(cr,CAIRO_FILL_RULE_EVEN_ODD);fill(0x080a13,ease(.72,.9,t)*.53*(1-cut));}
 facePath(cr,path);stroke(0x131823,7,.8*(1-cut));
 facePath(cr,path);
 if(path>=1){double dash[]={10,10};cairo_set_dash(cr,dash,2,t*45);stroke(white,3.8,1-cut);}
 else stroke(0x73c0ff,6);
 pop();
 }
 pop();
 }
 done();
 if(t>=cutTime){
 if(t>=fillTime){
 for(int i=0;i<N;i++){
 if(birth[i]>t||find(seed.begin(),seed.end(),i)!=seed.end())continue;
 auto&v=tiles[i];P p=view.screen(v.pos);double jump=1-ease(birth[i],birth[i]+.134,t);
 double k=1+.09*sin((t-birth[i])*32)*jump;
 p=p+P{(v.key-.5)*68,-56}*jump;
 pen.tile(p,v.w*s*(1-.57*jump)*k,v.theta+jump*(v.key-.5),v.tint,1-jump*.75,1-jump);
 }
 }
 for(int i:{1,2,0}){
 if(t<birth[seed[i]])continue;
 auto&v=tiles[seed[i]];double part=i==1?split:fan;
 P staged=i==0?c:c+P{(i==1?-1:1)*(307.-34*fan),0}*part;
 double alpha=i==0?cut:ease(birth[seed[i]],birth[seed[i]]+.095,t);
 pen.tile(lerp(staged,view.screen(v.pos),pour),mix(w0,v.w*s,pour),v.theta*pour,v.tint,pour,alpha);
 }
 }
 P mouse=track(t,{{0,{715,697}},{.18,{547,879},.034},{.331,{428,984},-.03},{.407,{426,983}},{.69,{541,953},-.12},{.945,{632,977},.051},{1.06,{631,979}},{1.331,{423,982},.104},{1.5,{422,984}},{1.723,{431,981}},{1.808,{434,982}},{2.12,{647,977},-.09},{2.256,{646,978}},{2.6,{755,766},.09},{3.26,{611,629},-.12},{3.93,{765,439},.14}});
 setup(img);
 if(t>cutTime&&t<fillTime){
 P active=c;if(t>=copyB)active.x+=(307.-34*fan)*fan;
 else if(t>=copyA)active.x-=(307.-34*fan)*split;
 if((split>0&&split<1)||(fan>0&&fan<1))ln({119,c.y},{972,c.y},guide,1.6,.76);
 handles(active,w0,0.,true,cut);
 }
 int count=count_if(birth.begin(),birth.end(),[&](double b){return b<=t+1e-7;});
 toolbar(t,count,t<fillTime?fit*100*w0/(313*fit):s*20,t<cutTime?1:(t<fillTime?0:7),ease(.15,0,age(t)));
 action(t,mouse);pointer(mouse,age(t));done();
}
void navigator(int k,double time){
 panel(883,886,170,166,16);
 label("Navigator",{904,912},17,0xe2e2e7,1,0);
 box(914,932,108,102,4,0x393a40);
 for(int x=1;x<4;x++){ln({914.+x*27,934},{914.+x*27,1032},white,1,.13);ln({916,932.+x*25.5},{1020,932.+x*25.5},white,1,.13);}
 double x=915+((k==1||k==2)?73:0),y=933+(k>1?70:0);
 box(x,y,33,30,2,blue,.22+ease(.2,0,time)*.4);
 rect(x,y,33,30,2);stroke(blue,2.5);
}
void edit(Img&img,double t){
 int k=min(3,(int)t-4);double u=t-4-k;
 auto&v=tiles[corner[k]];
 bool turn=k%2;
 double pan=1-step5(0,.22,u);
 double factor=array<double,4>{13.2,17.8,12.4,15.8}[k]*(1.+.045*ease(.18,.95,u));
 View view={v.pos+array<P,4>{P{9,6},P{-11,5},P{-12,-5},P{10,-6}}[k]*pan,factor};
 P offset=array<P,4>{P{-144.,98.},P{6.,7.},P{115.,-96.},P{-5.,-8.}}[k];
 double delta=array<double,4>{.06,-.88,-.1,.79}[k];
 double move=ease(.253,.602,u)+.031*ease(.448,.58,u)*ease(.665,.581,u);
 P target=view.screen(v.pos);P center=target+offset*(1-move);
 double w=v.w*factor,angle=v.theta+delta*(1-move);
 auto knob=[&](P p,double a){return p+P{0,-w*.5*aspect-29}.rot(a);};
 P grab=turn?knob(center,angle):center+P{18.,30.};
 P entry=array<P,4>{P{748,575},P{828,411},P{373,460},P{382,618}}[k];
 P mouse=u<.244?lerp(entry,grab,ease(0,.244,u)):grab;
 if(u>.65)mouse=track(u,{{.65,grab},{.882,grab+P{124.,74.},.12},{1.,grab+P{182.,48.},-.05}});
 Painter pen(img);pen.clear(paperColor);
 for(int i=0;i<N;i++){
 auto&a=tiles[i];if(i==corner[k]&&u<.65)continue;
 pen.tile(view.screen(a.pos),a.w*factor,a.theta,a.tint);
 }
 if(u<.65)pen.tile(center,w,angle,v.tint);
 setup(img);
 if(u>.465&&u<.73&&!turn){
 double op=ease(.465,.554,u)*ease(.73,.646,u);
 ln({0,target.y},{1080,target.y},guide,1.8,op);ln({target.x,0},{target.x,1080},guide,1.8,op);
 for(int m:{-1,1})for(int n:{-1,1})dot({target.x+m*w*.5,target.y+n*w*.5*aspect},3,guide,op);
 }
 if(u>.15||turn)handles(center,w,angle,true,(turn?1:ease(.15,.244,u))*ease(.876,.748,u));
 if(u>=.25&&u<.65){
 string amount=turn?val(angle*180/pi)+"°":val(abs(offset.x*move)/factor*10,0)+" px";
 double x=mouse.x+44,y=mouse.y-48;box(x,y,104,41,8,ink,.91);
 label(amount,{x+52,y+20},18,white,3);
 }
 toolbar(t,9996,factor*20,0,0);navigator(k,u);pointer(mouse,age(t));done();
}
double zoomProfile(double u){
 // A C2 continuous log-scale move, with a sustained high-speed middle.
 u=sat(u);return .85*sm(u)+.15*s5(u);
}
void endScene(Img&img,double t){
 auto&v=tiles[finish[3]];
 double pushIn=step5(9.446,9.986,t),z=zoomProfile((t-10)/3.);
 double factor=exp(log(mix(19.3,604./v.w,pushIn))*(1-z));
 View view={lerp(hero,P{540,540},pow(1./factor,.87)*ease(10,12.88,t)),factor};
 Painter pen(img);
 pen.clear(paperColor);
 int count=9996;
 for(int i=0;i<N;i++){
 auto&a=tiles[i];if(birth[i]>t+1.e-7)continue;
 double since=t-birth[i];double popIn=1-ease(0,.135,since);
 double w=a.w*factor*(1+popIn*.11);
 double grade=i==finish[3]?ease(10.27,11.64,t):1-.87*popIn;
 double focus=i==finish[3]?0:4.2*ease(9.5,9.99,t)*ease(10.95,10.08,t);
 pen.tile(view.screen(a.pos),w,a.theta,a.tint,grade,1.,focus);
 }
 if(t>=10)return;
 vector<Key> path={{8.,{731,713}}};int next=-1;
 for(int j=0;j<4;j++){
 P p=view.screen(tiles[finish[j]].pos);
 path.push_back({stamps[j]-.035,p,(j%2?-.105:.079)});path.push_back({stamps[j]+.052,p});
 if(t>=stamps[j])count++;
 else if(next==-1)next=j;
 }
 path.push_back({9.68,{831,775},-.12});path.push_back({9.907,{1134,850},.06});
 P mouse=track(t,path);
 if(next>=0){
 auto&a=tiles[finish[next]];
 double k=ease(stamps[next]-.235,stamps[next]-.05,t);
 pen.tile(mouse,a.w*factor,a.theta,a.tint,.28,.64*k);
 }
 setup(img);
 if(next>=0){
 auto&a=tiles[finish[next]];double r=a.w*factor;
 double dash[]={8,8};push();place(mouse);cairo_rotate(cr,a.theta);cairo_set_dash(cr,dash,2,t*22);rect(-r*.5,-r*.5*aspect,r,r*aspect);stroke(white,1.8,.92);pop();
 }
 if(count>9996){
 int j=count-9997;auto&a=tiles[finish[j]];
 double h=t-stamps[j];
 if(h<.24)handles(view.screen(a.pos),a.w*factor,a.theta,false,ease(.24,.068,h));
 }
 toolbar(t,count,factor*20,5,ease(.209,0,age(t)));
 if(t<9.91)pointer(mouse,age(t));done();
}
void frame(Img&img,double t){
 if(t<4)intro(img,t);else if(t<8)edit(img,t);else endScene(img,t);
}
