import { Input, Output, MP4, Mp4OutputFormat, BlobSource, BufferTarget, CanvasSource, EncodedPacketSink, EncodedAudioPacketSource, canEncodeVideo } from 'mediabunny'

// Vertex attributes come from the same C++ timeline and layering as the still.
function compositor(target,source) {
 const canvas=new OffscreenCanvas(target.canvas.width,target.canvas.height)
 const gl=canvas.getContext('webgl2',{alpha:true,premultipliedAlpha:true,antialias:false,depth:false,stencil:false})
 if(!gl) return canvasBatch(target,source)
 const program=gl.createProgram()
 function attach(type,code){
  const shader=gl.createShader(type)
  gl.shaderSource(shader,code)
  gl.compileShader(shader)
  if(!gl.getShaderParameter(shader,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(shader))
  gl.attachShader(program,shader)
 }
 attach(gl.VERTEX_SHADER,`#version 300 es
 precision highp float;
 layout(location=0) in vec4 placement;
 layout(location=1) in vec4 color;
 layout(location=2) in vec2 fx;
 out vec2 uv;
 flat out vec4 bias;
 flat out vec2 style;
 void main(){
   uv=vec2(gl_VertexID&1,gl_VertexID>>1);
   vec2 p=(uv*vec2(340.,540.)-vec2(171.,260.))*(placement.z/313.);
   float c=cos(placement.w),s=sin(placement.w);
   vec2 pos=placement.xy+mat2(c,s,-s,c)*p;
   gl_Position=vec4(pos*vec2(1./540.,-1./540.)+vec2(-1.,1.),0.,1.);
   bias=color;style=fx;
 }`)
 attach(gl.FRAGMENT_SHADER,`#version 300 es
 precision highp float;
 in vec2 uv;
 flat in vec4 bias;
 flat in vec2 style;
 uniform sampler2D face;
 out vec4 frag;
 void main(){
   vec4 sampleColor=texture(face,uv,style.y);
   vec3 col=clamp(sampleColor.rgb*bias.a+bias.rgb*sampleColor.a,0.,sampleColor.a);
   frag=vec4(col*(1.-style.y*.098),sampleColor.a)*style.x;
 }`)
 gl.linkProgram(program)
 if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error('Could not initialize video graphics.')
 gl.useProgram(program)
 gl.bindTexture(gl.TEXTURE_2D,gl.createTexture())
 gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL,true)
 gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,source)
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE)
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE)
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR_MIPMAP_LINEAR)
 gl.generateMipmap(gl.TEXTURE_2D)
 gl.bindBuffer(gl.ARRAY_BUFFER,gl.createBuffer())
 gl.bufferData(gl.ARRAY_BUFFER,10010*40,gl.STREAM_DRAW)
 for(let i=0;i<3;i++){
  gl.enableVertexAttribArray(i)
  gl.vertexAttribPointer(i,i===2?2:4,gl.FLOAT,false,40,16*i)
  gl.vertexAttribDivisor(i,1)
 }
 gl.enable(gl.BLEND);gl.blendFunc(gl.ONE,gl.ONE_MINUS_SRC_ALPHA)
 return data=>{
  if(gl.isContextLost())throw Error('Graphics memory ran low. Close other tabs and try again.')
  gl.clear(gl.COLOR_BUFFER_BIT)
  gl.bufferSubData(gl.ARRAY_BUFFER,0,data)
  gl.drawArraysInstanced(gl.TRIANGLE_STRIP,0,4,data.length/10)
  target.drawImage(canvas,0,0)
 }
}

// Software path for machines without WebGL2.
function canvasBatch(ctx,source){
 const cache=new Map(),buffers={}
 function sprite(row){
  const side=row[2]>140?340:row[2]>36?110:32
  const hash=[side,...Array.from(row.slice(4,8),n=>Math.round(n*255)),Math.round(row[9]*3)].join(',')
  if(cache.has(hash))return cache.get(hash)
  if(!buffers[side]){
   const c=new OffscreenCanvas(side,Math.round(side*540/340)),c2=c.getContext('2d')
   c2.drawImage(source,0,0,c.width,c.height)
   buffers[side]=c2.getImageData(0,0,c.width,c.height)
  }
  const pixels=buffers[side],out=new OffscreenCanvas(side,pixels.height),dc=out.getContext('2d')
  const image=new ImageData(side,pixels.height),gain=row[7],shade=1-row[9]*.098
  for(let i=0;i<image.data.length;i+=4){
   for(let ch=0;ch<3;ch++)image.data[i+ch]=(pixels.data[i+ch]*gain+255*row[4+ch])*shade
   image.data[i+3]=pixels.data[i+3]
  }
  dc.putImageData(image,0,0)
  if(side<=110){
   if(cache.size>1500)cache.delete(cache.keys().next().value)
   cache.set(hash,out)
  }
  return out
 }
 return data=>{
  ctx.save();ctx.scale(ctx.canvas.width/1080,ctx.canvas.height/1080)
  for(let i=0;i<data.length;i+=10){
   const row=data.subarray(i,i+10),k=row[2]/313
   ctx.save();ctx.translate(row[0],row[1]);ctx.rotate(row[3]);ctx.globalAlpha=row[8]
   ctx.drawImage(sprite(row),-171*k,-260*k,340*k,540*k);ctx.restore()
  }
  ctx.restore()
 }
}
export async function movie(wasm,face,progress){
 let size=0,rate
 for(const candidate of [2160,1080]){
  rate=candidate===2160?29000000:10500000
  if(await canEncodeVideo('avc',{width:candidate,height:candidate,frameRate:60,bitrate:rate})){
   size=candidate;break
  }
 }
 if(!size)throw Error('This browser cannot encode MP4. Try the latest Chrome or Safari, or choose Image.')
 const canvas=new OffscreenCanvas(size,size)
 wasm.ctx=canvas.getContext('2d',{alpha:false})
 wasm.batch=compositor(wasm.ctx,face)
 const output=new Output({format:new Mp4OutputFormat({fastStart:'in-memory'}),target:new BufferTarget()})
 const video=new CanvasSource(canvas,{codec:'avc',bitrate:rate,keyFrameInterval:2})
 const audio=new EncodedAudioPacketSource('aac')
 output.addVideoTrack(video,{frameRate:60})
 output.addAudioTrack(audio)
 const res=await fetch('/sample/score.m4a')
 if(!res.ok)throw Error('The music could not load. Please retry.')
 const input=new Input({formats:[MP4],source:new BlobSource(await res.blob())})
 const track=await input.getPrimaryAudioTrack(),decoderConfig=await track.getDecoderConfig()
 const packets=new EncodedPacketSink(track).packets()
 await output.start()
 let next=await packets.next(),first=true
 try{
  for(let i=0;i<900;i++){
   while(!next.done&&next.value.timestamp<=(i+1)/60){
    const packet=next.value
    if(packet.timestamp>=0){
     await audio.add(packet,first?{decoderConfig}:undefined);first=false
    }
    next=await packets.next()
   }
   if(i<=780)wasm._drawFrame(i)
   await video.add(i/60,1/60)
   if(i%9===0)progress(i/900)
  }
  video.close();audio.close()
  await output.finalize()
  return {file:new Blob([output.target.buffer],{type:'video/mp4'}),resolution:size}
 }catch(error){
  await output.cancel().catch(()=>{})
  throw error
 }finally{input.dispose();wasm.ctx=null;wasm.batch=null}
}
