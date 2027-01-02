"use strict";

// DOM, camera and compositing for the C++ navigation simulation.
(async function homeNavigation() {
  const el = id => document.getElementById(id);
  const canvas = el("apartment"), ctx = canvas.getContext("2d");
  const status = el("travel"), journey = el("journey");
  const pause = el("pause-trip"), follow = el("follow"), parcel = el("parcel");
  const stops = [...document.querySelectorAll("[data-room]")];
  const reduced = matchMedia("(prefers-reduced-motion: reduce)");
  const room = new Image(), heights = new Image();
  room.src = "navigation/room.webp";
  heights.src = "navigation/height.png";
  const [module] = await Promise.all([
    fetch("navigation/home.wasm?v=1").then(async response => {
      if (!response.ok) throw Error("Navigation module unavailable");
      return WebAssembly.instantiate(await response.arrayBuffer());
    }),
    room.decode(), heights.decode()
  ]);
  const sim = module.instance.exports;
  const read = sim.readHome;
  const patch = document.createElement("canvas");
  const buffer = patch.getContext("2d");
  patch.width = 1200;
  patch.height = 840;
  buffer.drawImage(heights,0,0);
  const pixels = buffer.getImageData(0,0,1200,840).data;
  const depth = new Uint8Array(sim.memory.buffer,sim.surfaces(),1200*840);
  for (let i=0;i<depth.length;i++) depth[i]=pixels[i*4];

  let paused=false, close=false, visible=false, last=0, pending=0;
  let destination=3, rerouted=false, message="";
  let scale=1, ox=0, oy=0;
  const names = ["the kitchen","the sofa","the desk","the dock","your spot"];
  const roomScale=8.45, cos=Math.cos(.1), sin=Math.sin(.1), tilt=Math.sqrt(1-.72*.72);
  const clamp = (value,lo,hi) => Math.max(lo,Math.min(hi,value));
  const project = (x,z,h=0) => [
    ox+scale*(x*cos-z*sin),
    oy+scale*(.72*(x*sin+z*cos)+tilt*(.8-h))
  ];
  const moving = () => read(2)>0;

  function sprite(isParcel) {
    const x=read(isParcel?6:0), z=read(isParcel?7:1);
    const floor = x>-.3 && x<3.22 && z<.59 ? .024 :
      Math.abs(x-.7)<.389 && Math.abs(z-1.84)<.36 ? .057 : 0;
    const [u,v]=project(x,z,.23+floor);
    const width=scale*1.22;
    const n=clamp(Math.round(width*1.55),128,480);
    if (patch.width!==n) patch.width=patch.height=n;
    const ptr=sim.render(n,Number(isParcel));
    const rgba=new Uint8ClampedArray(sim.memory.buffer,ptr,n*n*4);
    buffer.putImageData(new ImageData(rgba,n,n),0,0);
    ctx.drawImage(patch,u-width/2,v-width/2,width,width);
  }

  function route() {
    if (!moving() && !read(3)) return;
    const [u,v]=project(read(12),read(13));
    const stroke=Math.max(scale*.035,canvas.width/215);
    ctx.save();
    ctx.beginPath();
    ctx.moveTo(...project(read(0),read(1)));
    for (let i=0;i<read(2);i++) ctx.lineTo(...project(read(8,i),read(9,i)));
    ctx.lineJoin="round";
    ctx.lineCap="round";
    ctx.lineWidth=stroke*2;
    ctx.strokeStyle="#fffdeeaf";
    ctx.stroke();
    ctx.lineWidth=stroke;
    ctx.strokeStyle="#075655";
    ctx.setLineDash([stroke*1.55,stroke*2]);
    ctx.stroke();
    ctx.setLineDash([]);
    ctx.beginPath();
    ctx.ellipse(u,v,stroke*3.5,stroke*2.55,0,0,Math.PI*2);
    ctx.fillStyle="#ff693a";
    ctx.fill();
    ctx.strokeStyle="#fff9e9";
    ctx.stroke();
    ctx.restore();
  }

  function draw() {
    const w=canvas.width,h=canvas.height;
    ctx.clearRect(0,0,w,h);
    scale=w/roomScale*(close?2.4:1);
    ox=w/2; oy=h/2;
    const [x,y]=project(read(0),read(1),.25);
    const panX=close?clamp(w/2-x,-.7*w,.7*w):0;
    const panY=close?clamp(h/2-y,-.7*h,.7*h):0;
    ox+=panX;oy+=panY;
    ctx.drawImage(room,ox-scale*roomScale/2,oy-scale*roomScale*.35,scale*roomScale,scale*roomScale*.7);
    route();
    const front=read(7)*cos+read(6)*sin>read(1)*cos+read(0)*sin;
    if (read(14)&&!front) sprite(true);
    sprite(false);
    if (read(14)&&front) sprite(true);
    const info = read(3) ? "Remove the parcel or choose another spot." :
      moving() ? read(4).toFixed(2)+" m to go · "+(paused?0:read(5)).toFixed(2)+" m/s" :
      read(14) ? "Parcel on the floor" : "Ready for a destination";
    if (journey.textContent!==info) journey.textContent=info;
  }

  function announce() {
    const target=names[destination];
    status.textContent = message || (read(3) ? "No clear path" :
      paused ? "Paused on the way to "+target :
      moving() ? (rerouted ? "Detour to " : "Heading to ")+target :
      (destination===3 ? "Doggu is at the dock" : "Arrived at "+target));
    pause.disabled=!moving();
    pause.textContent=paused?"Resume":"Pause";
    parcel.querySelector("span").textContent=read(14)?"Remove parcel":"Add parcel";
    stops.forEach((button,i)=>button.setAttribute("aria-pressed",String(destination===i)));
  }

  function schedule() {
    if (!pending && visible && !document.hidden) pending=requestAnimationFrame(frame);
  }
  function frame(time) {
    pending=0;
    if (!visible || document.hidden) return;
    const active=moving();
    if (!paused) {
      if (reduced.matches) {
        for (let i=0;i<300&&(moving()||read(10));i++) sim.advance(.1);
      } else if (last) sim.advance((time-last)/1000);
    }
    if (active&&!moving()) {message="";announce();}
    draw();
    last=time;
    if (!paused && (moving()||read(10))) schedule();
    else last=0;
  }

  function travel(id,x=0,z=0) {
    const outcome=sim.go(id,x,z);
    if (!outcome) {
      message="Choose an open spot on the floor";
    } else {
      destination=id;
      paused=false;
      message="";
      rerouted=false;
    }
    announce();
    schedule();
  }
  canvas.addEventListener("click",event=>{
    const rect=canvas.getBoundingClientRect();
    const sx=((event.clientX-rect.left)*canvas.width/rect.width-ox)/scale;
    const sy=((event.clientY-rect.top)*canvas.height/rect.height-oy)/scale;
    const forward=(sy-.8*tilt)/.72;
    const x=sx*cos+forward*sin,z=forward*cos-sx*sin;
    // Furniture is also a shortcut to the adjacent accessible stop.
    if (Math.abs(x)>3.62||Math.abs(z)>3.5) return;
    if (x<-.94&&z<-.67) travel(0);
    else if (x>0&&z< -1.3) travel(1);
    else if (x< -2.1&&z>.68) travel(2);
    else if (Math.abs(x-.70)<.42&&Math.abs(z-1.84)<.42) travel(3);
    else travel(4,x,z);
  });
  stops.forEach(button=>button.addEventListener("click",()=>travel(+button.dataset.room)));
  parcel.addEventListener("click",()=>{
    const wasMoving=moving();
    const result=sim.toggleParcel();
    message=result<0 ? "No space for a parcel here" : "";
    if (result>=0) rerouted=result===1&&wasMoving;
    if (!moving()) paused=false;
    announce();
    schedule();
  });
  pause.addEventListener("click",()=>{
    paused=!paused;
    message="";
    last=0;
    announce();
    schedule();
  });
  function setCamera(value) {
    close=value;
    follow.setAttribute("aria-pressed",String(close));
    follow.textContent=close?"Whole home":"Follow Doggu";
    canvas.classList.toggle("closeup",close);
    schedule();
  }
  follow.addEventListener("click",()=>setCamera(!close));
  el("reset-trip").addEventListener("click",()=>{
    sim.resetHome();
    destination=3;
    paused=rerouted=false;
    message="";
    setCamera(false);
    announce();
  });
  new IntersectionObserver(([entry])=>{
    visible=entry.isIntersecting;
    last=0;
    schedule();
  }).observe(canvas);
  new ResizeObserver(()=>{
    const width=Math.min(1800,Math.max(600,Math.round(canvas.clientWidth*devicePixelRatio)));
    if (canvas.width!==width) {
      canvas.width=width;
      canvas.height=Math.round(width*.7);
      schedule();
    }
  }).observe(canvas);
  document.addEventListener("visibilitychange",()=>{last=0;schedule();});
  sim.resetHome();
  el("directions").disabled=false;
  canvas.classList.add("ready");
  announce();
})().catch(error=>{
  console.error("Could not start home navigation",error);
  document.getElementById("travel").textContent="Please reload to start the simulation.";
});
