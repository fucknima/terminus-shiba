// Authoring space: 256 units. The native data is exported in 64-point coordinates.
// Group position is the location of its pivot in parent space (same as Lottie's p/a).
const G = (id, x, y, ax, ay, ...items) => ({id,x,y,ax,ay,items});
const P = (fill,d,stroke='',width=0) => ({fill,d,stroke,width});
const ink='482418', dark='2E1C1B', pale='FFE7BC', ivory='FFF5DE';
const edge=(color,path,w=2.8) => P(color,path,ink,w);
const line=(c,w,d)=>P('',d,c,w);
function oval(x,y,w,h){
  const a=w*.55228475,b=h*.55228475;
  return `M ${x-w} ${y} C ${x-w} ${y-b} ${x-a} ${y-h} ${x} ${y-h} C ${x+a} ${y-h} ${x+w} ${y-b} ${x+w} ${y} C ${x+w} ${y+b} ${x+a} ${y+h} ${x} ${y+h} C ${x-a} ${y+h} ${x-w} ${y+b} ${x-w} ${y} Z`;
}
const dot=(c,x,y,w,h=w)=>P(c,oval(x,y,w,h));

function pad(id,x,y) {
  return G(id,x,y,0,0,
    edge('C66823','M -15 -3 Q -9 -11 -12 -31 Q -15 -50 -4 -54 C 14 -63 22 -43 16 -23 Q 17 3 6 10 Q -12 20 -15 -3 Z'),
    P('EA9641','M -9 4 Q -1 -17 -6 -31 L 14 -30 L 8 -10 Z'),
    edge('FFE7BB','M -13 -29 Q -21 -52 -6 -57 Q 9 -63 16 -50 Q 24 -29 11 -24 Q -1 -16 -13 -29 Z',2.4),
    P('593325',oval(-9,-44,3.3,4.4)+oval(-2,-50,3.3,4.4)+oval(6,-50,3.3,4.4)+oval(13,-44,3.4,4.3)+'M -7 -30 C -12 -35 -4 -42 1 -42 C 5 -43 14 -35 10 -30 Q 8 -27 2 -29 Q -3 -27 -7 -30 Z'),
    P('BD7963',oval(-1,-39,3,1.65)+oval(-2.2,-51,1.7,1.2)+oval(6,-51,1.7,1.2)));
}

function ball(id,x,y) {
  return G(id,x,y,0,0,
    edge('CA3431',oval(0,0,14,14),2.3),
    P('F76A45','M -13 -2 C -10 -18 10 -15 11 -3 Q -2 8 -13 -2 Z'),
    P('FFE4AE','M -13 -1 C -4 6 4 -12 11 -7 L 13 -3 C 5 -6 -1 10 -13 3 Z'),
    dot('FFFBE9',-5,-7,2.8,1.7));
}
function bone() {
  return G('bone',11,29,0,0,
    edge('E89639','M -18 -5 L 15 -5 C 19 -17 32 -10 26 -1 C 34 7 20 15 15 6 L -15 6 C -19 16 -32 8 -26 0 C -34 -9 -20 -15 -18 -5 Z',2.1),
    line('FFD981',2.5,'M -23 -6 Q -20 -7 -19 -3 L 17 -3 L 20 -6'),
    P('AC5419',oval(-14,1,1.4,1.6)+oval(-8,1,1.3,1.3)+oval(6,1,1.3,1.3)+oval(13,1,1.3,1.3)));
}

export {G,P,dark,pale,ivory,edge,line,oval,dot,pad,ball,bone};
