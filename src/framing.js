export const clamp = (x,a,b) => Math.max(a,Math.min(b,x))
export const ratio = kind => kind==='source'?1.64:1
export function constrain(meta, kind, frame) {
  const {width,height}=meta
  const h=ratio(kind), max=Math.min(width,height/h)
  frame.w=clamp(frame.w,Math.max(18,max/14),max)
  frame.x=clamp(frame.x,frame.w/2,width-frame.w/2)
  frame.y=clamp(frame.y,frame.w*h/2,height-frame.w*h/2)
  return frame
}
export function frameFor(meta,kind,index=0){
  const f=meta.faces[index],src=kind==='source'
  const {width,height}=meta
  const full=Math.min(width,height/ratio(kind))
  let x=width/2,y=height/2,w=full
  if(f){
    x=src?(Math.min(...f.jaw.map(p=>p[0]))+Math.max(...f.jaw.map(p=>p[0])))/2:(f.left[0]+f.right[0])/2
    y=(f.left[1]+f.right[1])/2+f.size*(src?.055:.079)
    w=f.size*(src?1.024:1.93)
  }
  return constrain(meta,kind,{x,y,w,face:index,mask:!!meta.matte})
}
