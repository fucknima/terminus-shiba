// 30 fps, duration in frames followed by the representative phase.
// The first six boards correspond to the six drawings in reading order.
export const films={
  lounge:{lounge:[300,0],listen:[108,.46],relax:[135,.44],yawn:[126,.46],
    butterfly:[210,.46],cuddle:[180,.52]},
  sit:{sit:[210,0],tilt:[108,.43],wave:[111,.4],beg:[114,.46],smile:[126,.39],
    pet:[144,.54],scratch:[111,.43],lick:[84,.46]},
  meal:{snack:[150,0]},
  sprawl:{drowsy:[195,0]},
  curl:{sleep:[240,0]},
  stand:{stand:[225,.42],walk:[16,.2],trot:[12,.42],run:[12,.35],bow:[105,.49],
    sniff:[135,.49],jump:[45,.50],fetch:[144,.47]},
  belly:{belly:[135,.37]},
  portrait:{portrait:[240,0]},
  effects:{hearts:[36,.5],stars:[36,.5],notes:[42,.5]}
};
// Keep the original native IDs even when related clips move to another board.
export const nativeOrder=('lounge listen relax drowsy sleep yawn butterfly cuddle '+
  'sit tilt wave beg smile pet scratch snack lick stand walk trot bow sniff jump '+
  'fetch belly portrait hearts stars notes run').split(' ');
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

// Travel clips share the standing rig. Each gait is keyed by the stand clip
// name; offsets are the phase of each paw's touchdown around the cycle.
// Distances are artboard units (256 = 64 pt): reach spans +reach..-reach during
// stance, advancing the body 2*reach (stride = reach/2 pt) per cycle. drop sinks
// hips and torso together so the knees stay bent and the IK keeps slack.
const gaits={
  walk:{reach:24,stance:.62,lift:12,drop:9,bob:1.6,pitch:1.2,pant:.45,cycles:2,phase:.18,
    roll:[12,15],tail:{base:0,amp:6,amp2:2,back:0},
    offsets:{hind:0,fore:.25,hindFar:.5,foreFar:.75}},
  trot:{reach:28,stance:.46,lift:16,drop:10,bob:3,pitch:2,pant:.85,cycles:2,phase:.23,
    roll:[16,20],tail:{base:2,amp:8,amp2:0,back:0},
    offsets:{hind:0,hindFar:.5,fore:.5,foreFar:0}},
  run:{reach:32,stance:.30,lift:22,drop:14,bob:4.2,pitch:3.5,pant:1,cycles:1,phase:.45,
    roll:[20,26],tail:{base:18,amp:7,amp2:4,back:2},
    offsets:{hind:0,hindFar:.12,foreFar:.42,fore:.56}}
};

