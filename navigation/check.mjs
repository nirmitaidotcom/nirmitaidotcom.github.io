// Exercise the shipped binary, including turns, interrupted trips and replans.
import {readFileSync} from "node:fs";
import assert from "node:assert/strict";
const {instance:{exports:sim}} = await WebAssembly.instantiate(readFileSync(new URL("home.wasm",import.meta.url)));
const read=sim.readHome;
const pos=()=>[read(0),read(1)];
let sampled=0, detours=0, blocked=0;

function step() {
  const [x,z]=pos();
  sim.advance(1/60);
  assert.ok(read(11)>=.42999,"Doggu must clear every obstacle including the parcel");
  assert.ok(Math.hypot(read(0)-x,read(1)-z)<=.86/60+.00001,"Unexpected jump");
  sampled++;
}
function finish(){
  for(let i=0;i<1500&&(read(2)||read(10));i++)step();
  assert.equal(read(2),0,"Route timed out");
  assert.equal(read(3),0,"Unexpected blocked trip");
  assert.deepEqual(pos(),[read(12),read(13)]);
  assert.equal(read(4),0);
  assert.equal(read(5),0);
}
function go(id){
  const before=pos();
  assert.equal(sim.go(id,0,0),1);
  assert.deepEqual(pos(),before);
}
function drop(){
  const before=pos(),d=read(4);
  const result=sim.toggleParcel();
  assert.deepEqual(pos(),before);
  if(result===1){
    detours++;
    if(read(3)){
      blocked++;
      for(let i=0;i<10;i++)step();
      assert.deepEqual(pos(),before);
      assert.equal(sim.toggleParcel(),0);
    } else assert.ok(read(4)>d,"Parcel must change the route");
  }
  return result;
}
for(let from=0;from<4;from++)for(let to=0;to<4;to++){
  if(from===to)continue;
  for(let frames of [-1,0,60,125]){
    sim.resetHome();
    go(from);
    finish();
    go(to);
    if(frames!==-1){
      for(let i=0;i<frames&&read(2);i++)step();
      if(read(2))drop();
    }
    finish();
  }
}
sim.resetHome();
go(0);
for(let i=0;i<48;i++)step();
assert.equal(drop(),1);
assert.equal(read(3),0);
for(let i=0;i<30;i++)step();
assert.equal(sim.toggleParcel(),0);
go(2);
finish();
assert.equal(sim.go(4,1.42,-.4),0,"Reject the coffee table");
assert.equal(sim.go(4,8,8),0,"Reject outside the room");
assert.equal(sim.go(4,1.66,1.26),1);
finish();
sim.resetHome();
assert.equal(sim.toggleParcel(),1);
go(0);
finish();
assert.equal(sim.toggleParcel(),0);
assert.ok(detours>=20);
console.log(`Passed all destination pairs, free floor, redirects and ${detours} parcel drops (${blocked} stops). Checked ${sampled} steps.`);
