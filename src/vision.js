import {FilesetResolver, FaceLandmarker, ImageSegmenter} from '@mediapipe/tasks-vision'

let models
async function init(){
 const files=await FilesetResolver.forVisionTasks('/vision')
 const detector=await FaceLandmarker.createFromOptions(files,{
  baseOptions:{modelAssetPath:'/vision/face.task',delegate:'CPU'},
  numFaces:6,runningMode:'IMAGE',minFaceDetectionConfidence:.42,minFacePresenceConfidence:.45
 })
 const segmenter=await ImageSegmenter.createFromOptions(files,{
  baseOptions:{modelAssetPath:'/vision/person.tflite',delegate:'CPU'},
  runningMode:'IMAGE',outputCategoryMask:false,outputConfidenceMasks:true
 }).catch(()=>null)
 return {detector,segmenter}
}
export async function analyze(image){
 const {width,height}=image
 const {detector,segmenter}=await (models??=init())
 const canvas=document.createElement('canvas')
 const scale=Math.min(1,920/Math.max(width,height))
 canvas.width=Math.round(width*scale);canvas.height=Math.round(height*scale)
 canvas.getContext('2d').drawImage(image,0,0,canvas.width,canvas.height)
 const result=detector.detect(canvas)
 const faces=result.faceLandmarks.map(mesh=>{
  const pt=i=>[mesh[i].x*width,mesh[i].y*height]
  const mid=(i,j)=>[(mesh[i].x+mesh[j].x)*width/2,(mesh[i].y+mesh[j].y)*height/2]
  const jaw=[234,93,132,58,172,136,150,149,176,148,152,377,400,378,379,365,397,288,361,323,454].map(pt)
  const size=Math.max(Math.abs(pt(234)[0]-pt(454)[0])*1.15,Math.abs(pt(152)[1]-pt(10)[1])*.80)
  return {size,jaw,left:mid(33,133),right:mid(362,263),lips:mid(13,14),nose:pt(1)}
 }).sort((a,b)=>b.size-a.size)
 let matte=null
 if(segmenter){
  const seg=segmenter.segment(canvas)
  try{
   const mask=seg.confidenceMasks.at(-1)
   const values=mask.getAsFloat32Array()
   matte=document.createElement('canvas')
   matte.width=mask.width;matte.height=mask.height
   const ctx=matte.getContext('2d'),pix=ctx.createImageData(mask.width,mask.height)
   for(let i=0;i<values.length;i++){
    pix.data[4*i]=values[i]*255;pix.data[4*i+3]=255
   }
   ctx.putImageData(pix,0,0)
  }finally{seg.close()}
 }
 return {width,height,faces,matte}
}
