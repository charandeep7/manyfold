import engine from '/render.mjs'
let wasm,face
const status=(state,progress)=>postMessage({type:'progress',state,progress})
function jpeg(size){
 const start=wasm._jpeg(size)
 const bytes=wasm.HEAPU8.subarray(start,start+wasm._jpegLength())
 return new Blob([bytes],{type:'image/jpeg'})
}
function bitmap(pixels){
 const canvas=new OffscreenCanvas(pixels.width,pixels.height)
 canvas.getContext('2d').putImageData(pixels,0,0)
 return canvas
}
let last
async function prepare({source,matte,target,config}){
 status('composing',3)
 wasm=await engine()
 wasm.photo=bitmap(source)
 for(const [n,image] of [source,matte,target].entries()){
  if(!image)continue
  const destination=wasm._inputBuffer(n)
  wasm.HEAPU8.set(image.data,destination)
 }
 status('composing',6)
 const p=wasm.ccall('prepareScene','number',['string'],[config])
 face=bitmap(new ImageData(new Uint8ClampedArray(wasm.HEAPU8.buffer,p,340*540*4),340,540))
 const cutout=await face.convertToBlob({type:'image/png'})
 const csv=wasm.UTF8ToString(wasm._getCSV())
 if(csv.trim().split('\n').length!==10001)throw Error('Unexpected layout. Please reframe your photos.')
 wasm.progress=()=>{}
 const preview=jpeg(3240)
 postMessage({type:'preview',preview,csv,cutout,progress:12,state:'composing'})
}
self.onmessage=async({data})=>{
 try{
  if(data.source)await prepare(data)
  if(data.mode==='portrait'){
   wasm.progress=k=>{const percent=Math.round(15+84*k);if(percent!==last)status('printing',last=percent)}
   postMessage({type:'ready',file:jpeg(10800)})
  }else{
   status('filming',13)
   const {movie}=await import('/film.js')
   const {file,resolution}=await movie(wasm,face,k=>status('filming',Math.round(13+86*k)))
   postMessage({type:'ready',file,resolution})
  }
 }catch(e){postMessage({type:'error',error:e.message||'Could not render. Try a different photo.'})}
}
