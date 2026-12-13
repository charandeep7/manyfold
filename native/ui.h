#include <sstream>
#include <iomanip>
using Col=unsigned;
constexpr Col white=0xfcfcfd,muted=0xb9bbc4,blue=0x559eff,guide=0xff508c,dark=0x202126,ink=0x121317;
cairo_t*cr=nullptr;
void push(){cairo_save(cr);}void pop(){cairo_restore(cr);}
void place(P p){cairo_translate(cr,p.x,p.y);}void scale(double s){cairo_scale(cr,s,s);}
void color(Col c,double a=1){cairo_set_source_rgba(cr,(c>>16&255)/255.,(c>>8&255)/255.,(c&255)/255.,sat(a));}
void fill(Col c,double a=1){color(c,a);cairo_fill(cr);}
void stroke(Col c,double w=2.,double a=1){color(c,a);cairo_set_line_width(cr,w);cairo_stroke(cr);}
void start(P p){cairo_move_to(cr,p.x,p.y);}
void lineTo(P p){cairo_line_to(cr,p.x,p.y);}
void curve(P a,P b,P c){cairo_curve_to(cr,a.x,a.y,b.x,b.y,c.x,c.y);}
void chain(initializer_list<P> path,bool close=false){bool s=true;for(auto p:path){if(s)start(p);else lineTo(p);s=false;}if(close)cairo_close_path(cr);}
void ln(P a,P b,Col c,double w=2,double op=1){start(a);lineTo(b);stroke(c,w,op);}
void circle(P p,double rad){cairo_new_sub_path(cr);cairo_arc(cr,p.x,p.y,rad,0,pi*2);cairo_close_path(cr);}
void dot(P p,double r,Col c,double a=1){circle(p,r);fill(c,a);}
void rect(double x,double y,double w,double h,double r=0){
 if(r<=0){cairo_rectangle(cr,x,y,w,h);return;}
 r=min({r,w*.5,h*.5});cairo_new_sub_path(cr);
 cairo_arc(cr,x+w-r,y+r,r,-pi/2,0);cairo_arc(cr,x+w-r,y+h-r,r,0,pi/2);
 cairo_arc(cr,x+r,y+h-r,r,pi/2,pi);cairo_arc(cr,x+r,y+r,r,pi,pi*1.5);cairo_close_path(cr);
}
void box(double x,double y,double w,double h,double r,Col c,double a=1){rect(x,y,w,h,r);fill(c,a);}
void panel(double x,double y,double w,double h,double r=15){
 for(int i=10;i>=1;i--){double u=i*1.35;box(x-u,y-u+u*.55,w+2*u,h+2*u,r+u,0x09050a,.013+.024*(1-i/10.));}
 box(x,y,w,h,r,dark,.977);rect(x+.5,y+.5,w-1,h-1,r);stroke(white,1,.17);
}
void label(string str,P p,double size=18,Col col=white,int type=1,double align=.5,double op=1){
 drawText(str.c_str(),p.x,p.y,size,col,type,align,op);
}
string fmt(int a){string t=to_string(a);if(t.size()>3)t.insert(t.size()-3,",");return t;}
string val(double x,int precision=1){ostringstream s;s<<fixed<<setprecision(precision)<<x;return s.str();}
void uiIcon(string n,P p,double size=24,Col col=white,double weight=1.8){
 push();place(p);scale(size/24);
 if(n=="layers"){
 chain({{-11,-4},{0,-10},{11,-4},{0,2}},true);chain({{-11,0},{0,6},{11,0}});chain({{-11,4.5},{0,10.5},{11,4.5}});
 }else if(n=="select"){
 chain({{-7,-10},{10,2},{2,3},{-2,10}},true);fill(col);
 }else if(n=="pen"){
 chain({{-9,-9},{4,-5},{7,2},{2,7},{-5,4}},true);chain({{1,9},{9,1}});chain({{-9,-9},{-2,-2}});circle({-.5,-.5},1.7);
 }else if(n=="magic"){
 chain({{-10,7},{1,-4},{4,-1},{-7,10}},true);chain({{-2,-1},{1,2}});chain({{-7,-9},{-7,-3}});chain({{-10,-6},{-4,-6}});chain({{7,-10},{7,-5}});chain({{4.5,-7.5},{9.5,-7.5}});chain({{7,3},{7,9}});chain({{4,6},{10,6}});
 }else if(n=="crop"){
 chain({{-6,-10},{-6,5},{-5,6},{10,6}});chain({{-10,-6},{5,-6},{6,-5},{6,10}});
 }else if(n=="duplicate"){
 rect(-4,-4,13,14,2);chain({{-7,4},{-9,4},{-9,-9},{4,-9},{4,-7}});
 }else if(n=="brush"){
 start({-4,2});curve({-3,-1},{7,-11},{9,-9});curve({11,-7},{1,3},{-2,5});start({-4,2});curve({-10,2},{-6,7},{-10,9});curve({-6,10},{-2,9},{-2,5});lineTo({-4,2});
 }else if(n=="stamp"){
 start({-8,6});lineTo({-8,3});curve({-8,0},{-3,2},{-3,-1});curve({-3,-3},{-5,-4},{-4,-7});curve({-3,-11},{3,-11},{4,-7});curve({5,-4},{3,-3},{3,-1});curve({3,2},{8,0},{8,3});lineTo({8,6});cairo_close_path(cr);chain({{-9,9},{9,9}});
 }else if(n=="mask"){
 rect(-10,-8,20,16,2);circle({0,0},4.6);cairo_set_fill_rule(cr,CAIRO_FILL_RULE_EVEN_ODD);fill(col);
 }else if(n=="text"){
 chain({{-8,-5},{-8,-9},{8,-9},{8,-5}});chain({{0,-9},{0,9}});chain({{-4,9},{4,9}});
 }else if(n=="zoom"){
 circle({-1.8,-1.8},7.3);chain({{3.6,3.6},{10,10}});
 }else if(n=="more"){
 for(double i:{-7.,0.,7.})dot({i,0},1.6,col);
 }else if(n=="check"){
 chain({{-8,0},{-2,6},{9,-6}});
 }else if(n=="chev"){
 chain({{-6,-2.5},{0,3.5},{6,-2.5}});
 }else if(n=="share"){
 chain({{-5,-3},{-9,-3},{-9,9},{9,9},{9,-3},{5,-3}});chain({{0,3},{0,-11}});chain({{-4.5,-6.5},{0,-11},{4.5,-6.5}});
 }else if(n=="undo"||n=="redo"){
 if(n=="redo")cairo_scale(cr,-1,1);
 chain({{-4,-9},{-10,-3},{-4,3}});start({-10,-3});lineTo({2,-3});curve({8,-3},{10,1},{9,7});
 }else if(n=="fill"){
 for(double i:{-8.,0.,8.})for(double j:{-8.,0.,8.})box(i-2.65,j-2.65,5.3,5.3,1.3,col);
 }else if(n=="sidebar"){
 rect(-10,-8,20,16,3);chain({{-3,-8},{-3,8}});
 }else if(n=="rotate"){
 cairo_arc(cr,0,0,8,-1.55,3.9);chain({{-7,-10},{-6,-4},{0,-5}});
 }else if(n=="close"){
 chain({{-6,-6},{6,6}});chain({{6,-6},{-6,6}});
 }
 stroke(col,weight);pop();
}
void setup(Img&img){flushSprites();beginOverlay();}
void done(){endOverlay();}
void toolbar(double t,int count,double zoom,int mode,double hit){
 double off=ease(9.72,9.98,t);
 if(off>=1)return;
 push();place({0,-68*off});
 box(0,0,1080,60,0,0x1d1e21);ln({0,59.5},{1080,59.5},0x424246,1);
 dot({27,30},7.5,0xff6058);dot({53,30},7.5,0xfebd2e);dot({79,30},7.5,0x28c942);
 uiIcon("sidebar",{128,30},24,muted);ln({161,18},{161,42},white,1,.16);
 uiIcon("undo",{195,30},21,count?white:0x797981);
 uiIcon("redo",{239,30},21,0x797981);
 push();place({446,30});for(int j=0;j<3;j++){push();place({0.,(1-j)*5.});chain({{-14,0},{0,-7},{14,0},{0,7}},true);fill(array<Col,3>{0x9d314e,0xe15971,0xffad98}[j]);pop();}pop();
 label("Portrait.mosaic",{548,30},21,white,1);uiIcon("chev",{642,30},16,muted);
 label(fmt(round(zoom))+"%",{930,30},19,white,1,1);uiIcon("chev",{950,30},16,muted);
 ln({981,18},{981,42},white,1,.16);uiIcon("share",{1013,30},23);uiIcon("more",{1052,30},22);
 pop();
 push();place({-124*ease(9.56,9.89,t),0});
 panel(23,236,68,601,16);
 string tools[]={"select","magic","crop","pen","brush","stamp","text","layers","zoom"};
 for(int i=0;i<9;i++){
 double y=273+i*54+(i>=3?13:0)+(i>=7?13:0);
 if(i==3||i==7)ln({36,y-34},{78,y-34},white,1,.16);
 if(i==mode)box(32,y-22,50,44,10,0x386fd6);
 uiIcon(tools[i],{57,y},27,i==mode?white:0xd7d8df);
 }
 ln({36,766},{78,766},white,1,.16);box(49,794,28,28,6,white);box(39,783,32,32,7,dark);box(41,785,28,28,5,0xd87971);pop();
 push();place({248*off,0});
 panel(850,86,204,115,17);
 uiIcon("layers",{879,113},21,0xc6c8ce);
 label("Cutouts",{899,113},19,0xd5d6db,1,0);
 if(count>=10000)uiIcon("check",{1023,113},23,0x80edb0,2.8);
 push();place({870,154});scale(1+.045*hit);
 label(fmt(count),{0,0},39,count>=10000?0x99f3bb:white,2,0);pop();
 box(870,181,164,4,2,0x505158);if(count>0)box(870,181,max(3.,164.*count/N),4,2,count==N?0x7fe6aa:0x76acff);
 pop();
}
void handles(P p,double w,double a,bool knob=true,double opacity=1){
 double h=w*aspect;push();place(p);cairo_rotate(cr,a);
 rect(-w*.5,-h*.5,w,h);stroke(0x21324c,3.8,.29*opacity);rect(-w*.5,-h*.5,w,h);stroke(blue,2,opacity);
 for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)if(i||j){
 box(i*w*.5-5,j*h*.5-5,10,10,1,white,opacity);
 rect(i*w*.5-5,j*h*.5-5,10,10,1);stroke(0x3c85e8,1.5,opacity);
 }
 if(knob){ln({0,-h*.5-4},{0,-h*.5-28},blue,2,opacity);dot({0,-h*.5-29},7,white,opacity);circle({0,-h*.5-29},7);stroke(blue,2,opacity);}
 pop();
}
void pointer(P p,double age=1.,double angle=0){
 if(age<.22){double s=age/.22;circle(p,9+30*sm(s));stroke(white,2.2,(1-s)*.8);dot(p,24*sm(s),white,.23*(1-s));}
 push();place(p);cairo_rotate(cr,angle);scale(1-.14*ease(0,.038,age)*ease(.145,.046,age));
 for(int i=3;i>=0;i--){push();place({0,i*1.25});chain({{0,0},{.6,34},{9.6,25},{16,39},{22,36},{15.8,22.4},{29,22}},true);
 if(i){stroke(0x07080d,i*2.15,.2);}else{color(0x101018);cairo_fill_preserve(cr);stroke(0xffffff,2.25);}
 pop();}pop();
}
