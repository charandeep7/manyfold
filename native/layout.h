// The reference is read only here. The renderer gets one RGB triplet per copy.
struct Field{
 vector<C> v=vector<C>(L*L);
 C&at(int x,int y){return v[clamp(y,0,L-1)*L+clamp(x,0,L-1)];}
 C get(double x,double y){int i=floor(x),j=floor(y);return lerp(lerp(at(i,j),at(i+1,j),x-i),lerp(at(i,j+1),at(i+1,j+1),x-i),y-j);}
 Field blur(int r){
 Field out,tmp;
 for(int j=0;j<L;j++){
 C sum;for(int i=-r;i<=r;i++)sum=sum+at(i,j);
 for(int i=0;i<L;i++){tmp.at(i,j)=sum*(1./(2*r+1));sum=sum+at(i+r+1,j)-at(i-r,j);}
 }
 for(int i=0;i<L;i++){
 C sum;for(int j=-r;j<=r;j++)sum=sum+tmp.at(i,j);
 for(int j=0;j<L;j++){out.at(i,j)=sum*(1./(2*r+1));sum=sum+tmp.at(i,j+r+1)-tmp.at(i,j-r);}
 }
 return out;
 }
};
constexpr double yStretch=1.46;
void layout(){
 Img&ref=targetPixels;
 assert(ref.w()==L&&ref.h()==L);
 Field target;auto data=ref.data();for(int i=0;i<L*L;i++)target.v[i]=pixel(data[i]);
 auto b2=target.blur(2),b6=target.blur(4).blur(5),b18=target.blur(14).blur(16);
 vector<double> rho(L*L),cdf;double tot=0;
 for(int j=0;j<L;j++)for(int i=0;i<L;i++){
 int k=j*L+i;
 double edge=min(1.,abs(b2.v[k].l()-b18.v[k].l())/36.);
 rho[k]=detailDensity(i,j,edge);
 tot+=rho[k];cdf.push_back(tot);
 }
 tiles.resize(N);
 for(int n=0;n<N;n++){
 double u=(n+randf())*tot/N;int k=lower_bound(cdf.begin(),cdf.end(),u)-cdf.begin();
 tiles[n].pos={k%L+randf(),k/L+randf()};tiles[n].id=n;
 }
 vector<float>d(L*L);vector<int> owner(L*L);
 vector<double> area(N),w(N);vector<P> acc(N);
 // Lloyd iterations with an anisotropic distance metric to suit the head silhouette.
 for(int it=0;it<22;it++){
 fill(d.begin(),d.end(),1e9);fill(owner.begin(),owner.end(),-1);
 for(auto&t:tiles){
 double x=t.pos.x,y=t.pos.y;int r=ceil(2.2*sqrt(tot/(rho[clamp((int)y,0,L-1)*L+clamp((int)x,0,L-1)]*N))+4);
 for(int j=max(0,int(y-r*yStretch));j<=min(L-1,int(y+r*yStretch));j++){
 double dy=sq((j+.5-y)/yStretch);
 for(int i=max(0,int(x)-r);i<=min(L-1,int(x)+r);i++){
 int k=j*L+i;float q=dy+sq(i+.5-x);if(q<d[k]){d[k]=q;owner[k]=t.id;}
 }
 }
 }
 fill(area.begin(),area.end(),0.);fill(w.begin(),w.end(),0.);fill(acc.begin(),acc.end(),P{});
 for(int j=0;j<L;j++)for(int i=0;i<L;i++){
 int k=j*L+i,n=owner[k];if(n<0)continue;double mass=sq(rho[k]);area[n]++;w[n]+=mass;acc[n]=acc[n]+P{i+.5,j+.5}*mass;
 }
 for(auto&t:tiles){int n=t.id;if(w[n]>0)t.pos=lerp(t.pos,acc[n]*(1./w[n]),1.18);}
 }
 for(auto&t:tiles){
 int id=t.id;double x=t.pos.x,y=t.pos.y;
 double s=sqrt(area[id]/yStretch);
 if(s<=1)s=4;
 double gx=b6.get(x+s,y).l()-b6.get(x-s,y).l(),gy=b6.get(x,y+s).l()-b6.get(x,y-s).l();
 double flow=atan2(-gy*(gx<0?-1:1),abs(gx)+14.);
 t.theta=.23*flow+.13*sin(x*.028+y*.018)+.08*cos(x*.068-y*.021)+.185*dev();
 t.w=s*(1.216+dev()*.082);
 t.depth=y+t.w*dev()*.21;
 t.key=randf();
 double detail=sm((s-3)/8.);
 double a=x-.08*t.w*sin(t.theta),b=y+.04*t.w;
 C sample=lerp(b2.get(a,b),b6.get(a,b),.13+.48*detail);
 C sharp=sample+(sample-b18.get(a,b))*.26;
 double l=sharp.l();C neutral={l,l,l};
 C tint=neutral+(sharp-neutral)*1.07;
 tint=(tint-C{143,143,143})*1.035+C{141,139,139};
 // Gentle ivory roll-off, raisin blacks and warm luminous skin.
 tint=tint+C{3,1,5}*sm((100-l)/100.)+C{1,1,1}*(dev()*3);
 t.tint={clamp(double(tint.r),16.,248.),clamp(double(tint.g),8.,243.),clamp(double(tint.b),16.,235.)};
 }
 auto focus=min_element(tiles.begin(),tiles.end(),[](auto&a,auto&b){return (a.pos-focusPoint).len()<(b.pos-focusPoint).len();});
 focus->depth-=22;focus->theta=-.045;focus->w*=.96;
 sort(tiles.begin(),tiles.end(),[](auto&a,auto&b){return a.depth>b.depth;});
 optimize();
}
