// Clip lengths in 30 fps authoring frames, then the representative still (0…1).
export const films={
  lounge:{lounge:[360,.06],listen:[114,.47],relax:[135,.44],drowsy:[165,.62],
    sleep:[210,.52],yawn:[126,.46],butterfly:[210,.46],cuddle:[180,.54]},
  sit:{sit:[240,.04],tilt:[108,.43],wave:[111,.40],beg:[114,.46],smile:[126,.39],
    pet:[144,.54],scratch:[111,.43],snack:[153,.40],lick:[84,.46]},
  stand:{stand:[225,.42],walk:[27,.16],trot:[18,.42],bow:[105,.49],sniff:[135,.49],
    jump:[45,.50],fetch:[144,.47]},
  belly:{belly:[135,.37]},
  portrait:{portrait:[240,.03]},
  effects:{hearts:[36,.5],stars:[36,.5],notes:[42,.5]}
};
const tau=2*Math.PI, sin=t=>Math.sin(t*tau), cos=t=>Math.cos(t*tau);
const clamp=u=>Math.min(1,Math.max(0,u));
const ease=t=>clamp(t)**2*(3-2*clamp(t));
const ramp=(u,a,b)=>ease((u-a)/(b-a));
const beat=(u,a,b,c,d)=>ramp(u,a,b)-ramp(u,c,d);
const bell=(u,a,b,c)=>beat(u,a,b,b,c);
const fract=x=>x-Math.floor(x);

function effects(name,t,put) {
  const type={hearts:'rose',stars:'star',notes:'note'}[name];
  for(let i=0;i<3;i++){
    const a=clamp((fract(t)-.082*i)/.81);
    const size=(i===1?2:2.85)*Math.min(1,ramp(a,0,.18)*1.17)*(1+.09*sin(2*a));
    const alpha=beat(a,0,.11,.6,1);
    put(type+i,128+(i-1)*(21+52*a)+sin(a)*9,151-(95-i*25)*a-22*i,
        (i-1)*(14+8*sin(a)),Math.max(.01,size),Math.max(.01,size),alpha);
  }
}

// Solve a two-bone chain in local y-down coordinates. The paw counter-rotates so
// the entire sole stays on the ground during stance. Hind knees face forward.
function legs(put,name,u,dy,crouch,jump) {
  const walking=name==='walk'||name==='trot', trot=name==='trot';
  const reach=trot?21:18,stance=trot?.46:.61;
  for(const [id,hind,far,offset,at,sole] of [
    ['hind',true,false,0,63,55], ['hindFar',true,true,.5,83,96],
    ['fore',false,false,trot?.5:.74,161,160],['foreFar',false,true,trot?0:.24,183,198]
  ]){
    const a=fract(u+offset),p=clamp((a-stance)/(1-stance));
    const contact=a<stance;
    let dx=0,lift=0,roll=0;
    if(walking){
      // Linear contact travel. One unbroken forward swing follows the planted phase.
      dx=reach*(contact?1-2*a/stance:2*ease(p)-1);
      lift=(trot?19:13)*Math.sin(Math.PI*p)**1.5;
      roll=(hind?20:27)*sin(p)*Math.sin(Math.PI*p);
    }
    let rootY=(far?131:133)+dy, rootX=at;
    let footX=sole+dx,footY=(far?203:208)-lift;
    if(crouch){
      rootX-=(hind?1:9)*crouch;rootY+=(hind?-2:26)*crouch;
      footX+=(hind?-4:20)*crouch;
    }
    if(jump){
      footY-=(hind?6:17)*jump;footX+=(hind?-20:14)*jump;roll+=(hind?22:37)*jump;
    }
    const x=footX-rootX,y=footY-rootY;
    const distance=Math.min(78.95,Math.max(1.05,Math.hypot(x,y)));
    const base=Math.atan2(-x,y);
    const elbow=Math.acos((40*40+distance*distance-39*39)/(80*distance));
    const top=base+(hind?-1:1)*elbow;
    const lower=Math.atan2(-(x+40*Math.sin(top)),y-40*Math.cos(top));
    const degrees=180/Math.PI;
    put(id,rootX,rootY,top*degrees);
    put(id+'Shin',0,40,(lower-top)*degrees);
    put(id+'Foot',0,39,roll-lower*degrees);
  }
}