// Solve a two-bone chain in local y-down coordinates. The paw counter-rotates so
// the entire sole stays on the ground during stance. Hind knees face forward.
function legs(put,name,u,dy,crouch,jump) {
  const g=gaits[name];
  for(const [id,hind,far,at,sole] of [
    ['hind',true,false,63,55], ['hindFar',true,true,83,96],
    ['fore',false,false,161,160],['foreFar',false,true,183,198]
  ]){
    let rootY=(far?131:133)+dy,rootX=at;
    let footX=sole,footY=(far?203:208),roll=0;
    if(g){
      const a=fract(u-g.offsets[id]),contact=a<g.stance;
      const p=contact?0:clamp((a-g.stance)/(1-g.stance));
      // Linear contact travel. One eased forward swing follows the planted phase.
      const dx=g.reach*(contact?1-2*a/g.stance:2*ease(p)-1);
      const lift=contact?0:g.lift*Math.sin(Math.PI*p)**1.4;
      footX+=dx;footY-=lift;
      if(!contact)roll=(hind?g.roll[0]:g.roll[1])*sin(p)*Math.sin(Math.PI*p);
    }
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
  const full=films[kind][name][0]/30,time=full*u;
  const inhale=.5-.5*cos(Math.max(1,Math.round(full/3.2))*u);
  const act=beat(u,.08,.31,.66,.95),play=beat(u,.045,.218,.745,.95);
  const glance=beat(u,.1,.14,.24,.32)-.66*beat(u,.59,.623,.734,.78);
  const listen=beat(u,.112,.19,.256,.39);
  const flickA=bell(u,.077,.101,.155),flickB=bell(u,.155,.203,.248);
  let closed=0,nod=0,lean=0,look=0,tilt=0,ear=0,earL=0,earR=0;
  let pant=0,sniff=0,wag=0,headFollow=null;
  const travel=name==='walk'||name==='trot'||name==='run';
  if(!travel){
    const blink=full>6?[1.36,3.8,4.07,6.12,8.9]:[.86,2.71];
    for(const t of blink)if(t+.16<full)
      closed=Math.max(closed,beat(time,t-.076,t-.02,t+.017,t+.12));
  }
  change('shadow',0,0,0,1,1,.18);
  if(kind==='portrait'){
    // Every feature follows the same neck transform while remaining a sibling
    // on the 13-shape rig. Ears rotate around their respective cartilage roots.
    const turn=4*listen-2*beat(u,.62,.7,.76,.85),r=turn*Math.PI/180;
    const [cx,cy]=defaults.head;
    function face(id,extra=0,x=0,y=0,sx=1,sy=1){
      const a=defaults[id][0]-cx+x,b=defaults[id][1]-cy+y;
      put(id,cx+a*Math.cos(r)-b*Math.sin(r),
        cy+a*Math.sin(r)+b*Math.cos(r)-1.4*inhale-3*listen,turn+extra,sx,sy);
    }
    change('tail',0,0,4*sin(4*u)*(1+listen));
    change('body',0,0,0,1+.006*inhale,1+.016*inhale);
    face('earNear',-7*flickA);face('earFar',6*flickB);
    face('head');face('cheeks');
    face('eyes',0,glance,0,1,1-.94*closed);
    face('nose',0,.45*glance,-.32*inhale,1+.05*listen);
    face('mouth',0,0,0,1+.04*listen);
    return {...defaults,...state};
  }
  if(kind==='curl'){
    // Keep the snout nestled against the forepaw during slow breaths.
    const dream=bell(u,.52,.58,.625);
    change('back',0,0,0,1+.011*inhale,1+.038*inhale);
    change('head',0,-.66*inhale,-.59*inhale);
    change('earNear',0,0,-9*dream);change('earFar',0,0,3.1*bell(u,.61,.64,.7));
    change('tail',0,-1.45*inhale,1.25*inhale+1.8*dream);
    change('nose',0,0,0,1+.05*dream,1-.04*dream);
    return {...defaults,...state};
  }

  if(kind==='sprawl'){
    const dream=bell(u,.75,.81,.86);
    closed=Math.max(closed,.33+.67*beat(u,.22,.47,.82,.99));
    change('back',0,0,0,1+.009*inhale,1+.044*inhale);
    change('chest',0,-.48*inhale,0,1+.013*inhale,1+.024*inhale);
    change('nearPaw',3*act,.62*act,1.15*act);
    change('hindFar',1.4*dream,0,-2*dream);
    earL=-6*dream;nod=.7*inhale;sniff=dream;
  }

  if(kind==='lounge'||kind==='sit'||kind==='stand'){
    const sitting=kind==='sit',rest=kind==='lounge';
    const still=name==='lounge'||name==='sit'||name==='stand';
    const settle=beat(u,.62,.7,.77,.9);
    if(defaults.carry)hide('carry');
    if(rest)hide('butterfly','toy');
    if(sitting)hide('liftL','liftR','lick');
    if(still){
      earL=-12*flickA+5*flickB-6*bell(u,.564,.61,.67);
      earR=10*flickB-7*bell(u,.57,.608,.66);
      look=glance;lean=listen-.8*settle;tilt=5*listen-3.5*settle;
      wag=listen+.66*settle;
      sniff=bell(u,.435,.46,.481)+.8*bell(u,.48,.5,.518);
      pant=sitting?0:.72*beat(u,.34,.41,.515,.606);
      nod=-3.3*listen;
    }
    if(name==='listen'||name==='tilt'){
      const a=beat(u,.085,.272,.43,.637),b=beat(u,.552,.721,.826,.972);
      look=beat(u,.03,.065,.42,.51)-beat(u,.515,.554,.78,.88);
      tilt=(sitting?13:-11)*a-(sitting?6:-8)*b;
      earL=-17*bell(u,.03,.108,.21)+5*b;earR=14*bell(u,.14,.21,.28);
      lean=2*look;wag=play;nod=-4*act;
    }
    if(['relax','smile','pet'].includes(name)){
      ear=22*play;tilt=(name==='pet'?8*sin(2*u)-3:4)*play;
      closed=Math.max(closed,play);nod=3*play;
      pant=(rest?.52:1)*play;wag=play;earR=9*bell(u,.71,.757,.84);
    }
    if(name==='yawn'){
      const wide=beat(u,.172,.34,.543,.777);
      closed=Math.max(closed,beat(u,.091,.27,.69,.88));ear=20*closed;
      tilt=-4*wide;nod=-7*wide;pant=1.54*wide;sniff=bell(u,.8,.82,.89);
    }
    if(name==='butterfly'){
      const land=beat(u,.046,.345,.62,.931);
      look=-.8*land;wag=.44*land;tilt=4*land;sniff=bell(u,.55,.62,.685);
      earL=-12*bell(u,.32,.36,.4);earR=10*bell(u,.592,.62,.66);
      change('butterfly',-61*(1-land)+2*sin(4*u),-60+74*land+2*sin(6*u),
        12*sin(2*u),1,1,beat(u,.01,.13,.855,.99));
      for(const id of ['wingL','wingR'])change(id,0,0,0,.58+.41*cos(18*u));
    }
    if(name==='cuddle'){
      const slide=beat(u,.067,.42,.69,.955);
      change('toy',45-76*slide,22*slide,-78*slide,1,1,play);
      tilt=6*slide;nod=6*slide;pant=.5*slide;wag=play;look=-.73*slide;
    }
    if(name==='lick'){
      const tongue=bell(u,.21,.35,.52)+bell(u,.54,.634,.76);
      change('lick',0,0,0,1,Math.max(.03,tongue),ramp(tongue,.08,.25));
      closed=Math.max(closed,.82*tongue);tilt=-5*act;wag=play;
    }
    if(['wave','beg','scratch'].includes(name)){
      const both=name==='beg',scratch=name==='scratch';
      const raise=beat(u,.045,.228,.725,.955),reach=ramp(raise,.285,.99);
      const sway=(both?.56:1)*sin(u*(scratch?6:3))*act;
      const fold=ramp(raise,0,.46),padIn=ramp(raise,.286,.454);
      const grounded=1-ramp(raise,.398,.49),shift=both?0:3*beat(u,.01,.142,.86,.989);
      change('chest',shift,-1.3*inhale,1.24*raise,1,1+.025*inhale);
      change('legLeft',shift,9*fold,4*fold,1,1-.79*fold,grounded);
      change('liftL',shift+(scratch?3:-5)*reach,31-35*reach+(scratch?6:2)*sway,
        (scratch?-5:-14)*reach+17*sway,.75+.2*reach,.42+.52*reach,padIn);
      if(both){
        change('legRight',0,9*fold,-4*fold,1,1-.79*fold,grounded);
        change('liftR',3*reach,29-31*reach-2*sway,12*reach-17*sway,
          .75+.2*reach,.42+.52*reach,padIn);
      }
      tilt=(scratch?-11:both?-2:6)*raise;wag=play;pant=.82*raise;lean=shift;
      if(scratch){closed=Math.max(play,closed);earL=12*sway;ear=14*raise;}
    }
    if(kind==='stand'){
      const g=gaits[name];
      const sink0=g?g.drop:0;
      const bob=g?g.bob*cos(g.cycles*(u-g.phase)):0;
      const sink=sink0+bob;
      let crouch=0,leap=0,backRot=0,chestRot=0;
      if(g){
        backRot=g.pitch*cos(g.cycles*(u-g.phase));
        chestRot=g.pitch*cos(g.cycles*(u-g.phase)-.08);
        tilt=g.pitch*.28*sin(g.cycles*(u-g.phase)-.12);
        pant=g.pant;
        earL=-g.pitch*.75*cos(g.cycles*(u-g.phase)-.16);
        earR=g.pitch*.9*cos(g.cycles*(u-g.phase)-.1);
      }
      if(name==='bow'||name==='sniff'){
        crouch=act*(name==='bow'?1:.61);sniff=name==='sniff'?act*(.5+.5*cos(5*u)):0;
        nod=46*crouch+sniff*4;lean=6*crouch;tilt=11*crouch;wag=play;
        pant=name==='bow'?.9*play:0;earL=-9*play;
      }
      if(name==='jump'){
        const push=bell(u,0,.15,.31)+bell(u,.64,.82,1);
        leap=beat(u,.208,.44,.55,.812);crouch=push*.31;
        nod=5*push-1.6*leap;tilt=-4*leap;wag=play;ear=12*leap;pant=play;
        const v=clamp((u-.223)/.553),alt=4*v*(1-v);
        change('dog',0,-10*alt,0,1+.023*push,1-.048*push);
        change('shadow',0,0,0,1-.25*alt,1,.18-.1*alt);
      }
      if(name==='fetch'){
        change('carry',0,.94*sin(4*u),0,1,1,play);
        tilt=-4*act+4*act*sin(2*u);nod=5*act*cos(2*u);wag=play;
      }
      legs(put,name,u,sink,crouch,leap);
      change('back',0,sink+5*crouch,backRot+8*crouch,1,1+.022*inhale);
      change('chest',1.4*crouch,sink+25*crouch,chestRot+4*crouch,1+.015*inhale,1+.012*inhale);
      change('tail',g?-g.tail.back:0,sink,g?
        g.tail.base+g.tail.amp*sin(g.cycles*(u-g.phase)-.12)+g.tail.amp2*sin(u):
        (3+10*wag)*sin(4*u));
      if(g){
        // The head rides the chest pivot plus a small stabilizing nod.
        const [cx,cy]=defaults.chest,[hx,hy]=defaults.head;
        const r=chestRot*Math.PI/180,ux=hx-cx,uy=hy-cy;
        headFollow=[cx+Math.cos(r)*ux-Math.sin(r)*uy,
          cy+sink+Math.sin(r)*ux+Math.cos(r)*uy,chestRot+tilt];
      }
    }else{
      change('back',0,-.43*inhale,0,1+.009*inhale,1+.016*inhale);
      if(!state.chest)change('chest',0,-.5*inhale,0,1+.014*inhale,1+.026*inhale);
      change('tail',0,0,(rest?3:2)*sin(3*u)+wag*8*sin(6*u));
    }
  }

  if(kind==='meal'){
    const lap=.5-.5*cos(6*u),pause=beat(u,.53,.615,.696,.81);
    const chew=lap*(1-pause);
    const bob=4*chew+17*pause;
    nod=-bob;lean=1.8*chew;tilt=2*chew+6*pause;
    earL=-12*flickA;earR=12*bell(u,.57,.62,.69);sniff=chew;
    change('tongue',0,3*chew,0,1,.85+.35*chew,1-pause);
    change('jaw',0,0,-2*chew,1,1-.16*chew-.5*pause);
    change('food',0,.42*chew,0,1,1-.21*chew);
    change('back',0,0,0,1+.008*inhale,1+.018*inhale);
    change('tail',0,-.72*inhale,4.2*sin(5*u));
  }
  if(kind==='belly'){
    const w=sin(3*u),turn=sin(2*u);
    change('kickL',-2*w,3*w,-21+16*w);change('kickR',1,-4*w,7-16*w);
    change('liftL',-5,4*w,1+10*w);change('liftR',-5,4-4*w,7-9*w);
    change('back',0,0,2*turn,1,1+.036*inhale);
    change('tail',0,0,9*sin(4*u));
    ear=15;tilt=4*turn;closed=Math.max(.87+.13*cos(u),closed);pant=.9;
  }
  if(defaults.head){
    if(headFollow)put('head',headFollow[0],headFollow[1],headFollow[2]);
    else change('head',lean,nod-1.26*inhale,tilt-.46*inhale);
    change('earNear',0,0,earL-ear);
    change('earFar',0,0,earR+.85*ear);
  }
  if(defaults.brows)change('brows',.58*look,closed-.72*sniff);
  if(defaults.muzzle)change('muzzle',.47*look,-.5*sniff,0,1+.014*sniff,1);
  if(defaults.nose)change('nose',.42*look,-.63*sniff,0,1+.056*sniff,1-.07*sniff);
  if(defaults.jaw&&!state.jaw){
    const a=ramp(pant,.035,.19);
    change('jaw',0,0,0,1,Math.max(.035,pant),a);
    change('tongue',.42*sin(4*u),.51*sin(3*u),1.5*sin(3*u),1,1+.08*sin(4*u),a);
  }
  for(const side of ['L','R'])if(defaults['eye'+side]){
    change('gaze'+side,.92*look,-.31*sniff);
    change('open'+side,0,.3*closed,0,1,1-.965*closed,1-ramp(closed,.72,.95));
    change('blink'+side,0,0,0,1,1,ramp(closed,.64,.92));
  }
  return {...defaults,...state};
}
