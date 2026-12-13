// Fit clear sight lines for the eyes and center of the mouth.
vector<P> features={{-.31,-.063},{-.22,-.039},{.14,-.065},{.227,-.072},{-.035,.421}};
bool covers(const Tile&t,P p,double padding=0){
 if(abs(t.pos.x-p.x)>t.w||abs(t.pos.y-p.y)>t.w)return false;
 P q=(p-t.pos).rot(-t.theta)*(313./(t.w*(1+padding)))+P{171,260};
 if(q.x<0||q.x>=340||q.y<0||q.y>=540)return false;
 return (mask.data()[int(q.y)*340+int(q.x)]>>24)>90;
}
void improveVisibility(){
 for(int i=0;i<N;i++){
  auto&t=tiles[i];
  // A head can occlude only tiles earlier in painter's order.
  for(int j=i-1;j>=0&&tiles[j].depth<t.depth+37;j--){
   auto&b=tiles[j];
   if(abs(b.pos.x-t.pos.x)>t.w+b.w*.6||abs(b.pos.y-t.pos.y)>t.w+b.w*.6)continue;
   for(P p:features){
    P point=b.pos+(p*b.w).rot(b.theta);
    if(!covers(t,point))continue;
    for(int k=0;k<40&&(covers(t,point,.008)||covers(t,point));k++)t.w*=.982;
   }
  }
 }
}
void optimize(){
 for(auto&t:tiles){
 t.pos.y=clamp(t.pos.y,t.w*.37,L-.54*t.w);
 t.pos.x=clamp(t.pos.x,t.w*.43,L-.43*t.w);
 }
 improveVisibility();improveVisibility();
}
