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
// These rooms exist only in the sample sheet. Every exported animation has a
// transparent background with its own contact shadow and no embedded images.
const rooms=[
  `<path fill="#F4E6CC" d="M0 0H714V640H0Z"/>
  <path fill="#BFAB8E" d="M0 185L66 76H578L714 248V638H0Z"/>
  <path fill="#AC8864" d="M172 0H583V95H172Z"/>
  <path fill="#997454" d="M205 0H552V94H205Z"/>
  <path fill="#C99D74" d="M0 164L61 32L172 36V88L65 81L0 187Z"/>
  <path fill="#BC9875" d="M584 51L714 217L714 260L583 94Z"/>
  <path d="M0 185L65 81L172 84V95H583L714 257 M0 164L61 32L172 36 M62 32L65 81 M51 0L53 52 M172 0V84 M205 0V95 M552 0V91 M583 0V95 M586 57L714 221"/>`,
  `<path fill="#FBEFD7" d="M0 0H714V638H0Z"/>
  <path fill="#E4C9A7" d="M0 237L714 404V638H0Z"/>
  <path fill="#DCC1A3" d="M604 0H714V430L610 400Z"/>
  <path fill="#AC8159" d="M580 351L714 380V432L580 404Z"/>
  <path fill="#CBAB89" d="M0 0H83V528L90 539V605L0 636Z"/>
  <path fill="#F8EDD9" d="M0 0H49V557L0 568Z"/>
  <path fill="#AF8766" d="M0 561L84 533L90 539V605L0 636Z"/>
  <path fill="#B18B66" d="M306 0H653V463L627 470L306 377Z"/>
  <path fill="#C49D75" d="M323 0H630V470L323 382Z"/>
  <path d="M84 256L306 316 M0 562L84 533L90 540V604L0 635 M84 0V533 M306 0V377L630 471L653 464V0 M323 0V382 M630 0V470 M653 364L714 380 M653 420L714 435"/>`,
  `<path fill="#F6E7D1" d="M0 0H714V756H0Z"/>
  <path fill="#B9A68F" d="M0 188H714V756H0Z"/>
  <path fill="#CDA173" d="M0 149H150V189H0Z"/>
  <path fill="#B08B68" d="M138 0H714V189H138Z"/>
  <path fill="#A18060" d="M176 0H666V183H176Z"/>
  <path d="M0 149H138 M0 189H176V0 M138 0V189 M176 183H666V0 M666 183L670 189H714"/>`,
  `<path fill="#FAEED9" d="M0 0H714V756H0Z"/>
  <path fill="#D7B995" d="M0 462H714V756H0Z"/>
  <path d="M0 462H714"/>`,
  `<path fill="#FBEFD8" d="M0 0H714V566H0Z"/>
  <path fill="#C5B094" d="M0 157H714V566H0Z"/>
  <path fill="#C79F77" d="M0 73H465V157H0Z"/>
  <path fill="#B18C6A" d="M450 0H714V157H450Z"/>
  <path d="M0 73H450 M0 157H714 M450 0V157 M479 0V157"/>`,
  `<path fill="#FBEFD9" d="M0 0H714V566H0Z"/>
  <path fill="#D0A982" d="M0 205H714V566H0Z"/>
  <path d="M0 205H714"/>
  <path fill="#FFEBBF" d="M-18 312Q35 195 126 192Q294 122 451 184Q653 119 735 204V595H-18Z"/>
  <path fill="#D8B886" d="M-10 421Q28 333 98 356L66 355Q105 374 171 398L103 396Q339 486 625 450Q673 429 729 461V587H0Z"/>
  <path fill="#F5DCA8" d="M-10 411Q80 398 136 429Q226 464 451 461Q672 438 725 487V579H0Z"/>
  <path d="M-12 411Q73 402 158 441 M14 367Q88 355 128 379 M581 428Q664 434 727 470 M525 530Q587 527 659 556"/>`
];
export function preview({rigs,clips}){
  function panel(i,name,x,y,h,cx,cy,zoom){
    const c=clips[name];
    const size=256*zoom;
    return `<g transform="translate(${x} ${y})">
<clipPath id="p${i}"><rect width="714" height="${h}"/></clipPath>
<g clip-path="url(#p${i})">
<g fill="none" stroke="#865D40" stroke-width="3.2">${rooms[i]}</g>
<g transform="translate(${n(cx-size/2)} ${n(cy-size/2)}) scale(${n(size/64)})">
${sprite(rigs[c.kind],c)}
</g></g>
<rect width="714" height="${h}" fill="none" stroke="#291B13" stroke-width="6"/>
</g>`;
  }
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1472 2028" width="1104" height="1521" stroke-linejoin="round" stroke-linecap="round">
<title>Akamugi</title>
<rect width="1472" height="2028" fill="#FFF"/>
${panel(0,'lounge',8,8,638,365,342,2.44)}
${panel(1,'run',750,8,638,364,315,2.58)}
${panel(2,'sit',8,672,756,354,384,3.1)}
${panel(3,'snack',750,672,756,357,380,3.12)}
${panel(4,'drowsy',8,1454,566,357,325,3.00)}
${panel(5,'sleep',750,1454,566,359,320,2.82)}
</svg>\n`;
}
