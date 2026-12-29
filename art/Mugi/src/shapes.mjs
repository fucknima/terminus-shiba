// Draw with absolute Bézier coordinates on each pose's own artboard. At export,
// map both the ink and its pivots into the common 256-unit authoring space.
export const G=(id,x,y,ax,ay,...items)=>({id,x,y,ax,ay,items});
export const J=(id,x,y,...items)=>G(id,x,y,x,y,...items);
export const P=(fill,d,stroke='',width=0)=>({fill,d,stroke,width});
export const ink='522610',brown='84451D',gold='D89550',shade='BC7535',
  cream='FFF4DE',sand='EDD7BC',dark='411E10',pink='D78774';
export const O=(fill,path,w=4.1)=>P(fill,path,ink,w);
export const L=(color,width,path)=>P('',path,color,width);
export function oval(x,y,a,b=a){
  const u=a*.55228475,v=b*.55228475;
  return `M ${x-a} ${y} C ${x-a} ${y-v} ${x-u} ${y-b} ${x} ${y-b} C ${x+u} ${y-b} ${x+a} ${y-v} ${x+a} ${y} C ${x+a} ${y+v} ${x+u} ${y+b} ${x} ${y+b} C ${x-u} ${y+b} ${x-a} ${y+v} ${x-a} ${y} Z`;
}
export const dot=(color,...args)=>P(color,oval(...args));
const num=/-?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?/gi;
export function warp(node,x0,y0,x1,y1,k=1,angle=0,flip=false){
  const r=angle*Math.PI/180,c=k*Math.cos(r),s=k*Math.sin(r);
  const round=v=>+v.toFixed(5);
  function xy(x,y){
    const a=(x-x0)*(flip?-1:1),b=y-y0;
    return [round(x1+c*a-s*b),round(y1+s*a+c*b)];
  }
  function visit(n){
    if(n.id)return G(n.id,...xy(n.x,n.y),...xy(n.ax,n.ay),...n.items.map(visit));
    const coords=n.d.match(num).map(Number);
    const out=[];
    for(let i=0;i<coords.length;i+=2)out.push(...xy(coords[i],coords[i+1]));
    let i=0;
    return P(n.fill,n.d.replace(num,()=>out[i++]),n.stroke,round(n.width*k));
  }
  return visit(node);
}
export const board=(cx,cy,k,...items)=>warp(J('art',cx,cy,...items),cx,cy,128,128,k);
export const shadow=(x,y,w,h)=>J('shadow',x,y,dot('784729',x,y,w,h));

export function eye(side,x,y,d,lid,r=1){
  return J('eye'+side,x,y,
    J('open'+side,x,y,
      P('51250E',d,'733714',1.55*r),
      J('gaze'+side,x,y,dot('351A0F',x,y,8.4*r,8.9*r),
        dot('FFFAEC',x-2.9*r,y-4.1*r,2.35*r,2.05*r))),
    J('blink'+side,x,y,L(dark,3.6*r,lid)));
}
export const nosePath='M -20 -4 C -19 -15 -11 -16 1 -16 C 14 -16 21 -13 20 -3 C 19 8 8 17 0 17 C -9 17 -22 6 -20 -4 Z';
export function nose(x,y,k=1,angle=0){
  return warp(J('nose',0,0,
    P('48362A',nosePath,'2F170D',2.25),
    P('5F4936','M -17 -6 Q -16 -14 -2 -14 Q 10 -14 16 -10 Q 4 -11 -6 -5 Q -12 -7 -17 -6 Z'),
    P('27170F','M -17 -2 Q -11 -5 -7 6 Q -14 6 -17 -2 Z M 8 7 Q 9 -1 16 -1 Q 15 6 8 7 Z'),
    L('806450',1.4,'M -11 -11 Q -8 -12 -4 -12')),0,0,x,y,k,angle);
}
export function pad(id,x,y,k=1){
  return warp(J(id,0,0,
    O(gold,'M -30 0 C -23 -38 -43 -70 -19 -105 Q 21 -134 34 -77 Q 40 -18 22 13 Q -16 49 -30 0 Z',4),
    P(cream,'M -27 -68 Q 1 -45 30 -69 L 24 -33 Q 7 -50 -22 -35 Z'),
    O(cream,'M -30 -53 Q -43 -109 -7 -117 C 32 -128 47 -84 29 -58 C 23 -41 -15 -36 -30 -53 Z',3.6),
    P('754330',oval(-22,-85,6,8)+oval(-8,-99,6,9)+oval(9,-98,6,9)+oval(22,-86,6,8)+
      'M -15 -61 C -26 -69 -9 -84 0 -84 Q 11 -82 18 -67 Q 18 -57 7 -59 Q 1 -63 -7 -59 Z')),0,0,x,y,k);
}
export function ball(id,x,y,k=1){
  return warp(J(id,0,0,
    O('BE5B39',oval(0,0,28),3.2),
    P('E38552','M -25 -5 Q -19 -37 12 -23 Q 28 -13 25 3 Q 4 -16 -25 -5 Z'),
    L(cream,6,'M -24 4 Q -9 15 9 -1 Q 20 -10 24 -3'),
    dot('FFEDD1',-9,-15,5,3)),0,0,x,y,k);
}
