import {round,sample} from './model.mjs';
const n=x=>round(x,3);
function svgD(paths) {
  return paths.map(({v,i,o,c})=>{
    let d='M'+v[0].map(n).join(' ');
    for(let j=1;j<v.length+(c?1:0);j++){
      const a=j-1,b=j%v.length;
      if(o[a][0]||o[a][1]||i[b][0]||i[b][1]){
        const q=(a,b)=>a.map((s,k)=>n(s+b[k]));
        d+='C'+q(v[a],o[a]).concat(q(v[b],i[b]),v[b].map(n)).join(' ');
      }else if(b)d+='L'+v[b].map(n).join(' ');
    }
    return d+(c?'Z':'');
  }).join('');
}
export function sprite(model,clip,live=true,at=clip.still) {
 const kids=model.nodes.map(()=>[]);
 for(const [idx,node] of model.nodes.entries())if(idx&&clip.visible[idx])kids[node.parent].push(idx);
 function elem(index){
  const part=model.nodes[index];
  if(!part.id){
    const paint=part.fill?'#'+part.fill:'none';
    const pen=part.stroke?' stroke="#'+part.stroke+'" stroke-width="'+part.width+'"':'';
    return '<path fill="'+paint+'"'+pen+' d="'+svgD(part.paths)+'"/>';
  }
  const keys=clip.tracks[part.id];
  const still=sample(keys,at*clip.frames);
  const dur=clip.frames/30;
  function wrap(s,type,columns){
    const values=keys.map(row=>columns.map(j=>row[j+1]).join(' '));
    const initial=columns.map(j=>n(still[j])).join(' '),opacity=type==='opacity';
    const dynamic=live&&!values.every(v=>v===values[0]);
    if(!dynamic && (initial==='0 0'&&type==='translate'||initial==='1 1'&&type==='scale'||initial==='1'&&opacity||initial==='0'&&type==='rotate'))return s;
    const attr=opacity?'opacity="'+initial+'"':'transform="'+type+'('+initial+')"';
    let tag='';
    if(dynamic) {
      const start=opacity?'animate attributeName="opacity"':'animateTransform attributeName="transform" type="'+type+'"';
      tag='<'+start+' values="'+values.join(';')+'" keyTimes="'+keys.map(k=>round(k[0]/clip.frames,6)).join(';')+'" dur="'+dur+'s" repeatCount="indefinite"/>';
    }
    return '<g '+attr+'>'+tag+s+'</g>';
  }
  const [x,y]=part.anchor;
  let s=kids[index].map(elem).join('\n');
  if(x||y)s='<g transform="translate('+-x+' '+-y+')">'+s+'</g>';
  s=wrap(s,'scale',[3,4]);s=wrap(s,'rotate',[2]);s=wrap(s,'translate',[0,1]);
  return wrap(s,'opacity',[5]);
 }
 return elem(0);
}
export function preview({rigs,clips}){
 const panel=(name,x,y,size,at)=>{
  const c=clips[name];
  return '<g transform="translate('+x+' '+y+') scale('+size/64+')">'+sprite(rigs[c.kind],c,true,at)+'</g>';
 };
 // Quiet colours outside the transparent assets. Each viewport is a 64 pt drawing.
 return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 960 440" width="960" height="440" stroke-linejoin="round" stroke-linecap="round">
<title>Akamugi · lounge, wave, walk, sleep and play bow</title>
<rect width="960" height="440" rx="24" fill="#FBF2DE"/>
<path fill="#F8D487" d="M75 252 A147 147 0 1 1 369 252 Z"/>
<path fill="#F7E6C6" d="M0 254 Q105 238 225 269 Q380 300 452 255 V440 H24 Q0 440 0 416 Z"/>
<path fill="#DFEFE9" d="M452 0 H706 V220 H452Z M706 220 H960 V416 Q960 440 936 440 H706Z"/>
${panel('lounge',8,-6,440,0)}
${panel('wave',476,2,211)}
${panel('walk',727,2,211)}
${panel('sleep',460,204,234)}
${panel('bow',724,224,213)}
</svg>\n`;
}
