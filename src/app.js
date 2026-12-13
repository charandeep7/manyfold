import {makeJob} from './jobs.js'
import {frameFor,constrain,ratio,clamp} from './framing.js'

const $=s=>document.querySelector(s), all=s=>[...document.querySelectorAll(s)]
const icon=s=>`<svg aria-hidden="true"><use href="#i-${s}"/></svg>`
const kinds=['source','target']
const ui={source:null,target:null}
const pending={source:0,target:0}
const demo='/sample/preview.jpg'
let mode='portrait',job=null,busy=false,revision=0,previewUrl=demo,swapped=false
const message=text=>{$('#feedback').textContent=text;$('#feedback').hidden=!text}
const waiting=()=>!!(pending.source||pending.target)
const isMobile=()=>matchMedia('(max-width:790px)').matches
function refresh(){
 const ready=job?.[mode]&&!busy
 $('#spec').textContent=mode==='video'?(job?.resolution===1080?'1,080 × 1,080 px · 60 fps':'2,160 × 2,160 px · 60 fps'):'10,800 × 10,800 px'
 all('[data-type]').forEach(button=>{
  button.setAttribute('aria-pressed',button.dataset.type===mode)
  button.disabled=busy
 })
 $('#reset').textContent=ui.source||ui.target?'Start over':'Use example'
 $('#reset').disabled=busy||waiting()
 $('#swap').disabled=busy||waiting()
 all('.slot button').forEach(b=>b.disabled=busy)
 $('#create').disabled=!!waiting()
 $('#create').hidden=busy||ready
 $('#download').hidden=!ready
 if(ready){
  $('#download').href=job[mode];$('#download').download=mode==='video'?'manyfold-reveal.mp4':'manyfold-portrait.jpg'
  $('#download span').textContent=mode==='video'?'Download video':'Download image'
 }
 const label=waiting()?'Preparing photos…':mode==='video'?'Create video':'Create mosaic'
 $('#create').innerHTML=label+' '+icon('right')
 $('.task').hidden=!busy
 $('#play-result').hidden=!job?.video
 $('#veil').hidden=!busy||job?.preview
 if(busy){
  const progress=job?.progress||1
  const stages={queued:'Preparing export',composing:'Arranging 10,000 faces',printing:'Exporting full resolution',filming:'Rendering video',complete:'Finishing up'}
  $('#step').textContent=(stages[job?.state]||'Preparing render')+' · '+progress+'%'
  $('[role=progressbar]').setAttribute('aria-valuenow',progress)
  $('[role=progressbar] span').style.width=progress+'%'
 }
}
function invalidate(){
 revision++
 if(job){job.dispose();job=null}
 busy=false;message('');showPreview(demo);refresh()
}
function forget(kind){
 if(!ui[kind])return

 ui[kind].image.close()
 ui[kind]=null
}
function paintSlot(kind){
 const el=$('#'+kind), data=ui[kind],source=kind==='source'
 const title=source?'Source photo':'Target photo'
 const placeholder=swapped?kinds[source?1:0]:kind
 const sub=source?'Face to repeat':'Portrait to recreate'
 el.innerHTML=`<input type="file" hidden accept="image/jpeg,image/png,image/webp" aria-label="${title}">
  <button class="drop ${data?'filled':''}" aria-label="${data?'Replace':'Upload'} ${title.toLowerCase()}">
  ${data?`<img alt=""><strong>${title}</strong>${icon('upload')}`:`<span class="stack"><img src="/sample/${placeholder}.jpg" alt="" draggable="false"><i>${icon('upload')}</i></span><strong>${title}</strong><span class="hint">${sub}</span>`}
  </button>
  ${data?`<button class="tiny remove" aria-label="Remove ${title.toLowerCase()}" title="Remove">${icon('close')}</button>
  <button class="tiny crop" title="Crop" aria-label="Crop ${title.toLowerCase()}">${icon('crop')}</button>`:''}`
 const input=el.querySelector('input')
 el.querySelector('.drop').onclick=()=>input.click()
 input.onchange=()=>{if(input.files[0])loadPhoto(kind,input.files[0]);input.value=''}
 if(data){
  let {w,x,y}=data.frame
  const canvas=document.createElement('canvas')
  canvas.width=canvas.height=480
  const ctx=canvas.getContext('2d'),side=Math.min(data.meta.width,data.meta.height,w*(source?1.55:1))
  ctx.drawImage(data.image,clamp(x-side/2,0,data.meta.width-side),clamp(y-side/2,0,data.meta.height-side),side,side,0,0,480,480)
  el.querySelector('img').src=canvas.toDataURL('image/jpeg',.92)
  el.querySelector('.remove').onclick=()=>{forget(kind);paintSlot(kind);invalidate()}
  el.querySelector('.crop').onclick=()=>openCrop(kind)
 }
 el.ondragover=e=>{e.preventDefault();if(!busy)el.classList.add('drag')}
 el.ondragleave=e=>{if(!el.contains(e.relatedTarget))el.classList.remove('drag')}
 el.ondrop=e=>{
  e.preventDefault();el.classList.remove('drag')
  if(busy||waiting())return
  const files=e.dataTransfer.files
  if(files.length>1){loadPhoto('source',files[0]);loadPhoto('target',files[1])}
  else if(files[0])loadPhoto(kind,files[0])
 }
}
async function loadPhoto(kind,file){
 if(!file||busy||pending[kind])return
 if(!['image/png','image/jpeg','image/webp'].includes(file.type))return message('Choose a JPG, PNG, or WebP image.')
 if(file.size>20*1024**2)return message('That file is larger than 20 MB. Choose a smaller image.')
 pending[kind]=1;message('');refresh()
 let bitmap
 try{
  const full=await createImageBitmap(file,{imageOrientation:'from-image'})
  if(Math.min(full.width,full.height)<64||full.width*full.height>85000000){
   full.close();throw Error('Choose a photo at least 64 pixels across and under 85 megapixels.')
  }
  const fit=Math.min(1,2600/Math.max(full.width,full.height))
  const canvas=document.createElement('canvas')
  canvas.width=Math.round(full.width*fit);canvas.height=Math.round(full.height*fit)
  const c=canvas.getContext('2d',{alpha:false})
  c.fillStyle='white';c.fillRect(0,0,canvas.width,canvas.height)
  c.imageSmoothingQuality='high'
  c.drawImage(full,0,0,canvas.width,canvas.height);full.close()
  const jpg=await new Promise(resolve=>canvas.toBlob(resolve,'image/jpeg',.95))
  if(!jpg)throw Error('Try a smaller photo.')
  bitmap=await createImageBitmap(jpg)
  let meta
  try{
   const {analyze}=await import('/vision.js')
   meta=await analyze(bitmap)
  }catch{
   meta={width:bitmap.width,height:bitmap.height,faces:[],matte:null}
  }
  forget(kind)
  ui[kind]={image:bitmap,meta,frame:frameFor(meta,kind)}
  bitmap=null
  paintSlot(kind);invalidate()
 }catch(e){bitmap?.close();message(e instanceof DOMException?'This file could not be read. Try a different photo.':e.message)}
 finally{
  pending[kind]=0;refresh()
  if(!waiting()&&!$('#feedback').textContent&&ui.source&&!ui.source.meta.faces.length)message('Automatic framing unavailable. Use Crop to center the face in the oval.')
 }
}
function swap(){
 if(!ui.source&&!ui.target){swapped=!swapped}
 ;[ui.target,ui.source]=[ui.source,ui.target]
 for(const kind of kinds){
  if(ui[kind])ui[kind].frame=frameFor(ui[kind].meta,kind,ui[kind].frame.face)
  paintSlot(kind)
 }
 invalidate()
}
$('#swap').onclick=swap
$('#reset').onclick=async()=>{
 if(ui.source||ui.target){
  swapped=false
  kinds.forEach(k=>{forget(k);paintSlot(k)})
  invalidate()
 }else{
  try{
   $('#reset').disabled=true
   const data=await Promise.all(kinds.map(k=>fetch('/sample/'+k+'.jpg').then(res=>res.blob())))
   await Promise.all(kinds.map((k,i)=>loadPhoto(k,data[swapped?1-i:i])))
  }catch{message('Could not load the example. Choose two photos instead.')}
  finally{refresh()}
 }
}
all('[data-type]').forEach(b=>b.onclick=()=>{mode=b.dataset.type;refresh()})
function showPreview(url){
 if(url===previewUrl)return
 previewUrl=url;zoom=1;pan={x:0,y:0}
 fetchDetails(url,url===demo?null:job)
 $('#preview').src=url;$('#lens').hidden=true
 const example=url===demo
 $('#stamp span').textContent=example?'Example':'Your mosaic'
 $('#preview').alt=(example?'Example':'Your')+' portrait made of 10,000 faces'
 renderPreview()
}
async function create(){
 if(busy||waiting())return
 const missing=kinds.find(k=>!ui[k])
 if(missing){
  message('Choose '+(!ui.source&&!ui.target?'a source and target photo':missing==='source'?'a source photo':'a target photo')+' to begin.')
  $('#'+missing+' button').focus()
  $('#'+missing+' input').click()
  return
 }
 message('')
 const key=++revision
 busy=true
 if(job)Object.assign(job,{state:'queued',progress:0})
 refresh()
 try{
  job??=makeJob(ui)
  await job.run(mode,()=>{
   if(key!==revision)return
   if(job.preview)showPreview(job.preview)
   refresh()
  })
  if(key!==revision)return
  if(mode==='video'&&job.resolution===1080)message('This device supports video exports at 1080 × 1080. Your 60 fps MP4 is ready.')
  refresh()
  if(isMobile())$('#download').scrollIntoView({behavior:'smooth',block:'center'})
 }catch(e){
  if(key===revision){
   if(job&&!job.preview){job.dispose();job=null}
   message(e.message)
  }
 }finally{if(key===revision){busy=false;refresh()}}
}
$('#create').onclick=create
$('#cancel').onclick=()=>{invalidate();message('Render canceled. Your photos are ready to use again.')}