export function pose(kind,name,u,defaults) {
  // Outputs absolute position, rotation in degrees, scale and opacity for each joint.
  const state={};
  function put(id,x,y,r=0,sx=1,sy=1,a=1) {
    if(!defaults[id])throw Error('Unknown joint '+id);
    state[id]=[x,y,r,sx,sy,a];
  }
  function change(id,x=0,y=0,r=0,sx=1,sy=1,a=1){
    const [px,py]=defaults[id];put(id,px+x,py+y,r,sx,sy,a);
  }
  function hide(...names){for(const id of names)change(id,0,0,0,1,1,0);}
  if(kind==='effects'){
    Object.keys(defaults).filter(k=>k!=='art').forEach(k=>hide(k));
    effects(name,u,put);return {...defaults,...state};
  }
  change('art',0,0,0,.95,.95);
  if(kind==='portrait'){
    const breathing=.5-.5*cos(3*u);
    const first=bell(u,.12,.171,.225),second=bell(u,.191,.24,.293);
    const blink=beat(u,.136,.147,.154,.168)+beat(u,.69,.702,.709,.724)+beat(u,.732,.74,.744,.758);
    const look=beat(u,.18,.27,.35,.465)-.62*beat(u,.54,.62,.72,.817);
    const tilt=6*look-.8*breathing,rad=tilt*Math.PI/180;
    const lift=-1.6*breathing-2.3*look;
    // The 13 pieces are siblings in Core Animation. Rotate every face pivot
    // about the neck before adding the local movement of that part.
    function face(id,x=0,y=0,r=0,sx=1,sy=1){
      const [px,py]=defaults[id],dx=px-128+x,dy=py-111+y;
      put(id,128+2*look+dx*Math.cos(rad)-dy*Math.sin(rad),
             111+lift+dy*Math.cos(rad)+dx*Math.sin(rad),tilt+r,sx,sy);
    }
    change('shadow',0,0,0,1,1,.15);
    change('tail',0,0,(3+9*beat(u,.24,.34,.47,.63))*sin(6*u));
    change('body',0,0,0,1+.009*breathing,1+.018*breathing);
    change('cream',0,-.64*breathing,0,1+.007*breathing,1+.012*breathing);
    face('earNear',0,0,-14*first+7*second);
    face('earFar',0,0,11*second);
    face('head');face('cheeks');
    face('eyes',.85*look,0,0,1,1-.91*blink);
    face('nose',.58*look,-.35*breathing,0,1+.09*bell(u,.49,.51,.54),1);
    face('mouth',.36*look,0,0,1+.09*beat(u,.3,.41,.5,.6),1);
    return {...defaults,...state};
  }
  const moving=name==='trot'||name==='walk';
  const rest=kind==='lounge',sitting=kind==='sit',asleep=name==='sleep';
  const looking=name==='listen'||name==='tilt';
  const p=beat(u,.08,.31,.67,.95),happy=beat(u,.05,.22,.74,.94);
  const time=films[kind][name][0]*u/30;
  const n=asleep?2:Math.max(1,Math.round(films[kind][name][0]/102));
  const breath=moving?0:.52-.5*cos(n*u)+.075*sin(2*n*u);
  let hx=0, hy=-1.75*breath,angle=-.8*breath,tail=0,wag=0,bob=0;
  let gx=0,gy=0,ears=0,earL=0,earR=0,smile=0,closed=0,lick=0;
  let tilt=0,attend=0,dream=0,nose=0,shrug=0;
  let jump=0,crouch=0,shadow=.16;
  hide('bone','carry','lick');
  // The hero pose glances before it lifts its chin. A double blink follows the second sound.
  if(name==='lounge'||name==='sit'||name==='stand') {
    const longer=name==='lounge';
    const glance=beat(u,.135,.157,.304,.342)-.72*beat(u,.628,.646,.764,.80);
    const cue=beat(u,.16,.245,.30,.417);
    const turn=beat(u,.654,.712,.753,.866);
    tilt=6*cue-4*turn;attend=cue+.43*turn;
    earL=-14*bell(u,.093,.115,.15)+6*bell(u,.15,.165,.205)-10*bell(u,.62,.64,.68);
    earR=12*bell(u,.128,.154,.204)-9*bell(u,.603,.62,.65);
    gx=1.15*glance;gy=-.6*cue;
    wag=longer?beat(u,.22,.26,.38,.48):.3+.7*cue;
    smile=sitting?0:.83*beat(u,.37,.435,.526,.577);
    if(sitting){
      // Smile with a soft squint, lips slightly apart, tongue tucked away.
      const squint=beat(u,.339,.426,.487,.572);
      closed=.33*squint;hy+=1.6*squint;ears=6*squint;
      nose=bell(u,.77,.787,.81)+.7*bell(u,.81,.83,.86);
    }
    lick=longer?bell(u,.81,.842,.863):0;
  }
  if(looking) {
    const first=beat(u,.08,.3,.43,.665),second=beat(u,.54,.685,.80,.966);
    tilt=(name==='listen'?-1:1)*(14*first-8*second);
    gx=1.4*beat(u,.022,.06,.42,.5)-1.2*beat(u,.505,.55,.76,.87);
    gy=-.75*happy;earL=-20*bell(u,.025,.095,.216)+9*second;
    earR=19*bell(u,.13,.184,.287)+6*first;attend=p;wag=happy;
  }
  if(name==='relax'||name==='pet'||name==='smile'){
    closed=happy;ears=happy*29;angle+=happy*(name==='pet'?7*sin(u*2)-4:4);
    smile=happy*(name==='relax'?.47:1);wag=happy;hy+=3*happy;
    earR=7*bell(u,.72,.76,.82);
  }
  if(name==='drowsy'||asleep||name==='yawn') {
    if(asleep){
      dream=1;closed=1;ears=22;tilt=5;hy+=breath*1.5;
      earL=-13*bell(u,.55,.581,.615);nose=bell(u,.61,.63,.65);wag=.12;
    }else if(name==='drowsy'){
      dream=.3*bell(u,.1,.28,.36)+.88*beat(u,.38,.62,.76,.92);
      closed=.88*beat(u,.04,.19,.23,.36)+beat(u,.36,.56,.77,.88);
      ears=15*closed;angle+=dream*6;
    }else{
      closed=beat(u,.09,.28,.69,.85);ears=19*closed;
      const yaw=beat(u,.15,.36,.55,.784);
      smile=1.45*yaw;hy-=11*yaw;angle-=5*yaw;shrug=yaw;
      lick=bell(u,.78,.817,.87);
    }
  }
  if(name==='lick'){
    lick=bell(u,.21,.34,.51)+bell(u,.53,.62,.75);closed=.8*lick;
    hx=1.9*lick;tilt=-6*p;wag=happy;earR=10*bell(u,.064,.108,.16);
  }
  if(name==='butterfly'){
    const landing=beat(u,.045,.36,.60,.94);
    tilt=7*landing;gx=.98*landing;gy=-.6*landing;
    earL=-12*bell(u,.25,.3,.35);earR=10*bell(u,.53,.58,.61);
    nose=bell(u,.58,.61,.64);wag=.65*landing;
    const px=227-46*landing+6*sin(3*u);
    const py=44+53*landing+5*sin(5*u);
    change('butterfly',px-183,py-92,-11*cos(3*u),.92,.92,beat(u,.01,.12,.86,.99));
    change('wingL',0,0,0,.57+.41*cos(18*u));
    change('wingR',0,0,0,-.57-.41*cos(18*u));
  }else if(rest)hide('butterfly');
  if(name==='cuddle'){
    const slide=beat(u,.095,.39,.67,.955);attend=.45*happy;wag=happy;
    put('toy',219-39*slide,196-7*slide,-74*slide,1.12,1.12,happy);
    tilt=8*slide;gy=.45*slide;hy+=8*slide;smile=.5*slide;
  }else if(rest)hide('toy');

  if(sitting||kind==='belly'){
    if(sitting)hide('liftL','liftR');
    if(name==='wave'||name==='beg'||name==='scratch'){
      const both=name==='beg', scratch=name==='scratch';
      const raise=beat(u,.045,.215,.75,.96);
      const fold=ramp(raise,0,.47),advance=ramp(raise,.33,1);
      const padIn=ramp(raise,.286,.407),grounded=1-ramp(raise,.407,.49);
      const w=(both?.5:1)*sin(u*(scratch?6:3))*p;
      // The weight shifts before the paw comes off the ground.
      const shift=both?0:4.6*beat(u,.01,.145,.83,.989);
      change('chest',shift,-1.35*breath+2*raise,raise*2,1,1+.03*breath);
      // Fold the elbow before the paw turns forward. The wrist stays at the
      // shoulder while the toe pads travel in a short arc beside the cheek.
      const bend=1-.79*fold;
      change('legLeft',shift-2*fold,8*fold,5*fold,1,bend,grounded);
      put('liftL',92+shift+(scratch?4:-4)*advance,194-35*advance+(scratch?8:2)*w,
        scratch?-6*advance+9*w:-13*advance+21*w,.86+.12*advance,.40+.60*advance,padIn);
      if(both){
        change('legRight',2*fold,8*fold,-5*fold,1,bend,grounded);
        put('liftR',164+4*advance,194-35*advance-2*w,13*advance-21*w,
            .86+.12*advance,.40+.60*advance,padIn);
      }
      tilt=(scratch?-15:both?-3:7)*raise;smile=.82*raise;hx=shift;wag=happy;
      hy-=both?6*raise:2*raise;
      if(scratch){closed=happy;hx-=7*raise;ears=16*raise;earL+=10*w;}
    }
    if(name==='snack'){
      const chew=beat(u,.26,.32,.69,.74)*sin(5*u);
      change('bone',0,chew,-5+4*chew,1,1,beat(u,.145,.235,.713,.8));
      hy+=4*chew;angle+=6*p;closed=beat(u,.308,.35,.66,.74);
      lick=bell(u,.76,.815,.85);wag=happy;ears=9*closed;
    }
    if(kind==='belly'){
      closed=.84+.16*cos(2*u);smile=.91;
      const w=sin(3*u);change('kickL',0,5*w,-36+16*w,.81,.88);
      change('kickR',0,-3*w,16-14*w,.84,.82);
      change('liftL',0,-4*w,-9+15*w,.8,.9);change('liftR',2,6*w,9-10*w,.8,.84);
      wag=1;angle=26+5*sin(2*u);ears=20;hx=-13;
    }
  }

  if(kind==='stand'){
    const fast=name==='trot';
    if(moving){
      bob=(fast?3:1.75)*cos(2*u+.08);hy+=bob*1.12;
      hx+=1.5*sin(2*u);angle+=2.4*sin(2*u-.08);smile=fast?1:.45;
      tail=8*sin(u)+3*cos(2*u);earR=5*sin(2*u-.19);earL=-4*sin(2*u-.13);
    }
    if(name==='bow'||name==='sniff') {
      crouch=p*(name==='bow'?1:.57);nose=name==='sniff'?p*(.5+.5*cos(u*5)):0;
      hy+=48*crouch+nose*5;hx+=8*crouch;angle+=11*crouch;gy=.6*p;
      smile=name==='bow'?.92*p:0;wag=happy;earL=-9*p;
    }
    if(name==='jump'){
      const push=bell(u,0,.15,.31)+bell(u,.64,.82,1);
      jump=beat(u,.208,.44,.55,.812);
      crouch=push*.32;hy+=5*push-3*jump;
      const v=clamp((u-.223)/.553),alt=4*v*(1-v);
      change('dog',0,-15*alt,0,1+.03*push,1-.042*push);
      smile=happy;ears=13*jump;wag=happy;angle=-5*jump;closed=.92*jump;
      shadow*=1-.55*jump;
    }
    if(name==='fetch'){
      change('carry',0,1.5*sin(4*u),0,1,1,happy);
      tilt=-5*p+4*p*sin(2*u);hy+=5*p*cos(2*u);wag=happy;gx=.5*p;
    }
    legs(put,name,u,bob,crouch,jump);
    change('back',0,bob+6*crouch,9*crouch,1,1+.018*breath);
    change('chest',1.4*crouch,bob+25*crouch,5*crouch,1+.022*breath,1+.012*breath);
  }else{
    if(defaults.back) change('back',0,-breath,0,1+.008*breath,1+.047*breath);
    if(defaults.chest&&!state.chest)change('chest',0,-.48*breath,0,1+.022*breath,1+.027*breath+.057*shrug);
  }
  change('shadow',0,0,0,1,1,shadow);
  tail+=rest||kind==='belly'?(1.4+6*wag)*sin(4*u-.12):moving?0:(3+10*wag)*sin((name==='stand'?5:4)*u);
  change('tail',0,bob*.7,tail);
  // Blink duration is in seconds, independent of the clip length. Keep both endpoints identical.
  if(!moving&&!asleep){
    const times=name==='lounge'?[1.05,3.77,6.94,7.21,11.36]:films[kind][name][0]>=200?[1.52,4.37,6.84]:[.82];
    for(const at of times)if(at+.16<films[kind][name][0]/30)
      closed=Math.max(closed,beat(time,at-.083,at-.018,at+.022,at+.134));
  }
  const jaw=Math.min(1.45,Math.max(0,smile));
  change('head',hx+2.2*attend+6*dream,hy-6*attend+53*dream,angle+tilt+dream*5);
  change('earNear',0,0,earL-ears+breath*1.3);
  change('earFar',0,0,earR+ears*.88-breath*.72);
  change('lids',0,.8*closed,0,1,1-.975*closed,1-ramp(closed,.67,.97));
  change('shut',0,0,0,1,1,ramp(closed,.56,.92));
  change('gaze',gx,gy);
  change('brows',gx*.75,-1.8*attend+closed);
  change('muzzle',.48*gx,.45*gy-.65*nose,0,1+.026*nose,1);
  change('nose',.44*gx,-nose*.91-breath*.39,0,1+.065*nose+.025*breath,1-.074*nose);
  change('jaw',0,0,0,1,Math.max(.05,jaw),ramp(jaw,.06,.22));
  change('tongue',0,0,0,1,.65+.26*Math.min(1,jaw)+.10*sin(moving?2*u:4*u));
  if(sitting)change('mouth',0,0,0,1+.065*beat(u,.35,.44,.54,.64),1);
  change('lick',0,0,0,1,Math.max(.035,lick),ramp(lick,.04,.27));
  return {...defaults,...state};
}
