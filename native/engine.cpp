#include "bridge.h"
#include "base.h"
#include "visibility.h"
#include "inputs.h"
#include "layout.h"
#include "raster.h"
#include <jpeglib.h>

// Emit one instanced GPU batch per layer. The still export uses the same
// transforms with a software rasterizer and a streaming JPEG compressor.
vector<float> sprites;
void flushSprites(){
 if(!sprites.empty())submitSprites(sprites.data(),sprites.size());
 sprites.clear();
}
struct Painter{
 Painter(Img&){}
 void clear(unsigned c){clearCanvas(c);}
 void tile(P pos,double w,double angle,C tint,double grade=1.,double opa=1.,double soft=0.){
  if(w<=0||opa<.001||pos.x+w<0||pos.x-w>1080||pos.y+w<0||pos.y-w>1080)return;
  double light=tint.l(),mid=sat(min((light+3)/85.,(265.-light)/75.));
  double gain=mix(1.,.123+.345*mid,grade);
  C bias=(tint-faceMean*gain)*(grade/255.);
  sprites.insert(sprites.end(),{float(pos.x),float(pos.y),float(w),float(angle),
    bias.r,bias.g,bias.b,float(gain),float(opa),float(soft)});
 }
};
#include "ui.h"
#include "timeline.h"

string csv;
Img stage;
extern "C" {
EMSCRIPTEN_KEEPALIVE uint32_t* inputBuffer(int n){
 if(n==0){photo=Img(650,600);return photo.data();}
 return n==1?person.data():targetPixels.data();
}
EMSCRIPTEN_KEEPALIVE uint32_t* prepareScene(const char* text){
 istringstream in(text);
 for(auto* img:{&photo,&targetPixels}){
  for(auto&px:img->buf)px=(px&0xff00ff00)|((px&255)<<16)|((px>>16)&255);
 }
 prepareUpload(in);initMaps();layout();story();
 ostringstream list;
 list<<"id,x,y,width,height,angle,r,g,b,layer\n";
 int z=0;
 for(const auto&t:tiles)list<<t.id<<','<<t.pos.x<<','<<t.pos.y<<','<<t.w<<','<<t.w*aspect<<','<<t.theta*180/pi<<','<<t.tint.r<<','<<t.tint.g<<','<<t.tint.b<<','<<++z<<'\n';
 csv=list.str();
 // Output a straight-alpha, RGBA copy for Canvas and WebGL.
 for(auto&px:face.buf){
  int alpha=px>>24;auto c=pixel(px)*(255./max(1,alpha));
  px=rgb({c.b,c.g,c.r},alpha);
 }
 return face.data();
}
EMSCRIPTEN_KEEPALIVE const char* getCSV(){return csv.c_str();}
EMSCRIPTEN_KEEPALIVE void drawFrame(int index){frame(stage,index/60.);flushSprites();}
EM_JS(void,reportRow,(int y,int height),{Module.progress(y/height)});
unsigned char* compressed=nullptr;
unsigned long length=0;
EMSCRIPTEN_KEEPALIVE unsigned char* jpeg(int size){
 free(compressed);compressed=nullptr;length=0;
 jpeg_compress_struct output{};jpeg_error_mgr error;
 output.err=jpeg_std_error(&error);jpeg_create_compress(&output);
 jpeg_mem_dest(&output,&compressed,&length);
 output.image_width=output.image_height=size;output.input_components=3;output.in_color_space=JCS_RGB;
 jpeg_set_defaults(&output);jpeg_set_quality(&output,size>4000?95:92,TRUE);
 output.comp_info[0].h_samp_factor=output.comp_info[0].v_samp_factor=1;
 jpeg_start_compress(&output,TRUE);
 const int rows=128;
 Img band(size,rows);
 vector<uint8_t> row(size*3);
 for(int y=0;y<size;y+=rows){
  Raster(band,y).portrait({});
  for(int j=0;j<rows&&y+j<size;j++){
   auto px=band.data()+j*size;
   for(int i=0;i<size;i++){
    row[3*i]=px[i]>>16;row[3*i+1]=px[i]>>8;row[3*i+2]=px[i];
   }
   JSAMPROW ptr=row.data();jpeg_write_scanlines(&output,&ptr,1);
  }
  reportRow(min(y+rows,size),size);
 }
 jpeg_finish_compress(&output);jpeg_destroy_compress(&output);
 return compressed;
}
EMSCRIPTEN_KEEPALIVE unsigned long jpegLength(){return length;}
}