// The loupe samples the actual mosaic pixels, including after a custom render.
const art=$('#artwork'),preview=$('#preview'),lens=$('#lens')
let zoom=1,pan={x:0,y:0},glass=true,point={x:.76,y:.705},drag=null
const steps=[1,1.5,2,3,4,6,8,12,16]
function renderPreview(){
 pan.x=clamp(pan.x,1-zoom,0);pan.y=clamp(pan.y,1-zoom,0)
 preview.style.transform=`translate(${pan.x*100}%,${pan.y*100}%) scale(${zoom})`
 $('#level').textContent=Math.round(zoom*100)+'%'
 $('#less').disabled=zoom===1;$('#more').disabled=zoom===steps.at(-1)
 $('#glass').setAttribute('aria-pressed',glass)
 art.classList.toggle('panning',zoom>1)
 drawLens()
}
function drawLens(){
 lens.hidden=!glass||!preview.complete||!preview.naturalWidth
 if(lens.hidden)return
 const size=preview.naturalWidth,windowSize=lens.clientWidth/art.clientWidth
 const x=(point.x-pan.x)/zoom,y=(point.y-pan.y)/zoom
 const s=size*windowSize/Math.max(9,zoom*1.6)
 lens.style.left=point.x*100+'%';lens.style.top=point.y*100+'%'
 const context=lens.getContext('2d')
 context.imageSmoothingQuality='high'
 if(details)return details(context,x*1080,y*1080,s/size*1080)
 context.drawImage(preview,x*size-s/2,y*size-s/2,s,s,0,0,lens.width,lens.height)
}
function moveLens(x,y){
 point={x:clamp(x,.175,.825),y:clamp(y,.175,.825)};drawLens()
}
function changeZoom(z,center={x:.5,y:.5}){
 const old=zoom;zoom=z
 for(const key of ['x','y'])pan[key]=center[key]-(center[key]-pan[key])*z/old
 if(z>1)glass=false
 renderPreview()
}
$('#glass').onclick=()=>{glass=!glass;renderPreview()}
$('#less').onclick=()=>changeZoom(steps[Math.max(0,steps.indexOf(zoom)-1)])
$('#more').onclick=()=>changeZoom(steps[Math.min(steps.length-1,steps.indexOf(zoom)+1)])
$('#level').onclick=()=>changeZoom(1)
function relative(e){
 const rect=art.getBoundingClientRect()
 return {x:(e.clientX-rect.left)/rect.width,y:(e.clientY-rect.top)/rect.height}
}
art.onpointerdown=e=>{
 if(e.target.closest('button')||!e.isPrimary)return
 art.setPointerCapture(e.pointerId);drag={...relative(e),pan:{...pan}}
 if(zoom===1){glass=true;moveLens(drag.x,drag.y);renderPreview()}
}
art.onpointermove=e=>{
 if(!e.isPrimary)return
 let {x,y}=relative(e)
 if(drag&&zoom>1){pan={x:drag.pan.x+x-drag.x,y:drag.pan.y+y-drag.y};renderPreview()}
 else if(glass && (drag||e.pointerType==='mouse')&&!e.target.closest('button'))moveLens(x,y)
}
art.onpointerup=art.onpointercancel=art.onlostpointercapture=()=>{drag=null}
art.ondblclick=e=>{if(!e.target.closest('button'))changeZoom(zoom===1?4:1,relative(e))}
art.onkeydown=e=>{
 if(e.target!==art)return
 const [dx,dy]=({ArrowLeft:[-1,0],ArrowRight:[1,0],ArrowDown:[0,1],ArrowUp:[0,-1]})[e.key]||[0,0]
 if(dx||dy){
  e.preventDefault()
  if(zoom>1){pan.x-=dx*.1;pan.y-=dy*.1;renderPreview()}
  else{glass=true;moveLens(point.x+dx*.04,point.y+dy*.04);renderPreview()}
 }else if(e.key==='+'||e.key==='=')$('#more').click()
 else if(e.key==='-')$('#less').click()
}
preview.onload=drawLens
new ResizeObserver(drawLens).observe(art)
const stage=$('#stage'),full=$('#full')
function fullscreenUI(open){
 $('#expand').innerHTML=icon(open?'shrink':'expand')
 $('#expand').title=open?'Exit full screen':'Expand preview'
 $('#expand').setAttribute('aria-label',$('#expand').title)
}
$('#expand').onclick=()=>{
 if(full.open)return full.close()
 full.append(stage);fullscreenUI(true);full.showModal();drawLens()
}
full.onclose=()=>{$('main').append(stage);fullscreenUI(false);drawLens();$('#expand').focus({preventScroll:true})}
const movie=$('#movie'),player=$('#movie video')
function play(url){player.src=url;movie.showModal();player.play().catch(()=>{})}
$('#example').onclick=()=>play('/sample/movie.mp4')
$('#play-result').onclick=()=>play(job.video)
movie.onclose=()=>{player.pause();player.removeAttribute('src');player.load()}
$('#how').onclick=()=>$('#help').showModal()
all('dialog').forEach(d=>d.addEventListener('click',e=>{
 const r=d.getBoundingClientRect()
 if(e.target===d&&(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom))d.close()
}))

