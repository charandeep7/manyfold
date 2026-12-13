#include <algorithm>
#include <iostream>
#include <vector>
#include <array>
#include <numeric>
#include <cmath>
#include <random>
#include <string>
#include <fstream>
#include <memory>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <chrono>
using namespace std;
constexpr double pi=M_PI;
double sat(double x){return clamp(x,0.,1.);}
double mix(double a,double b,double t){return a+(b-a)*t;}
double sm(double t){t=sat(t);return t*t*(3-2*t);}
double ease(double a,double b,double t){return sm((t-a)/(b-a));}
double s5(double t){t=sat(t);return t*t*t*(10+t*(-15+6*t));}
double step5(double a,double b,double t){return s5((t-a)/(b-a));}
double sq(double v){return v*v;}
double bell(double x,double y,double a,double b,double w,double h){return exp(-sq((x-a)/w)-sq((y-b)/h));}
mt19937 rnd(769491);
double randf(){return rnd()/4294967296.;}
double dev(){return 2*randf()-1;}
struct P{
 double x=0,y=0;
 P operator+(P p)const{return {x+p.x,y+p.y};}
 P operator-(P p)const{return {x-p.x,y-p.y};}
 P operator*(double f)const{return {x*f,y*f};}
 double len()const{return hypot(x,y);}
 P rot(double a)const{return {x*cos(a)-y*sin(a),x*sin(a)+y*cos(a)};}
};
P lerp(P a,P b,double t){return a+(b-a)*t;}
struct C{
 float r,g,b;
 C(double x=0,double y=0,double z=0):r(x),g(y),b(z){}
 C operator+(C p)const{return {r+p.r,g+p.g,b+p.b};}
 C operator-(C p)const{return {r-p.r,g-p.g,b-p.b};}
 C operator*(double f)const{return {r*f,g*f,b*f};}
 double l()const{return r*.26+g*.63+b*.11;}
};
C lerp(C a,C b,double f){return a+(b-a)*f;}
C pixel(uint32_t v){return {double((v>>16)&255),double((v>>8)&255),double(v&255)};}
uint32_t rgb(C c,int a=255){return ((unsigned)a<<24)|(clamp(int(c.r+.5),0,255)<<16)|(clamp(int(c.g+.5),0,255)<<8)|clamp(int(c.b+.5),0,255);}
struct Img{
 int width=0,height=0;
 vector<uint32_t> buf;
 Img()=default;
 Img(int w,int h):width(w),height(h),buf(w*h){}
 int w()const{return width;}
 int h()const{return height;}
 uint32_t* data(){return buf.data();}
};
constexpr int N=10000,L=1080;
uint32_t paperColor=0xa47663;
constexpr double aspect=1034./626.;
Img photo,face,mask;
struct Curve{P a,b,c;};
P pathStart; vector<Curve> pathA;
void facePath(cairo_t*cr,double u=1){
 cairo_move_to(cr,pathStart.x,pathStart.y);P last=pathStart;
 for(int i=0;i<(int)pathA.size();i++){auto [a,b,d]=pathA[i];double t=sat(u*pathA.size()-i);if(t<=0)break;
 P p=lerp(last,a,t),q=lerp(a,b,t),r=lerp(b,d,t);P s=lerp(p,q,t),f=lerp(s,lerp(q,r,t),t);
 cairo_curve_to(cr,p.x,p.y,s.x,s.y,f.x,f.y);last=d;}
 if(u>=1)cairo_close_path(cr);
}
struct Tile{P pos;double w=0,theta=0;C tint;double depth=0,key=0;int id=0;};
vector<Tile> tiles;
