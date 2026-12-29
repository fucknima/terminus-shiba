// No display server required. Project every visible outline through the same joint hierarchy.
import {library,sample} from '../src/model.mjs';
import {playlists,repetitions} from '../src/lottie.mjs';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const {rigs,clips}=library();
const published=Object.keys(playlists).filter(k=>k!=='comic').flatMap(k=>playlists[k].split(' '));
assert.deepEqual(published.sort(),Object.keys(clips).sort());
assert.equal(playlists.comic,'lounge run sit snack drowsy sleep');
for(const [kind,list] of Object.entries(playlists)){
 const json=JSON.parse(readFileSync(new URL('../Lottie/'+kind+'.json',import.meta.url),'utf8'));
 assert.deepEqual(json.assets,[]);
 assert.deepEqual([json.fr,json.ip,json.w,json.h],[30,0,64,64]);
 let start=0;
 const markers=list.split(' ').map(name=>{
   const tm=start,dr=clips[name].frames*repetitions(kind,name);
   start+=dr;
   return {cm:name,tm,dr};
 });
 assert.deepEqual(json.markers,markers);
 assert.equal(json.op,start);
 const visit=(parts,layer)=>parts.forEach(part=>{
   assert(['gr','sh','fl','st','tr'].includes(part.ty));
   if(part.ty==='gr')visit(part.it,layer);
   if(part.ty==='tr')for(const k of ['a','p','r','s','o']){
     if(!part[k].a)continue;
     let previous=-1;
     assert.equal(part[k].k[0].t,layer.ip);
     for(const key of part[k].k){
       assert(key.t>previous && key.t<=layer.op && key.s.every(Number.isFinite));
       previous=key.t;
     }
   }
 });
 let cursor=0;
 for(const layer of json.layers){
   assert.equal(layer.ty,4);
   assert.equal(layer.st,0);
   assert.equal(layer.ip,cursor);
   assert(layer.op>layer.ip);
   cursor=layer.op;
   visit(layer.shapes,layer);
 }
 assert.equal(cursor,start);
}
function mat([x,y,d,sx,sy],[u,v]){
  const c=Math.cos(d*Math.PI/180),s=Math.sin(d*Math.PI/180);
  return [sx*c,sx*s,-sy*s,sy*c,x-u*sx*c+v*sy*s,y-u*sx*s-v*sy*c];
}
function mul([a,b,c,d,tx,ty],[e,f,g,h,x,y]){
 return [a*e+c*f,b*e+d*f,a*g+c*h,b*g+d*h,a*x+c*y+tx,b*x+d*y+ty];
}
function outline(paths){
 const list=[];
 for(const path of paths){
   const v=path.v;
   for(let i=0;i<v.length;i++){
     const a=v[i],j=(i+1)%v.length,b=v[j],p=path.o[i],q=path.i[j];
     list.push(...a);
     if(!j&&!path.c)break;
     if(!(p[0]||p[1]||q[0]||q[1]))continue;
     for(let k=1;k<12;k++){
       const t=k/12,u=1-t;
       for(let axis=0;axis<2;axis++)list.push(u*u*u*a[axis]+3*u*u*t*(a[axis]+p[axis])+3*u*t*t*(b[axis]+q[axis])+t*t*t*b[axis]);
     }
   }
 }
 return Float64Array.from(list);
}
const failures=[];
let ticks=0,smallest=64;
for(const {name,kind,tracks,visible,frames} of Object.values(clips)){
 const {nodes}=rigs[kind],points=nodes.map(n=>n.id?null:outline(n.paths));
 let clearance=64;
 for(let t=0;t<=frames;t+=.5){
   ticks++;
   const matrices=[],alpha=[];
   nodes.forEach((n,i)=>{
     if(!visible[i])return;
     const j=n.parent;
     if(n.id){
       const state=sample(tracks[n.id],t);
       alpha[i]=(j<0?1:alpha[j])*state[5];
       const matrix=mat(state,n.anchor);
       matrices[i]=j<0?matrix:mul(matrices[j],matrix);
       assert(matrices[i].every(Number.isFinite));
       return;
     }
     if(alpha[j]<=.001)return;
     const [a,b,c,d,tx,ty]=matrices[j],v=points[i];
     const pad=n.width*Math.max(Math.hypot(a,c),Math.hypot(b,d))/2;
     for(let k=0;k<v.length;k+=2){
       const x=v[k]*a+v[k+1]*c+tx,y=v[k]*b+v[k+1]*d+ty;
       const margin=Math.min(x,y,64-x,64-y)-pad;
       if(margin<clearance)clearance=margin;
     }
   });
 }
 console.log(name,frames+'f',visible.filter(Boolean).length+' nodes',clearance.toFixed(3)+'pt clearance');
 if(clearance<1)failures.push(name);
 smallest=Math.min(smallest,clearance);
}
assert.deepEqual(failures,[],'Clipped or close to viewport: '+failures.join(', '));
console.log('PASS',Object.keys(clips).length,'loops,',ticks,'samples, min clearance',smallest.toFixed(3));