// Crop in the same coordinate system passed to the native renderer.
const crop=$('#crop'),canvas=$('#crop-canvas'),slider=$('#crop input[type=range]'),faces=$('#faces')
let editing=null,frame=null,anchor=null,baseWidth=1,unit=1
function drawCrop(){
 const {meta,image}=ui[editing], h=ratio(editing)
 constrain(meta,editing,frame)
 const ctx=canvas.getContext('2d'),S=canvas.width
 unit=S*.86/(frame.w*h)
 ctx.fillStyle='#373530';ctx.fillRect(0,0,S,S)
 ctx.drawImage(image,S/2-frame.x*unit,S/2-frame.y*unit,meta.width*unit,meta.height*unit)
 ctx.beginPath()
 if(editing==='source')ctx.ellipse(S/2,S/2,frame.w*unit/2,frame.w*h*unit/2,0,0,Math.PI*2)
 else ctx.rect(.07*S,.07*S,.86*S,.86*S)
 ctx.strokeStyle='white';ctx.lineWidth=3;ctx.stroke()
 ctx.rect(0,0,S,S);ctx.fillStyle='rgba(20,18,14,.55)';ctx.fill('evenodd')
 slider.value=baseWidth/frame.w
}
function openCrop(kind){
 const {meta}=ui[kind];editing=kind;frame={...ui[kind].frame}
 baseWidth=Math.min(meta.width,meta.height/ratio(kind))
 $('#crop h2').textContent=kind==='source'?'Frame the face':'Frame the portrait'
 $('#matte').hidden=kind==='target'||!meta.matte
 $('#matte input').checked=frame.mask
 faces.hidden=meta.faces.length<2;faces.replaceChildren(...meta.faces.map((_,i)=>new Option('Face '+(i+1),String(i))))
 faces.value=String(frame.face)
 crop.showModal();drawCrop()
}
slider.oninput=()=>{frame.w=baseWidth/Number(slider.value);drawCrop()}
canvas.onpointerdown=e=>{
 if(!e.isPrimary)return
 canvas.setPointerCapture(e.pointerId)
 anchor={x:e.clientX,y:e.clientY,ox:frame.x,oy:frame.y,d:canvas.width/Math.min(canvas.clientWidth,canvas.clientHeight)/unit}
}
canvas.onpointermove=e=>{
 if(!anchor)return
 frame.x=anchor.ox-(e.clientX-anchor.x)*anchor.d;frame.y=anchor.oy-(e.clientY-anchor.y)*anchor.d;drawCrop()
}
canvas.onpointerup=canvas.onpointercancel=canvas.onlostpointercapture=()=>{anchor=null}
canvas.onkeydown=e=>{
 const delta={ArrowLeft:[-1,0],ArrowRight:[1,0],ArrowDown:[0,1],ArrowUp:[0,-1]}[e.key]
 if(delta){e.preventDefault();frame.x+=delta[0]*frame.w*.03;frame.y+=delta[1]*frame.w*.03;drawCrop()}
}
$('#reframe').onclick=faces.onchange=()=>{
 frame=frameFor(ui[editing].meta,editing,Number(faces.value))
 $('#matte input').checked=frame.mask;drawCrop()
}
$('#save').onclick=()=>{
 frame.mask=$('#matte input').checked;ui[editing].frame=frame
 crop.close();paintSlot(editing);invalidate()
}
kinds.forEach(paintSlot);refresh()

