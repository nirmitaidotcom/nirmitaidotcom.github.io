import {readFileSync,writeFileSync} from 'node:fs'
const files={
  WHT:'src/nirmit-light.svg', WASM:process.argv[2], LOGO:'src/nirmit.svg', BOLD:'src/manrope-700.woff', BODY:'src/manrope-400.woff'
}
let page=readFileSync('src/page.html','utf8').replace('@@JS@@', () => readFileSync('src/bridge.js','utf8')).replace(/@@(\w+)@@/g,(_,key)=>readFileSync(files[key]).toString('base64'))
writeFileSync('index.html',page)

// Static hero fallback from the exact same C++ scene as the interactive dog.
import {deflateSync,crc32} from 'node:zlib'
const {instance:{exports:lab}}=await WebAssembly.instantiate(readFileSync(files.WASM))
const w=960,h=880
lab.control(7,2,0)
const pixels=lab.frame(w,h,0)
const rgba=Buffer.from(lab.memory.buffer,pixels,w*h*4)
const raw=Buffer.alloc(w*h*4+h)
for(let i=0;i<h;i++)rgba.copy(raw,i*(w*4+1)+1,i*w*4,(i+1)*w*4)
function uint32(i){const b=Buffer.alloc(4);b.writeUInt32BE(i);return b}
function chunk(name,data){
  const body=Buffer.concat([Buffer.from(name),data])
  return Buffer.concat([uint32(data.length),body,uint32(crc32(body))])
}
writeFileSync('doggu.png',Buffer.concat([
  Buffer.from('89504e470d0a1a0a','hex'),
  chunk('IHDR',Buffer.concat([uint32(w),uint32(h),Buffer.from([8,6,0,0,0])])),
  chunk('IDAT',deflateSync(raw)),chunk('IEND',Buffer.alloc(0))
]))
