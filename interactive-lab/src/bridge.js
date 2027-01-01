// Browser adapter. All 3D geometry, motion, rasterization and measurements are in C++.
const $=id=>document.getElementById(id)
const surface=$('cell'), ctx=surface.getContext('2d',{alpha:false})
const parts=[...document.querySelectorAll('[data-type]')]
const shapes=[...document.querySelectorAll('[data-part]')]
const tricks=[...document.querySelectorAll('[data-trick]')]
const labels=['Ready','Gripping part','Unloading','Placing part','Hand retracting','Capturing profile']
const responses=['Ready to play','Happy wag','Shaking paws','Taking a bow']
const embedded=document.body.classList.contains('embed')
const reduced=matchMedia('(prefers-reduced-motion: reduce)')
if(embedded && window.parent!==window){
  new ResizeObserver(()=>parent.postMessage({kind:'lab-height',height:Math.ceil(document.querySelector('main').getBoundingClientRect().height)},location.origin==='null'?'*':location.origin)).observe(document.querySelector('main'))
}
async function start(api){
  const decal=new Image()
  decal.src="data:image/svg+xml;base64,@@WHT@@"
  await decal.decode()
  const stamp=document.createElement('canvas')
  stamp.width=1020;stamp.height=208
  const pen=stamp.getContext('2d')
  pen.drawImage(decal,0,0,1020,208)
  new Uint8Array(api.memory.buffer,api.logoBuffer(),1020*208*4).set(pen.getImageData(0,0,1020,208).data)
  const {state,frame,feed,control,memory}=api
  let dog=false,drag=null,scheduled=0,settle=0,last=0,prior='',pointer=false
  const sensor=busy=>{
    const c=$('a').getContext('2d')
    $('standby').hidden=!busy
    $('a').parentNode.classList.toggle('idle',!!busy)
    const w=c.canvas.width,h=c.canvas.height
    if(busy){c.clearRect(0,0,w,h);return}
    c.putImageData(new ImageData(new Uint8ClampedArray(memory.buffer,feed(),w*h*4),w,h),0,0)
    const [left,right,top,seat]=[0,1,2,3].map(i=>api.lineAt(i))
    const mark=(x1,y1,x2,y2)=>{c.moveTo(x1,y1);c.lineTo(x2,y2)}
    c.lineWidth=6;c.strokeStyle='#127462';c.beginPath()
    const y=api.lineAt(4),x=right+117
    c.fillStyle='rgba(248,248,248,.72)'
    c.fillRect(0,seat,w,h-seat)
    c.strokeStyle='#456561';c.lineWidth=4
    mark(70,seat,w-70,seat);c.stroke();c.beginPath()
    c.strokeStyle='#148469';c.lineWidth=7
    mark(left,y-36,left,y+36);mark(right,y-36,right,y+36);mark(left,y,right,y)
    mark(w/2,top,x+18,top);mark(right-36,seat,x+18,seat);mark(x,top,x,seat)
    c.stroke()
  }
  function update(){
    const phase=state(6),paused=state(5),trick=state(10),type=state(0)
    $('progress').style.transform='scaleX('+(dog?0:state(9)/1000)+')'
    const aligned=state(11)
    const lid=state(16),closed=lid!==2
    const key=[dog,phase,paused,trick,type,aligned,lid].join()
    if(key===prior)return
    prior=key
    $('status').textContent=dog?responses[trick]:paused?'Paused':aligned?'Camera axis':labels[phase]
    $('status').dataset.state=(dog?trick:phase)?'busy':'idle'
    if(dog){
      document.querySelector('.hint').hidden=false
      document.querySelector('.tools').hidden=false
      tricks.forEach((b,i)=>b.classList.toggle('active',i+1===trick))
      return
    }
    if(closed)$('status').textContent=lid?'Moving cover':'Enclosed'
    $('cover').disabled=!!phase||lid===1
    $('cover').classList.toggle('closed',closed)
    $('cover').textContent=lid===0?'Open enclosure':lid===1?'Moving cover…':'Close enclosure'
    $('compare').disabled=!!phase||closed
    $('compare').setAttribute('aria-pressed',!!aligned)
    $('compare').textContent=aligned?'Show setup':'Compare profile'
    document.querySelector('.hint').hidden=!!aligned||closed
    document.querySelector('.tools').hidden=!!aligned||closed
    const shape=Math.floor(type/3)
    shapes.forEach((b,i)=>{b.disabled=!!phase||lid===1;b.setAttribute('aria-pressed',i===shape)})
    parts.forEach((b,i)=>{b.disabled=!!phase||lid===1;b.setAttribute('aria-pressed',i===type%3)})
    const display=k=>(state(k)/100).toFixed(2)
    $('diameterName').textContent=['Base Ø','Flange Ø','Shank Ø'][shape]
    $('diameterTarget').textContent=display(12)+' ± '+display(14)
    $('heightTarget').textContent=display(13)+' ± '+display(15)
    $('runname').textContent=!phase?'Replay placement':paused?'Resume':'Pause'
    $('runicon').setAttribute('d',phase&&!paused?'M5 4h4v16H5zM15 4h4v16h-4z':'M6 4l14 8-14 8z')
    $('capture').textContent=closed?'Standby':phase?'Waiting':'Simulated'
    sensor(phase||closed)
    const diameter=state(7),height=state(8)
    ;['aD','aH'].forEach((id,i)=>{
      const el=$(id)
      el.textContent=phase||closed?'—':(state(i+1)/100).toFixed(2)
      el.classList.toggle('warn',!phase&&!closed&&!(i%2?height:diameter))
    })
    const result=$('result')
    result.className=phase||closed?'waiting':(!diameter||!height)?'warn':''
    $('run').disabled=lid===1
    if(closed)$('runname').textContent='Open and measure'
    result.textContent=closed?'Open to inspect the part':phase?paused?'Placement paused':phase===5?'Measuring…':'Waiting for a clear view':!diameter?'Diameter out of tolerance':!height?'Height out of tolerance':'Both dimensions within tolerance'
  }
  function request(){
    if(!scheduled)scheduled=requestAnimationFrame(draw)
  }
  function draw(now){
    scheduled=0
    const moving=dog?state(10):state(16)===1||(state(6)&&!state(5))
    let w=surface.clientWidth,h=surface.clientHeight
    if(!w||!h)return
    let scale=Math.min(moving||pointer?1:Math.max(1.7,window.devicePixelRatio),Math.sqrt((moving||pointer?230000:1760000)/(w*h)),2000/w,1540/h)
    w=Math.max(1,Math.floor(w*scale));h=Math.max(1,Math.floor(h*scale))
    if(surface.width!==w||surface.height!==h){surface.width=w;surface.height=h}
    const ptr=frame(w,h,last?Math.max(0,(now-last)*.001):0)
    if(!ptr)throw Error('Scene too large')
    ctx.putImageData(new ImageData(new Uint8ClampedArray(memory.buffer,ptr,w*h*4),w,h),0,0)
    update()
    last=moving?now:0
    if(moving)request()
  }
  function act(n,v=0,w=0){control(n,v,w);request()}
  function interactive(){
    pointer=true;clearTimeout(settle)
    settle=setTimeout(()=>{pointer=false;request()},145)
  }
  function choose(mode){
    dog=mode;last=0;drag=null
    $('concept').textContent=dog?'Illustrative concept · Virtual home assistant':'Illustrative concept · Simulated equipment and readings'
    $('cover').hidden=dog
    $('pet').setAttribute('aria-pressed',dog)
    $('met').setAttribute('aria-pressed',!dog)
    for(const id of ['gauge','parts','about','mIntro','selector'])$(id).hidden=dog
    for(const id of ['dogpanel','dIntro'])$(id).hidden=!dog
    document.body.classList.toggle('puppy',dog)
    surface.setAttribute('aria-label',(dog?'Doggu. Click or press Enter for a happy wag.':'Single-camera part gauge.')+' Drag or use arrow keys to rotate. Press Home to restore the view.')
    act(7,+dog)
  }
  $('met').onclick=()=>choose(false)
  $('pet').onclick=()=>choose(true)
  $('compare').onclick=()=>act(10)
  function loadPart(id,replay=false){
    if(state(16)===0)act(12,1,+reduced.matches)
    act(reduced.matches&&!replay?11:0,id)
  }
  $('cover').onclick=()=>act(12,+(state(16)===0),+reduced.matches)
  shapes.forEach((button,i)=>button.onclick=()=>loadPart(i*3+state(0)%3))
  parts.forEach((button,i)=>button.onclick=()=>loadPart(3*Math.floor(state(0)/3)+i))
  tricks.forEach((button,i)=>button.onclick=()=>act(8,i+1))
  $('run').onclick=()=>state(6)?act(2):loadPart(state(0),true)
  $('reset').onclick=()=>{act(3);act(5)}
  $('in').onclick=()=>act(6,1.16)
  $('out').onclick=()=>act(6,1/1.16)
  $('home').onclick=()=>{act(5);act(9)}
  surface.onpointerdown=e=>{
    if(!e.isPrimary||state(11)||(!dog&&state(16)!==2))return
    surface.setPointerCapture(e.pointerId);drag={x:e.clientX,y:e.clientY,travel:0}
  }
  surface.onpointermove=e=>{
    if(!e.isPrimary)return
    if(drag){
      const x=e.clientX-drag.x,y=e.clientY-drag.y
      drag.x=e.clientX;drag.y=e.clientY;drag.travel+=Math.abs(x)+Math.abs(y)
      if(drag.travel>3){interactive();act(4,-x*.009,y*.008)}
    }else if(dog&&e.pointerType==='mouse'){
      const rect=surface.getBoundingClientRect()
      interactive();act(9,(e.clientX-rect.left)*2/rect.width-1,1-(e.clientY-rect.top)*2/rect.height)
    }
  }
  surface.onpointerup=e=>{
    if(!e.isPrimary)return
    if(dog&&drag&&drag.travel<=4)act(8,1)
    drag=null
  }
  surface.onlostpointercapture=()=>{drag=null}
  surface.onpointerleave=()=>{if(dog&&!drag)act(9,0,0)}
  surface.onkeydown=e=>{
    if(!dog&&(state(11)||state(16)!==2))return
    const actions={ArrowLeft:[4,-.12,0],ArrowRight:[4,.12,0],ArrowUp:[4,0,.1],ArrowDown:[4,0,-.1],Home:[5],'+':[6,1.16],'-':[6,1/1.16]}
    if(dog)actions.Enter=[8,1]
    if(Object.hasOwn(actions,e.key)){e.preventDefault();act(...actions[e.key])}
  }
  new ResizeObserver(request).observe(surface)
  document.addEventListener('visibilitychange',()=>{last=0})
  act(3);act(12,0,1);choose(!embedded&&location.hash==='#doggu')
}
WebAssembly.instantiate(Uint8Array.from(atob('@@WASM@@'),c=>c.charCodeAt(0))).then(({instance})=>start(instance.exports)).catch(()=>{
  $('error').hidden=false
  $('error').textContent='Unable to start the 3D lab. Open the downloaded HTML file in a browser with WebAssembly enabled.'
})
