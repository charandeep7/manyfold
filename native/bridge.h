// Canvas 2D implements the animated editor's vector drawing vocabulary.
#include <emscripten.h>
#include <sstream>
using cairo_t = void;
constexpr int CAIRO_FILL_RULE_EVEN_ODD=1;
EM_JS(void,cairo_save,(void* p),{Module.ctx.save()});
EM_JS(void,cairo_restore,(void* p),{Module.ctx.restore()});
EM_JS(void,cairo_translate,(void* p,double x,double y),{Module.ctx.translate(x,y)});
EM_JS(void,cairo_scale,(void* p,double x,double y),{Module.ctx.scale(x,y)});
EM_JS(void,cairo_rotate,(void* p,double x),{Module.ctx.rotate(x)});
EM_JS(void,cairo_move_to,(void* p,double x,double y),{Module.ctx.moveTo(x,y)});
EM_JS(void,cairo_line_to,(void* p,double x,double y),{Module.ctx.lineTo(x,y)});
EM_JS(void,cairo_rectangle,(void* p,double x,double y,double w,double h),{Module.ctx.rect(x,y,w,h)});
EM_JS(void,cairo_curve_to,(void* p,double x,double y,double a,double b,double c,double d),{Module.ctx.bezierCurveTo(x,y,a,b,c,d)});
EM_JS(void,cairo_arc,(void* p,double x,double y,double r,double a,double b),{Module.ctx.arc(x,y,r,a,b)});
EM_JS(void,cairo_new_sub_path,(void* p),{Module.ctx.beginPath()});
EM_JS(void,cairo_close_path,(void* p),{Module.ctx.closePath()});
EM_JS(void,cairo_fill_preserve,(void* p),{Module.ctx.fill('evenodd')});
EM_JS(void,cairo_fill,(void* p),{Module.ctx.fill('evenodd');Module.ctx.beginPath()});
EM_JS(void,cairo_stroke,(void* p),{Module.ctx.stroke();Module.ctx.beginPath()});
EM_JS(void,cairo_clip,(void* p),{Module.ctx.clip();Module.ctx.beginPath()});
void cairo_set_fill_rule(void*,int){}
EM_JS(void,cairo_set_line_width,(void* p,double w),{Module.ctx.lineWidth=w});
EM_JS(void,cairo_set_source_rgba,(void* p,double r,double g,double b,double a),{
 const style='rgb('+Math.round(r*255)+','+Math.round(g*255)+','+Math.round(b*255)+')';
 Module.ctx.fillStyle=Module.ctx.strokeStyle=style;Module.ctx.globalAlpha=a;
});
EM_JS(void,cairo_set_dash,(void* p,double* ptr,int n,double offset),{
 Module.ctx.setLineDash(Array.from(HEAPF64.subarray(ptr/8,ptr/8+n)));Module.ctx.lineDashOffset=offset;
});
EM_JS(void,drawText,(const char* str,double x,double y,double size,unsigned col,int type,double align,double alpha),{
 const c=Module.ctx;
 c.font=(type===2?'bold ':type===1?'500 ':'400 ')+size+'px '+(type===3?'monospace':'Arial, sans-serif');
 c.textAlign=align==0?'left':align==1?'right':'center';c.textBaseline='middle';
 c.fillStyle='#'+col.toString(16).padStart(6,'0');c.globalAlpha=alpha;c.fillText(UTF8ToString(str),x,y+1);
});
EM_JS(void,paintPhoto,(double a),{Module.ctx.globalAlpha=a;Module.ctx.drawImage(Module.photo,0,0)});
EM_JS(void,beginOverlay,(),{
 const c=Module.ctx;c.save();c.scale(c.canvas.width/1080,c.canvas.height/1080);c.beginPath();
 c.lineCap='round';c.lineJoin='round';
});
EM_JS(void,endOverlay,(),{Module.ctx.restore()});
EM_JS(void,clearCanvas,(int col),{
 const c=Module.ctx;c.globalAlpha=1;c.fillStyle='#'+col.toString(16).padStart(6,'0');
 c.fillRect(0,0,c.canvas.width,c.canvas.height);
});
EM_JS(void,submitSprites,(float* data,int count),{Module.batch(HEAPF32.subarray(data/4,data/4+count))});
