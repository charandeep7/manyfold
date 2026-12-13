import {build} from 'esbuild'
import {mkdir, readFile, copyFile, stat, readdir, rm, lstat} from 'node:fs/promises'
import {createHash} from 'node:crypto'
import {dirname} from 'node:path'
import assert from 'node:assert/strict'

const allowed=new Set()
const approved=new Map((await readFile('approved.sha256','utf8')).trim().split('\n').map(line=>line.split(/\s+/).reverse()))
const out='dist/'
await rm(out,{force:true,recursive:true})
async function copy(from,to){
 assert((await lstat(from)).isFile(),from+' must be a regular file')
 if(/^(demo|models)\//.test(from)){
  const digest=createHash('sha256').update(await readFile(from)).digest('hex')
  assert.equal(digest,approved.get(from),'Unexpected sample or model: '+from)
 }
 await mkdir(dirname(out+to),{recursive:true})
 await copyFile(from,out+to)
 allowed.add(to)
}
for(const file of ['_headers','credits.txt','index.html','mark.svg','styles.css'])await copy('src/'+file,file)
for(const file of ['source.jpg','target.jpg','cutout.png','preview.jpg','movie.mp4','score.m4a','placements.csv'])await copy('demo/'+file,'sample/'+file)
for(const file of ['render.mjs','render.wasm'])await copy('engine/'+file,file)
for(const file of ['face.task','person.tflite'])await copy('models/'+file,'vision/'+file)
const vision='node_modules/@mediapipe/tasks-vision/'
for(const file of ['vision_wasm_internal.js','vision_wasm_internal.wasm'])await copy(vision+'wasm/'+file,'vision/'+file)
for(const file of ['LICENSE','NOTICE'])await copy(vision+file,'vision/'+file+'.txt')
await copy('node_modules/mediabunny/LICENSE','mediabunny-license.txt')
for(const name of ['app','vision','job','film']){
 await build({entryPoints:['src/'+name+'.js'],external:['/render.mjs','/film.js','/vision.js'],bundle:true,format:'esm',platform:'browser',minify:true,target:'es2022',outfile:out+name+'.js',legalComments:'inline'})
 allowed.add(name+'.js')
}
for(const file of await readdir(out,{recursive:true})){
 const meta=await stat(out+file)
 if(meta.isDirectory())continue
 assert(allowed.has(file),'Unexpected file '+file)
 assert(meta.size<25*1024**2,file+' too large')
}
console.log('Verified all '+allowed.size+' build files. Only approved fictional media and checked models are included.')
