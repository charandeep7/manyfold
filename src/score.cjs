// An original score with hand-timed foley at 48 kHz. All voices are synthesized.
const fs=require("node:fs");
const hz=48000, frames=15*hz, pi=Math.PI, tau=2*pi;
const {sin,cos,exp,sqrt,pow,min,max,tanh}=Math;
let seed=49212;
function random(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296;}
const noise=()=>random()*2-1,midi=n=>440*2**((n-69)/12);
const buffer=()=>new Float64Array(frames);
const sat=x=>min(1,max(0,x)),curve=x=>sat(x)**2*(3-2*sat(x));
let left=buffer(),right=buffer(),sendA=buffer(),sendB=buffer();
function voice(at,duration,level,pan,send,func){
 let index=Math.round(at*hz),end=min(frames,index+Math.round(duration*hz)),l=sqrt(.5-.5*pan)*level,r=sqrt(.5+.5*pan)*level;
 for(let i=index;i<end;i++){
  let t=(i-index)/hz,v=func(t,(i-index)/(end-index),i-index);
  if(i>=0){left[i]+=l*v;right[i]+=r*v;sendA[i]+=l*v*send;sendB[i]+=r*v*send;}
 }
}
function piano(at,n,vol,pan=0,d=1.3,wide=.38){
 let f=midi(n);
 let harmonics=[1,.39,.225,.093,.067,.031,.046,.028,.013,.012];
 const osc=harmonics.map((a,j)=>[a*(1+noise()*.11),tau*f*(j+1)*sqrt(1+.00021*j*j),random()*.34]);
 let last=0;
 voice(at,d*2.8,vol,pan,wide,(t,u)=>{
   let v=0;last+=.25*(noise()-last);
   for(let j=0;j<osc.length;j++){
     let [a,w,p]=osc[j];
     if(w<93000)v+=a*exp(-t*(2.41+j*1.85)/d)*(.66*sin(p+w*t)+.34*sin(w*t*1.0021-p));
   }
   return (v+last*.21*exp(-102*t))*(1-exp(-900*t))*curve((1-u)*13);
 });
}
function strings(at,n,d,vol,pan,attack=.4,release=.7,lift=0,brightness=1){
 let f=midi(n);const w=tau*f/hz;
 for(let j=0;j<4;j++){
  let spread=[-.81,.73,-.35,.39][j],phi=random()*tau,bow=random()*tau,wind=3.95+random(),drift=1+spread*.005;
  let theta=phi;let a=attack*(.73+.55*random()),beta=brightness*(.8+.4*random());
  voice(at+random()*.031,d+release,vol*.45,max(-.95,min(.95,pan+spread*.48)),.52,(t,u)=>{
   theta+=w*(drift+.0016*sin(t*wind*tau+bow)+.0012*sin(t*2.7+phi));
   let env=curve(t/a)*curve((d+release-t)/release)*((1-lift)+lift*curve(t/d))*(1+.065*sin(3*t+bow));
   const v=sin(theta),v2=sin(theta*2+phi)*.37,v3=sin(theta*3+bow)*.205+sin(theta*4+phi)*.094+sin(theta*5+phi)*.067+sin(theta*7+bow)*.031;
   return (v+beta*(v2+(env*.77+.23)*v3))*env;
  });
 }
}
function bass(at,n,d,amp,attack=.05){
 let f=tau*midi(n);
 voice(at,d+.25,amp,0,.085,(t,u)=>{
  let p=f*t+.78*(1-exp(-26*t));
  return curve(t/attack)*curve((d+.25-t)/.33)*(.77+.23*exp(-3*t))*(sin(p)+.36*sin(2*p)+.107*sin(3*p)+.054*sin(4*p));
 });
}
function softKick(at,amp,f=49){
 voice(at,.72,amp,0,.08,(t,u)=>{
 let a=tau*(t*f+(1-exp(-55*t))*1.49+(1-exp(-13*t))*1.58);
 return tanh(1.3*sin(a))*exp(-8*t)*(1-exp(-1400*t))*curve((1-u)*8);
 });
}
function glint(at,n,amp,pan){
 let f=midi(n);voice(at,1.75,amp,pan,.67,(t,u)=>{
 let a=tau*t*f;
 return (sin(a)+.38*sin(a*2.003)*exp(-5*t)+.24*sin(a*3.015)*exp(-13*t)+.1*sin(a*5.17)*exp(-25*t))*exp(-3.7*t)*curve(t/.005)*curve((1-u)*10);
 });
}
function filteredNoise(at,d,amp,pan,wet,freq,env){
 let a=0,b=0,c=0;
 voice(at,d,amp,pan,wet,(t,u)=>{
  let f=freq(t,u),k=1-exp(-tau*f/hz);
  a+=k*(noise()-a);b+=k*(a-b);c+=k*.19*(b-c);
  return (b-c)*sqrt(hz/f)*env(t,u);
 });
}
function sweep(end,d,amp,pan=0,brilliance=1){
 for(let k=-1;k<=1;k+=2){
 let a=.70+(k*.036);
 filteredNoise(end-d*a,d,.53*amp,pan+k*.26,.4,(t,u)=>brilliance*(255+3100*exp(-Math.abs(u-a)*6)),(t,u)=>curve(u/a)*curve((1-u)/(1-a)));
 filteredNoise(end-d*a,d,.33*amp,pan-k*.29,.28,(t,u)=>95+435*u,(t,u)=>curve(u/a)*curve((1-u)/(1-a)));
 }
}
function click(at,amp=1,pan=0,release=false){
 const pitch=1+.065*noise()+(release?.22:0);
 // switch travel, pin impact and the housing resonance
 for(let [lag,gain,w] of [[0,.88,1],[.00185,.56,1.3],[.0041,.24,.89]]){
  let last=0;
  voice(at+lag,.043,gain*amp,pan,.098,(t,u)=>{
   const f=tau*t*w*pitch,n=noise(),h=n-last;last=n;
   return (1-exp(-19000*t))*(.148*h*exp(-1550*t)+(.1*sin(f*2040)+.058*sin(f*4246)+.047*sin(f*8070))*exp(-536*t)+.116*sin(f*822)*exp(-220*t)+.115*sin(f*393)*exp(-249*t));
  });
 }
 if(!release) click(at+.068+random()*.021,.46*amp,pan,true);
}
function snap(at,amp,n,pan=0){
 voice(at,.19,.29*amp,pan,.17,(t,u)=>{
  let p=tau*(midi(n)*t+1.4*(1-exp(-117*t)));
  return (1-exp(-1850*t))*(sin(p)+.36*sin(p*2.06)*exp(-58*t))*exp(-33*t)*curve(10*(1-u));
 });
 filteredNoise(at,.095,.067*amp,pan,.12,()=>880,(t,u)=>exp(-75*t)*curve(t/.001));
}
function tick(at,n,amp,pan){
 voice(at,.089,amp,pan,.25,(t,u)=>{
  const p=tau*(midi(n)*t+.5*(1-exp(-220*t)));
  return (sin(p)+.25*sin(3*p)+noise()*.25)*exp(-65*t)*curve(t/.0007)*curve((1-u)*8);
 });
}
// Half-bar pulses underneath the workspace, widening to a full ensemble in the pullback.
const harmony=[
 [0,2,30,[49,57,61,68],.046],
 [2,2,26,[50,54,61,64,69],.055],
 [4,2,33,[52,57,61,64,71],.054],
 [6,2,28,[52,56,59,66,71],.061],
 [8,2,26,[50,57,61,66,69],.055]
];
for(let [at,d,root,notes,amp] of harmony){
 bass(at,root,d-.16,at===0?.095:.142,.089);
 notes.forEach((n,i)=>strings(at-.13,n,d,amp,[-.07,-.38,.3,-.15,.45][i],.52,.57,.22,.72));
 piano(at,root+12,.139,-.18,1.62);
}
const motif=[
 [0,61],[.25,68],[.5,73],[.875,76],[1.25,73],[1.5,68],[1.75,64],
 [2,62],[2.25,69],[2.5,73],[2.75,76],[3,78],[3.5,76],[3.75,73],
 [4,61],[4.25,64],[4.5,69],[4.75,71],[5,73],[5.25,76],[5.5,71],[5.75,69],
 [6,59],[6.25,64],[6.5,68],[6.75,71],[7,76],[7.25,78],[7.5,76],[7.75,71],
 [8,62],[8.5,66],[9,69],[9.5,73]
];
motif.forEach(([t,n],i)=>piano(t+(i%2?.008:0),n,t%1===0?.128:t%1===.5?.102:.064,noise()*.42,t<4?1.27:1.1));
for(let a=2;a<8;a+=.5){
 softKick(a,a%1===0?.215:.106,54);
 if(a>=4)for(let k=0;k<2;k++)filteredNoise(a+.24+k*.122,.104,(k===0?.026:.013),noise()*.36,.23,()=>10450,t=>curve(t/.003)*exp(-46*t));
}
for(let [t,n] of [[1,80],[2,78],[3,81],[4,80],[5.5,76],[6,78],[7,80],[8,81],[9.39,85]])glint(t,n,.036,noise()*.57);
// Mouse and placement events match the animation keyframes.
for(let [i,f] of [21,60,83,103,131].entries()){
 let t=f/60,p=[-.12,.09,-.14,-.13,.18][i];
 click(t,1.29,p);snap(t+.008,.67,[49,54,56,61,50][i],p);
}
sweep(.81,.67,.063,-.14,1.4);sweep(1.11,.23,.094,.05);sweep(1.56,.285,.063,-.29);sweep(1.91,.31,.06,.29);
for(let j=0;j<53;j++){
 let u=j/52,t=2.295+1.548*(1-(1-u)**1.46);let n=[57,61,64,69,73,76,78,81][Math.floor(u*7.8)];
 tick(t+noise()*.002,n+(j%3===0?-12:0),.078*(1-.44*u),noise()*.7);
 if(j%5===0)snap(t,.35,n-12,noise()*.35);
}
sweep(3.84,1.68,.089);
for(let i=4;i<8;i++){
 let pan=[-.29,.34,.24,-.3][i-4];sweep(i+.031,.344,.115,pan,.89);
 click(i+.25,1.32,pan,true);click(i+.65,1.16,pan*.35,true);snap(i+.656,.89,[49,52,47,52][i-4],pan);
 filteredNoise(i+.274,.329,.021,pan,.16,(t,u)=>830+u*880,(t,u)=>sin(u*pi));
}
sweep(8,.41,.103);
for(let [i,f] of [495,516,537,563].entries()){
 let t=f/60,p=[-.28,.31,-.29,0][i],n=[50,54,57,61][i];
 click(t,1.34,p);snap(t+.001,1.08,n,p);glint(t+.016,n+24,.057,p);softKick(t,.16,55);
}
glint(9.408,88,.072,.29);sweep(9.86,.56,.073);
// Bm11 -> E suspended -> E major -> A add9, landing on frame 780.
bass(9.97,35,1.3,.17,.41);bass(11.45,28,1.47,.223,.21);
for(let [t,d,notes] of [[9.76,1.64,[47,54,57,62,66,73]],[11.23,1.59,[40,47,52,59,66,71,76]]]){
 notes.forEach((n,i)=>strings(t,n,d,.089+(i%2)*.009,noise()*.4,.36,.44,.51,1.17));
}
strings(11.38,69,.66,.119,.22,.24,.21,.25);
strings(11.98,68,.83,.143,.26,.2,.32,.14);
for(let [i,n] of [59,62,66,69,73,76,78,81,83,85,88,90].entries()){
 let t=10+i*.25;
 piano(t,n,.075+i*.002,i%2?-.32:.32,.88);
 if(i>=6)piano(t+.125,[68,71,76,80,83,88][i-6],.058,noise()*.47,.62);
}
for(let i=0;i<8;i++)softKick(11+i*.25,.08+.017*i,54);
for(let k=-1;k<=1;k+=2){
 filteredNoise(10.17,2.816,.127,k*.58,.41,(t,u)=>250+7800*u*u,(t,u)=>u**1.8*curve((1-u)*32));
 filteredNoise(10.05,2.943,.111,k*.41,.25,(t,u)=>90+480*u,(t,u)=>u**1.4*curve((1-u)*19));
}
for(let f of [110,165,220]){
 voice(10.03,2.95,.052,noise()*.45,.57,(t,u)=>sin(tau*f*2.95*(2**(2*u)-1)/(2*Math.log(2)))*u**2*curve((1-u)*15));
}
softKick(13,.531,55);bass(13,33,1.71,.264,.015);
voice(13,1.71,.275,0,.18,(t,u)=>sin(tau*(40*t+4.8*(1-exp(-12*t))))*curve(t/.006)*exp(-3*t)*curve((1-u)*7));
for(let [i,n] of [45,52,57,61,64,69,71,76,81].entries()){
 let p=[0,-.24,.16,-.51,.32,.1,.47,-.4,.2][i];strings(12.964,n,1.1,.09,p,.119,1.13,0,.94);
 piano(13+.006*i,n,.154-(i%3)*.022,p,2.36,.53);
}
glint(13,88,.146,-.33);glint(13.043,93,.091,.31);glint(13.26,83,.063,.22);glint(13.5,85,.055,-.26);
for(let k=-1;k<=1;k+=2){
 filteredNoise(13,1.92,.139,k*.6,.43,(t,u)=>15000*exp(-t*.93),(t,u)=>exp(-t*3.42)*curve(t/.004)*curve((1-u)*5));
 filteredNoise(13,1.42,.192,k*.55,.41,()=>375,t=>exp(-6*t)*curve(t/.012));
}
// Damped eight-line feedback delay network with an orthogonal mixing matrix.
const lines=[1357,1663,1789,1993,2153,2377,2543,2909].map(n=>new Float64Array(n));
const lp=new Float64Array(8);
for(let i=0;i<frames;i++){
 let sum=0;
 for(let j=0;j<8;j++){
   let line=lines[j];lp[j]+=.68*(line[i%line.length]-lp[j]);sum+=lp[j];
 }
 for(let j=0;j<8;j++){
   let line=lines[j],p=i%line.length;
   let source=(j%2===0?sendA[i]:sendB[i])*(j%4>=2?-.66:.9);
   line[p]=source+(lp[j]-.25*sum)*.836;
 }
 left[i]+=.39*(lp[0]-lp[1]+lp[4]+lp[6]);
 right[i]+=.39*(lp[2]+lp[3]+lp[5]-lp[7]);
}
let data=Buffer.alloc(frames*8);let peak=0;
for(let i=0;i<frames;i++){
 const env=curve(i/(hz*.009))*curve((frames-i)/(.51*hz));
 for(let j=0;j<2;j++){
   let v=(j?right:left)[i]*env;peak=max(peak,Math.abs(v));
   data.writeFloatLE(.896*tanh(v*1.17),i*8+4*j);
 }
}
console.log("Peak before soft clipping",peak);
fs.mkdirSync("work",{recursive:true});
fs.writeFileSync("work/mix.f32",data);
