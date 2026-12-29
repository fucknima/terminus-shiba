// Bodymovin vector shapes only. Time segments share the same outlines. The optional
// one-clip export is useful for players without marker-range playback.
import {round} from './model.mjs';
const prop=k=>({a:0,k});
const color=hex=>[0,2,4].map(i=>round(parseInt(hex.slice(i,i+2),16)/255,5)).concat(1);
function curveKey(t,s) {return {t,s,o:{x:.333,y:.333},i:{x:.667,y:.667}};}
const equal=(a,b)=>a.every((v,i)=>v===b[i]);
function timeline(clips,id,components,scale=1){
  const keys=[];
  const extract=row=>components.map(c=>round(row[c]*scale,4));
  for(const {start,clip} of clips){
    const rows=clip.tracks[id];
    const values=rows.map(extract);
    const changes=values.some(v=>!equal(v,values[0]));
    // Last sample at the end of a segment is identical to its first. Avoid two
    // different values on a shared time boundary when changing choreography.
    if(keys.length){
      const prev=keys.at(-1);
      if(prev.t===start){
        if(equal(prev.s,values[0]))keys.pop();
        else {
          // A one-ULP hold keeps the boundary distinct on float32 players
          // without changing the preceding pose at integer frame times.
          prev.t-=2**(Math.floor(Math.log2(start))-23);
          prev.h=1;
        }
      }else prev.h=1;
    }
    if(!changes)keys.push({t:start,s:values[0],h:1});
    else for(let j=0;j<rows.length;j++){
      const v=values[j];
      if(j>0 && j<rows.length-1 && equal(v,values[j-1]) && equal(v,values[j+1]))continue;
      keys.push(curveKey(start+rows[j][0],v));
    }
  }
  if(keys.every(k=>equal(k.s,keys[0].s)))return prop(components.length===1?keys[0].s[0]:keys[0].s);
  for(let i=0;i<keys.length;i++){
    const k=keys[i];
    if(i===keys.length-1){delete k.o;delete k.i;delete k.h;break;}
    if(k.h||equal(k.s,keys[i+1].s)){k.h=1;delete k.i;delete k.o;}
    else k.e=keys[i+1].s;
  }
  return {a:1,k:keys};
}
function form(n,index){
  const it=n.paths.map((p,i)=>({ty:'sh',nm:'curve '+(i+1),ind:i+1,ks:prop(p)}));
  if(n.stroke)it.push({ty:'st',nm:'Outline',c:prop(color(n.stroke)),o:prop(100),w:prop(n.width),lc:2,lj:2,ml:4});
  if(n.fill)it.push({ty:'fl',nm:'Coat',c:prop(color(n.fill)),o:prop(100),r:1});
  it.push({ty:'tr',p:prop([0,0]),a:prop([0,0]),s:prop([100,100]),r:prop(0),o:prop(100),sk:prop(0),sa:prop(0)});
  return {ty:'gr',nm:'Ink '+index,it};
}
export function lottie(model,sections,offset=0){
  // Shape keys and cut points share the composition clock. A layer's st
  // cannot be used as a substitute for shifting its animated shape keys.
  let duration=offset;
  const timelineClips=sections.map(clip=>{const start=duration;duration+=clip.frames;return {clip,start};});
  const markers=timelineClips.map(({clip,start})=>({tm:start,cm:clip.name,dr:clip.frames}));
  const layers=[];
  const children=model.nodes.map(()=>[]);
  model.nodes.forEach((n,i)=>{if(n.parent>=0)children[n.parent].push(i);});
  function sub(index){
    const n=model.nodes[index];if(!n.id)return form(n,index);
    const it=children[index].filter(i=>sections.some(c=>c.visible[i])).reverse().map(sub);
    const key=(cols,unit)=>timeline(timelineClips,n.id,cols,unit);
    it.push({ty:'tr',nm:n.id+' transform',a:prop(n.anchor),p:key([1,2]),s:key([4,5],100),
      r:key([3]),o:key([6],100),sk:prop(0),sa:prop(0)});
    return {ty:'gr',nm:n.id,it};
  }
  layers.push({ddd:0,ind:1,ty:4,nm:'Akamugi · '+model.kind,sr:1,ip:offset,op:duration,st:0,ao:0,bm:0,
    ks:{o:prop(100),a:prop([0,0,0]),p:prop([0,0,0]),s:prop([100,100,100]),r:prop(0)},
    shapes:[sub(0)]});
  return {v:'5.12.2',fr:30,ip:0,op:duration,w:64,h:64,nm:'Akamugi',ddd:0,assets:[],layers,markers};
}

// Keep every public marker in its original file even when that pose now has
// its own drawing. A cut changes the active vector layer, never the host URL.
export const playlists={
  lounge:'lounge listen relax drowsy sleep yawn butterfly cuddle',
  sit:'sit tilt wave beg smile pet scratch snack lick',
  stand:'stand walk trot bow sniff jump fetch run',
  belly:'belly',
  portrait:'portrait',
  effects:'hearts stars notes',
  comic:'lounge run sit snack drowsy sleep'
};
export const repetitions=(pack,name)=>pack==='comic'&&name==='run'?4:1;
export function sequence({rigs,clips},pack){
  const sections=[],markers=[];
  let frames=0;
  for(const name of playlists[pack].split(' ')){
    const clip=clips[name],count=repetitions(pack,name);
    markers.push({cm:name,tm:frames,dr:clip.frames*count});
    if(sections.at(-1)?.kind!==clip.kind)sections.push({kind:clip.kind,start:frames,list:[]});
    for(let i=0;i<count;i++)sections.at(-1).list.push(clip);
    frames+=clip.frames*count;
  }
  const layers=sections.map(({kind,start,list},i)=>{
    const [layer]=lottie(rigs[kind],list,start).layers;
    return {...layer,ind:i+1};
  });
  return {v:'5.12.2',fr:30,ip:0,op:frames,w:64,h:64,nm:'Akamugi · '+pack,ddd:0,assets:[],layers,markers};
}
