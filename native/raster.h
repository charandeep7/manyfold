using V=float __attribute__((ext_vector_type(4)));
struct Map{
 int w,h;vector<V> pixels;
 V at(int x,int y)const{return pixels[y*w+x];}
};
vector<Map> maps;
void initMaps(){
 Map m={340,540,vector<V>(340*540)};
 uint32_t* pic=face.data();
 for(int i=0;i<340*540;i++){
 uint32_t c=pic[i];V v={(float)(c&255),(float)((c>>8)&255),(float)((c>>16)&255),(c>>24)/255.f};m.pixels[i]=v;
 }
 maps.push_back(m);
 while(m.w>16){
 int w=(m.w+1)/2,h=(m.h+1)/2;Map next={w,h,vector<V>(w*h)};
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
 V q={};for(int j=2*y;j<min(2*y+2,m.h);j++)for(int i=2*x;i<min(2*x+2,m.w);i++)q+=m.at(i,j);
 next.pixels[y*w+x]=q*.25f;
 }
 m=next;maps.push_back(m);
 }
}
struct View{
 P center={540,540};double scale=1;
 P screen(P p)const{return P{540,540}+(p-center)*scale;}
};
struct Raster{
 int width, height, offset;uint32_t*d;double res;
 Raster(Img&i,int row):width(i.w()),height(i.h()),offset(row),d(i.data()),res(width/1080.){}
 void clear(uint32_t c){fill_n(d,width*height,0xff000000|c);}
 void tile(P pos,double w,double angle,C tint,double grade=1.,double opa=1.,double softness=0.){
 if(w<=0.001||opa<.001)return;
 pos=pos*res;pos.y-=offset;w*=res;
 double cs=cos(angle),sn=sin(angle),rw=(.55*abs(cs)+.87*abs(sn))*w+1,rh=(.87*abs(cs)+.55*abs(sn))*w+1;
 if(pos.x+rw<0||pos.y+rh<0||pos.x-rw>=width||pos.y-rh>=height)return;
 int x0=max(0,int(pos.x-rw)),y0=max(0,int(pos.y-rh)),x1=min(width,int(pos.x+rw+1)),y1=min(height,int(pos.y+rh+1));
 double lod=clamp(log2(313/w)-.18+softness,0.,double(maps.size()-1));
 int level=floor(lod);float blend=lod-level;const Map&m=maps[level];const Map&n=maps[min(level+1,int(maps.size()-1))];
 double z=1./(1<<level);
 float ax=cs*313/w*z,bx=sn*313/w*z,ox=171*z-.5,oy=260*z-.5;
 double light=tint.l();double mid=sat(min((light+3)/85.,(265.-light)/75.));
 double contrast=mix(1.,.123+.345*mid,grade);
 V gain={(float)contrast,(float)contrast,(float)contrast,1};
 C mean=faceMean;
 C bias=(tint-mean*contrast)*grade;
 V add={(float)bias.b,(float)bias.g,(float)bias.r,0};
 const V vmax={255,255,255,1},vmin={};
 auto sample=[](const Map&m,float x,float y){
 int i=(int)x,j=(int)y;float dx=x-i,dy=y-j;
 const V*v=&m.pixels[j*m.w+i];
 V a=v[0]+(v[1]-v[0])*dx,b=v[m.w]+(v[m.w+1]-v[m.w])*dx;
 return a+(b-a)*dy;
 };
 for(int j=y0;j<y1;j++){
 float x0p=ox+bx*(j+.5-pos.y),y0p=oy+ax*(j+.5-pos.y);
 for(int i=x0;i<x1;i++){
 float u=i+.5-pos.x,x=x0p+ax*u,y=y0p-bx*u;
 if(x<0||y<0||x>=m.w-1||y>=m.h-1)continue;
 V v=sample(m,x,y);
 if(blend>.001f&&x>=.5f&&y>=.5f&&x<n.w*2-1.5f&&y<n.h*2-1.5f)v+=(sample(n,x*.5f-.25f,y*.5f-.25f)-v)*blend;
 if(v.w<.001f)continue;
 uint32_t&px=d[j*width+i];
 v=(v*gain+add*v.w)*(float)opa; if(softness>0)v.xyz*=1.f-(float)softness*.098f;
 if(v.w<.999f){
 V bg={float(px&255),float((px>>8)&255),float((px>>16)&255),1.f};
 v=__builtin_elementwise_max(vmin,__builtin_elementwise_min(v,vmax*v.w))+bg*(1.f-v.w);
 }
 v=__builtin_elementwise_max(vmin,__builtin_elementwise_min(v,vmax));
 using Small=unsigned char __attribute__((ext_vector_type(4)));
 Small q=__builtin_convertvector(v+.5f,Small);uint32_t k;memcpy(&k,&q,4);px=k|0xff000000;
 }
 }
 }
 void portrait(View view){
 clear(paperColor);
 for(auto&t:tiles)tile(view.screen(t.pos),t.w*view.scale,t.theta,t.tint);
 }
};