// Use the high-resolution cutout for the loupe. Cache tinted copies only in the
// current neighborhood so a long drag does not allocate 10,000 image buffers.
let details=null,requestId=0
async function fetchDetails(url,custom){
 const id=++requestId
 details=null
 const dir=url.slice(0,url.lastIndexOf('/')+1)
 try{
  const [image,res]=custom?[new Response(custom.cutout),new Response(custom.csv)]:await Promise.all([fetch(dir+'cutout.png'),fetch(dir+'placements.csv')])
  if(!image.ok||!res.ok)return
  const bitmap=await createImageBitmap(await image.blob())
  const list=(await res.text()).trim().split('\n').slice(1).map(s=>s.split(',').map(Number))
  if(id!==requestId){bitmap.close();return}
  const surface=document.createElement('canvas')
  surface.width=170;surface.height=270
  const ctx=surface.getContext('2d')
  ctx.imageSmoothingQuality='high'
  ctx.drawImage(bitmap,0,0,170,270);bitmap.close()
  const rgba=ctx.getImageData(0,0,170,270).data
  let r=0,g=0,b=0,weight=0
  for(let i=0;i<rgba.length;i+=4){
   const a=rgba[i+3];weight+=a;r+=rgba[i]*a;g+=rgba[i+1]*a;b+=rgba[i+2]*a
  }
  const cache=new Map()
  const pixels=ctx.createImageData(170,270),dst=pixels.data
  const mean=[r/weight+6,g/weight+6,b/weight+6]
  function colored(row){
   const [key,,,,,,red,green,blue]=row
   if(cache.has(key))return cache.get(key)
   let next
   if(cache.size>=70){
    const first=cache.keys().next().value;next=cache.get(first);cache.delete(first)
   }else{
    next=document.createElement('canvas');next.width=170;next.height=270
   }
   const l=red*.26+green*.63+blue*.11, gain=.123+.345*clamp(Math.min((l+3)/85,(265-l)/75),0,1)
   const dr=red-mean[0]*gain,dg=green-mean[1]*gain,db=blue-mean[2]*gain
   for(let i=0;i<rgba.length;i+=4){
    dst[i]=dr+rgba[i]*gain;dst[i+1]=dg+rgba[i+1]*gain;dst[i+2]=db+rgba[i+2]*gain;dst[i+3]=rgba[i+3]
   }
   next.getContext('2d').putImageData(pixels,0,0);cache.set(key,next)
   return next
  }
  details=(context,u,v,windowWidth)=>{
   const z=lens.width/windowWidth
   context.fillStyle='#98786c';context.fillRect(0,0,lens.width,lens.height)
   for(const row of list){
    const dx=row[1]-u,dy=row[2]-v,w=row[3]
    if(Math.abs(dx)>windowWidth/2+w||Math.abs(dy)>windowWidth/2+w)continue
    const sprites=colored(row)
    context.save()
    context.translate(lens.width/2+dx*z,lens.height/2+dy*z)
    context.rotate(row[5]*Math.PI/180)
    context.scale(w*z/313,w*z/313)
    context.drawImage(sprites,-171,-260,340,540)
    context.restore()
   }
  }
  drawLens()
 }catch{ /* The preview itself continues to work without the extra detail layer. */ }
}
renderPreview();fetchDetails(demo)
