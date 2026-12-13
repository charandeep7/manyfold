// The studio describes the framing of each normalized upload in upright image pixels.
struct Framing {
 P center; double width=1, faceSize=0;
 P left,right,nose,mouth;
 vector<P> jaw;
 void load(istream& file){
  int count=0;
  file>>center.x>>center.y>>width>>faceSize;
  for(auto point:{&left,&right,&nose,&mouth}) file>>point->x>>point->y;
  file>>count;
  for(int i=0;i<count;i++){P p;file>>p.x>>p.y;jaw.push_back(p);}
  if(!file||width<=0||count>100)exit(2);
 }
 P local(P p,double units){return (p-center)*(units/width);}
};
Framing srcCrop,targetCrop;
C faceMean;
P focusPoint;
double densityScale;
P detailEyes[2],detailNose,detailLips;
Img targetPixels(1080,1080),person(340,540);
double detailDensity(double i,double j,double edge){
 double falloff=bell(i,j,540,540,428,460);
 double base=.75+.31*falloff+.58*edge+.075*sin(i*.013+j*.008)*cos(j*.021);
 if(targetCrop.faceSize<=0)return base+.35*edge;
 auto around=[&](P p,double a,double b){return bell(i,j,p.x,p.y,a*densityScale,b*densityScale);};
 return base+around(detailNose,246,305)*.65+(around(detailEyes[0],82,45)+around(detailEyes[1],82,45))*4.9
        +around(detailLips,119,53)*2.6+around(detailNose,86,43)*1.6;
}
void prepareUpload(istream& config){
 srcCrop.load(config);targetCrop.load(config);
 int segmented=0;config>>segmented>>paperColor;
 auto targetPoint=[](P p){return targetCrop.local(p,L)+P{540,540};};
 densityScale=clamp(targetCrop.faceSize*L/targetCrop.width/590.,.50,1.56);
 detailEyes[0]=targetPoint(targetCrop.left);detailEyes[1]=targetPoint(targetCrop.right);
 detailNose=targetPoint(targetCrop.nose);detailLips=targetPoint(targetCrop.mouth);
 focusPoint=targetCrop.faceSize>0?lerp(detailEyes[0],detailEyes[1],.5)-P{0,128*densityScale}:P{494,435};
 focusPoint.x=clamp(focusPoint.x,365.,675.);focusPoint.y=clamp(focusPoint.y,310.,622.);
 vector<double> alpha(340*540,0.);double maskArea=0;
 auto* personData=segmented?person.data():nullptr;
 if(segmented){
  for(int i=0;i<340*540;i++){
   alpha[i]=sm(((personData[i]&255)-51.)/167.);maskArea+=alpha[i];
  }
 }
 // Retain real hair and ear edges, then trim shoulders just outside the jaw.
 bool matte=segmented&&maskArea>42000&&alpha[260*340+171]>.25;
 if(matte){
  // Trim detached background remnants beyond each side of the head.
  for(int row=75;row<530;row++){
   for(int sign:{-1,1}){
    int gap=0;
    for(int i=170;i>=0&&i<340;i+=sign){
     double& value=alpha[row*340+i];
     gap=value<.04?gap+1:0;
     if(gap>=2){
      for(int x=i;x>=0&&x<340;x+=sign)alpha[row*340+x]=0;
      break;
     }
    }
   }
  }
 }
 vector<P> chin;
 if(srcCrop.faceSize>0)for(P p:srcCrop.jaw){
  P q=srcCrop.local(p,313);q=P{q.x*1.033,q.y*1.045+4};
  chin.push_back(q);
 }
 sort(chin.begin(),chin.end(),[](P a,P b){return a.x<b.x;});
 double meanMass=0;
 mask=Img(340,540);face=Img(340,540);
 auto m=mask.data(),dest=face.data(),pixels=photo.data();
 for(int i=0;i<340;i++){
  double x=i-171;double limit=257;
  if(!chin.empty())limit=clamp(87.-(abs(x)-135)*1.7,43.,122.);
  for(size_t a=1;a<chin.size();a++){
   P p=chin[a-1],q=chin[a];
   if(p.x<=x&&q.x>=x&&q.x>p.x){
    double b=mix(p.y,q.y,(x-p.x)/(q.x-p.x));
    limit=clamp(b,clamp(87.-(abs(x)-135)*1.7,43.,122.),257.);
   }
  }
  for(int j=0;j<540;j++){
   double y=j-260;
   double ellipse=pow(abs(x)/(matte?164.:157.),(y<0&&matte)?3.25:2.2)+pow(abs(y)/257.,(y<0&&matte)?3.25:2.24);
   int k=j*340+i;
   double a=ease(1.012,.978,ellipse)*ease(limit+2,limit-1,y);
   if(matte){
    double eroded=alpha[k];
    if(i>0&&i<339&&j>0&&j<539)eroded=min({eroded,alpha[k-1],alpha[k+1],alpha[k-340],alpha[k+340]});
    a*=mix(alpha[k],eroded,.88);
   }
   double nativeY=srcCrop.center.y+y*srcCrop.width/313;
   if(nativeY<0)a=0;
   C col=pixel(pixels[j*650+i+175]);
   col=(col-C{130,130,130})*1.055+C{129,129,129};
   col={clamp(double(col.r),0.,255.),clamp(double(col.g),0.,255.),clamp(double(col.b),0.,255.)};
   m[k]=rgb(C{255,255,255}*a,round(a*255));dest[k]=rgb(col*a,round(a*255));
   meanMass+=a;faceMean=faceMean+col*a;
  }
 }
 if(meanMass<5000)exit(2);
 faceMean=faceMean*(1./meanMass)+C{6,6,6};

 auto anchor=[](P p){return srcCrop.local(p,1);};
 if(srcCrop.faceSize>0){
  P a=anchor(srcCrop.left),b=anchor(srcCrop.right),c=anchor(srcCrop.mouth);
  if(a.len()<.405&&b.len()<.405&&c.len()<.54){
   features={a-P{.026,0},a+P{.026,0},b-P{.026,0},b+P{.026,0},c};
  }
 }
 // Trace the generated alpha for the animated selection in the opening frames.
 vector<P> outlinePoints;
 for(int i=0;i<180;i++){
  P ray=P{1,0}.rot(pi*(i/90.-.5));
  for(int r=310;r>0;r--){
   P coord=P{171,260}+ray*r;
   if(coord.x>=0&&coord.x<340&&coord.y>=0&&coord.y<540&&
      (m[int(coord.y)*340+int(coord.x)]>>24)>104){
    outlinePoints.push_back(coord*2);break;
   }
  }
 }
 if(outlinePoints.size()<10)exit(2);
 pathStart=outlinePoints[0];pathA.clear();
 for(size_t i=0;i<outlinePoints.size();i++){
  P a=outlinePoints[i],b=outlinePoints[(i+1)%outlinePoints.size()];
  pathA.push_back({lerp(a,b,.33),lerp(a,b,.67),b});
 }
}
