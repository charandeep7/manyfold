// No upload API. Only pixel buffers within this browser are handed to the render worker.
function sample(image,meta,frame,w,h,cx,cy,units){
 const canvas=document.createElement('canvas')
 canvas.width=w;canvas.height=h
 const ctx=canvas.getContext('2d',{alpha:false})
 ctx.imageSmoothingQuality='high'
 const k=units/frame.w,dx=cx-frame.x*k,dy=cy-frame.y*k
 const dw=meta.width*k,dh=meta.height*k
 ctx.drawImage(image,dx,dy,dw,dh)
 // Repeat edge pixels in the editor's overscan area only.
 const right=dx+dw,bottom=dy+dh
 if(dx>0)ctx.drawImage(image,0,0,1,image.height,0,dy,dx+.5,dh)
 if(right<w)ctx.drawImage(image,image.width-1,0,1,image.height,right-.5,dy,w-right+1,dh)
 if(dy>0)ctx.drawImage(canvas,0,Math.ceil(dy),w,1,0,0,w,dy+1)
 if(bottom<h)ctx.drawImage(canvas,0,Math.floor(bottom)-1,w,1,0,bottom-.5,w,h-bottom+1)
 return ctx.getImageData(0,0,w,h)
}
function geometry({meta,frame},source){
 const {x,y,w,face}=frame
 const f=meta.faces[face]
 const near=f&&Math.abs((f.left[0]+f.right[0])/2-x)<w*(source?.20:.51)&&Math.abs(f.left[1]-y)<w*(source?.28:.56)
 const points=near?[f.size,...f.left,...f.right,...f.nose,...f.lips,source?f.jaw.length:0,...(source?f.jaw.flat():[])]:Array(10).fill(0)
 return [x,y,w,...points].join(' ')
}
export function makeJob({source:a,target:b}){
 const source=sample(a.image,a.meta,a.frame,650,600,346,260,313)
 const matte=a.frame.mask&&a.meta.matte?sample(a.meta.matte,a.meta,a.frame,340,540,171,260,313):null
 const target=sample(b.image,b.meta,b.frame,1080,1080,540,540,1080)
 const config=[geometry(a,true),geometry(b,false),Number(!!matte),0x98786c].join(' ')
 const worker=new Worker('/job.js',{type:'module'})
 const urls=[]
 const url=blob=>{const s=URL.createObjectURL(blob);urls.push(s);return s}
 const job={
  worker,progress:1,state:'composing',
  dispose(){worker.terminate();urls.forEach(u=>URL.revokeObjectURL(u))},
  run(mode,update){
   return new Promise((resolve,reject)=>{
    worker.onmessage=({data})=>{
     const {type,progress,state}=data
     if(type==='error'){reject(Error(data.error));return}
     if(type==='preview'){
      job.cutout=data.cutout;job.csv=data.csv;job.preview=url(data.preview)
     }
     if(type==='ready'){
      job[mode]=url(data.file);job.resolution=data.resolution;resolve();return
     }
     job.progress=progress;job.state=state;update()
    }
    worker.onerror=e=>reject(Error(e.message||'Rendering stopped. Refresh the page and try again.'))
    worker.postMessage(job.preview?{mode}:{mode,source,matte,target,config})
   })
  }
 }
 return job
}
