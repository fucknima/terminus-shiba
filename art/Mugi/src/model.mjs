// Compile the authoring curves once. No SVG parser or evaluation in the iOS host.
import assert from 'node:assert/strict';
import {rig} from './character.mjs';
import {films,pose,nativeOrder} from './motion.mjs';
export const round=(x,d=3)=>Object.is(+x.toFixed(d),-0)?0:+x.toFixed(d);
export const xy=([x,y])=>[round(x/4,4),round(y/4,4)];
const diff=(a,b)=>a.map((x,i)=>round(x-b[i],4));
export function bezier(d){
  const tokens=d.match(/[MLCQZ]|-?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?/gi);
  assert.equal(d.replace(/[\s,]/g,''),tokens.join(''));
  const paths=[];
  let p=null,i=0;
  const num=()=>{const n=+tokens[i++];assert(Number.isFinite(n));return n;};
  const point=()=>[num(),num()];
  function add(end,a=null,b=null){
    if(a)p.o[p.v.length-1]=xy(diff(a,p.last));
    p.v.push(xy(end));p.i.push(b?xy(diff(b,end)):[0,0]);p.o.push([0,0]);p.last=end;
  }
  while(i<tokens.length){
    const cmd=tokens[i++];
    if(cmd==='M'){
      p={v:[],i:[],o:[],c:false};paths.push(p);add(point());
    }else if(cmd==='L')add(point());
    else if(cmd==='Q'){
      const q=point(),z=point(),near=pt=>pt.map((v,j)=>(v+2*q[j])/3);
      add(z,near(p.last),near(z));
    }else if(cmd==='C'){
      const a=point(),b=point();add(point(),a,b);
    }else if(cmd==='Z'){p.c=true;}
    else throw Error('Unexpected path command '+cmd);
  }
  for(const path of paths){
    // SVG often ends a cubic at the start vertex before Z. Lottie stores that tangent on v[0].
    if(path.c&&path.v.length>2&&path.v[0].every((c,i)=>c===path.v.at(-1)[i])){
      path.v.pop();path.o.pop();path.i[0]=path.i.pop();
    }
    delete path.last;
  }
  return paths;
}
export function makeRig(kind) {
  const nodes=[],defaults={};
  function visit(obj,parent){
    const index=nodes.length;
    if(obj.id){
      const {id,x,y,ax,ay}=obj;
      assert(!defaults[id]);defaults[id]=[x,y,0,1,1,1];
      nodes.push({parent,id,anchor:xy([ax,ay])});
      obj.items.forEach(child=>visit(child,index));
    }else{
      const {fill,stroke,width,d}=obj;
      assert(!fill||/^[0-9A-F]{6}$/.test(fill));assert(!stroke||/^[0-9A-F]{6}$/.test(stroke));
      nodes.push({parent,fill,stroke,width:round(width/4,4),paths:bezier(d)});
    }
  }
  visit(rig(kind),-1);
  return {kind,nodes,defaults};
}
const errorLimits=[.024,.024,.14,.0018,.0018,.005];
export const blend=(a,b,t)=>a.map((x,i)=>x*(1-t)+b[i]*t);
export function sample(track,t){
  let j=1;
  while(j<track.length&&track[j][0]<t)j++;
  if(j===track.length)return track.at(-1).slice(1);
  const [a,...start]=track[j-1],[b,...end]=track[j];
  return blend(start,end,(t-a)/(b-a));
}
// Reduce a uniformly timed reference to the fewest useful linear key intervals.
// The error is per component so eyelid transparency does not drown in positional units.
function simplify(frames) {
  const keys=[];
  function split(l,r){
    let peak=1,m=-1;
    for(let i=l+1;i<r;i++){
      const v=blend(frames[l],frames[r],(i-l)/(r-l));
      for(let j=0;j<v.length;j++){
        const delta=Math.abs(v[j]-frames[i][j])/errorLimits[j];
        if(delta>peak){m=i;peak=delta;}
      }
    }
    if(m>=0){split(l,m);split(m,r);}else keys.push([l,...frames[l]]);
  }
  const n=frames.length-1;
  split(0,n);keys.push([n,...frames[n]]);
  if(keys.every(k=>k.slice(1).every((v,j)=>v===frames[0][j])))keys.length=1;
  return keys;
}
export function compile(kind,name,frames,still,model) {
  const data={};
  for(let j=0;j<=frames;j++){
    const state=pose(kind,name,j/frames,model.defaults);
    for(const id of Object.keys(model.defaults)){
      const [x,y,r,sx,sy,opacity]=state[id];
      const key=[...xy([x,y]),round(r,2),round(sx),round(sy),round(opacity)];
      assert(key.every(Number.isFinite));assert(opacity>=0&&opacity<=1);
      (data[id]??=[]).push(key);
    }
  }
  const tracks={};
  const visible=[];
  for(const [id,values] of Object.entries(data)){
    assert.deepEqual(values[0],values.at(-1),name+': open loop at '+id);
    tracks[id]=simplify(values);
  }
  for(const [index,node] of model.nodes.entries()){
    visible[index]=(node.parent===-1||visible[node.parent])&&(!node.id||tracks[node.id].some(k=>k[6]!==0));
  }
  return {kind,name,frames,still,tracks,visible};
}
export function library(){
  const rigs={},clips={};
  for(const [kind,list] of Object.entries(films)){
    const model=rigs[kind]=makeRig(kind);
    for(const [name,[frames,still]] of Object.entries(list)){
      clips[name]=compile(kind,name,frames,still,model);
    }
  }
  assert.deepEqual(Object.keys(clips).sort(),[...nativeOrder].sort());
  return {rigs,clips:Object.fromEntries(nativeOrder.map(name=>[name,clips[name]]))};
}
