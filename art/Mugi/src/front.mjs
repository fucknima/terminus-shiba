// Both front views use the same silhouettes. The facial origin is between the
// eyes. The head turns about a point 30 units below it, at the top of the ruff.
import {G,P,pale,edge,line,oval,pad,ball,bone} from './shapes.mjs';

// Only absolute pairs of x,y coordinates occur in these authoring paths.
function reflect(path,axis=0) {
  let i=0;
  return path.replace(/-?\d+(?:\.\d+)?/g, n=>i++%2?n:String(2*axis-Number(n)));
}
const both=half=>half+' '+reflect(half);
const ear='M -48 -12 C -53 -25 -52 -49 -45 -54 C -38 -59 -23 -46 -18 -34 L -27 -14 Z';
const outline='M -53 -4 Q -50 -20 -34 -32 C -23 -44 -14 -48 0 -47 C 18 -48 24 -42 36 -31 Q 50 -19 53 -4 L 55 0 L 53 0 Q 57 8 53 18 L 52 15 Q 48 29 36 34 L 37 31 Q 23 43 0 43 Q -22 43 -37 32 L -36 35 Q -49 28 -52 15 L -53 18 Q -56 9 -53 1 L -55 2 Z';
const cheek='M -51 7 Q -45 -2 -35 0 C -24 1 -22 15 -11 13 Q 0 8 11 13 C 24 14 26 -1 37 0 Q 47 0 51 7 Q 51 14 44 20 L 47 19 Q 34 37 12 39 Q 0 42 -13 39 Q -35 36 -46 19 L -42 21 Q -50 15 -51 7 Z';
const brow=both('M -27 -13 C -26 -17 -20 -19 -17 -15 Q -14 -11 -19 -12 Q -23 -14 -27 -13 Z');
const eye=both('M -26 -6 C -20 -8 -14 -8 -10 -2 C -14 0 -22 0 -26 -6 Z');
const nose='M -9 18 C -10 13 -6 12 0 12 C 7 12 10 14 9 18 C 8 23 4 26 0 26 Q -8 25 -9 18 Z';
// A shallow open smile, curving up toward the cheeks even at rest.
const grin='M -22 16 C -19 24 -14 29 0 29 C 13 29 19 24 22 16 Q 21 24 13 29 C 9 37 -9 37 -13 29 Q -21 23 -22 16 Z';
const seam='M -22 16 Q -18 29 -4 29 L 0 28 L 4 29 Q 19 28 22 16 M 0 24 L 0 28';

function frontEar(right){
  const f=d=>right?reflect(d):d, x=right?35:-35;
  return G(right?'earFar':'earNear',x,right?-26:-27,x,-27,
    edge('C66B2C',f(ear),2.8),
    P('F1A14B',f('M -48 -22 Q -52 -49 -43 -53 Q -35 -54 -24 -39 Q -39 -49 -44 -41 Z')),
    P('723C29',f('M -45 -17 Q -49 -35 -43 -46 Q -35 -47 -24 -33 L -36 -16 Z')),
    P('CC865A',f('M -46 -28 Q -46 -44 -42 -45 Q -33 -44 -28 -35 L -34 -38 L -33 -34 Q -38 -39 -42 -31 L -43 -34 Z')),
    P('FFD198',f('M -47 -33 Q -46 -45 -42 -48 L -37 -45 L -42 -45 L -41 -42 L -44 -43 Z')),
    P('48291F',f('M -42 -23 Q -41 -33 -36 -33 L -36 -30 L -32 -32 L -35 -24 Z')));
}

function frontEyes(){
  return [
    G('shut',0,-4,0,-4,
      line('392019',2.85,both('M -25 -5 Q -19 1 -10 -3')),
      line('C67B40',1.15,both('M -23 0 Q -19 3 -14 1'))),
    G('lids',0,-4,0,-4,
      P('B66431',both('M -28 -7 C -19 -10 -13 -9 -8 -1 Q -20 4 -28 -7 Z')),
      P('2D1F1D',eye),
      P('8E4C29',both('M -23 -6 Q -20 -3 -13 -3 Q -19 0 -23 -6 Z')),
      G('gaze',0,-4,0,-4,
        P('181619',both(oval(-17.8,-4.5,3.4,2.86))),
        P('FFF8DF',oval(-19.5,-5.6,1.33,1.13)+' '+oval(16.2,-5.55,1.21,1.1))),
      line('2F1B18',1.7,both('M -26 -6 Q -16 -10 -10 -2'))),
    G('brows',0,-14,0,-14,
      P('F4BB73',brow),
      P('FFE1A4',both('M -26 -14 Q -23 -18 -19 -15 Q -23 -16 -26 -14 Z')))];
}

function frontMuzzle(){
  return G('muzzle',0,17,0,17,
    P('EDBE81','M -26 14 Q -16 13 -9 9 Q 1 5 10 9 Q 18 14 26 14 Q 21 33 0 37 Q -20 34 -26 14 Z'),
    P('FFF5DD','M -25 12 C -15 18 -16 9 0 9 C 13 9 17 17 25 12 Q 23 28 0 34 Q -23 27 -25 12 Z'),
    P('FFFCF0',both('M -22 13 Q -17 16 -11 12 Q -15 16 -9 20 Q -15 19 -18 22 Z')),
    P('E79749','M -16 12 Q -9 5 -9 -4 L -4 -11 L 0 -9 L 5 -13 L 10 -4 Q 10 5 16 12 Q 0 6 -16 12 Z'),
    P('D17C38','M -7 -8 L -4 -5 L -3 -12 L 0 -8 L 4 -11 Q 3 -2 9 9 Q 4 7 -2 9 L -3 1 L -6 6 Z'),
    P('F6B762','M -12 11 Q -9 7 -8 1 L -7 4 L -5 0 L -5 8 L 4 8 Q -4 8 -12 11 Z'),
    G('mouth',0,28,0,28,
      P('291E1C',grin),
      P('644033','M -8 31 Q 0 32 8 31 Q 1 36 -8 31 Z'),
      line('34201C',1.91,seam)),
    G('jaw',0,28,0,28,
      P('44201D','M -14 26 Q 0 31 14 26 Q 11 42 0 42 Q -11 42 -14 26 Z'),
      P('9D453E','M -9 34 Q 0 31 9 34 Q 1 43 -9 34 Z'),
      G('tongue',0,31,0,31,
        P('ED7872','M -9 32 Q 0 29 9 32 C 10 52 -10 52 -9 32 Z','682924',1.35),
        P('FFADA1','M -7 38 Q 0 43 7 38 Q 1 50 -7 38 Z'),
        line('BF4B43',1.1,'M 0 32 L 0 38'))),
    P('C29463',both(oval(-15.3,16,.83,.83)+' '+oval(-12.6,19,.69,.69))),
    G('lick',0,29,0,29,
      P('FA9084','M -4 28 Q 6 26 6 17 C 7 9 15 11 15 18 Q 14 29 -4 28 Z','A74940',1.1)),
    G('nose',0,19,0,19,
      edge('2D2827',nose,1.65),
      P('5F5249','M -8 17 Q -7 13 0 13 Q 7 13 8 17 Q 1 15 -3 18 Z'),
      P('151518',both('M -8 18 Q -2 16 -2 23 Q -7 22 -8 18 Z')),
      line('C4B098',1.24,'M -5 15 Q -3 14 0 14.2')));
}

function frontHead(){
  return G('head',128,111,0,30,
    frontEar(false),frontEar(true),
    edge('CB6C2A',outline,3.1),
    P('AD531F',both('M -51 9 Q -53 -17 -31 -30 Q -43 -13 -38 2 L -46 13 Z')),
    P('E68C39','M -48 -5 Q -42 -21 -28 -31 L -29 -27 Q -19 -44 0 -44 Q 19 -43 30 -27 L 28 -32 Q 45 -18 49 -4 L 37 -9 Q 34 -4 31 -4 L 23 -11 L 10 -3 L 0 10 L -11 -4 L -26 -10 L -32 -4 Z'),
    P('F4A650','M -44 -12 Q -36 -26 -21 -34 Q -11 -44 7 -41 L -1 -38 L 3 -37 Q -13 -37 -16 -27 L -19 -29 L -25 -20 L -25 -23 Z M 16 -35 Q 29 -30 39 -14 L 31 -21 L 32 -16 Z'),
    P('CF752B','M -10 -26 L -6 -25 Q -1 -30 1 -37 L 3 -30 L 8 -33 L 6 -27 L 11 -26 Q 6 -19 8 -7 L 3 4 L -4 -2 Q -3 -18 -10 -26 Z'),
    P('C16A29','M -3 -24 Q 0 -21 0 -24 L 4 -28 L 1 -13 Z'),
    P('F3A553',both('M -50 3 Q -44 -10 -31 -8 L -22 1 L -26 1 Q -21 7 -12 5 L -6 18 L -39 24 Z')),
    P('F0BE79','M -52 5 Q -45 -5 -33 -2 Q -18 9 0 13 Q 19 8 33 -2 Q 46 -5 52 6 L 49 17 L 49 15 Q 39 36 16 40 Q 0 44 -18 39 Q -45 32 -52 5 Z'),
    P('FFE5B6',cheek),
    P('FFF3D4',both('M -47 9 Q -40 2 -32 5 Q -25 8 -18 15 L -14 28 Q -28 27 -39 17 L -33 19 Q -39 13 -45 13 L -41 12 Z')),
    P('FFF1D1','M -25 30 Q 0 42 24 30 Q 15 40 0 40 Q -18 39 -25 30 Z'),
    P('FFC979','M -49 -2 Q -45 -10 -34 -11 L -38 -8 L -33 -8 Q -41 -8 -49 -2 Z'),
    ...frontEyes(),frontMuzzle(),{...bone(),x:0,y:31},ball('carry',0,34));
}

// The tail is tucked beside the left hip and sweeps low across the ground.
const tail='M 88 166 C 61 158 46 178 45 196 Q 44 205 34 210 L 39 211 L 34 215 C 59 226 80 211 90 194 Z';
const torso='M 90 102 C 70 118 74 143 77 162 Q 58 175 58 200 C 58 216 71 221 88 219 Q 93 224 107 219 Q 129 225 150 219 Q 170 224 179 216 Q 191 208 183 183 L 178 162 Q 188 116 161 101 Q 125 84 90 102 Z';
const bib='M 87 105 Q 128 121 169 105 Q 177 128 163 143 L 164 138 Q 158 159 145 164 L 147 159 Q 137 171 126 173 L 127 170 Q 115 170 105 156 L 106 161 Q 88 144 90 135 L 87 141 Q 83 123 87 105 Z';
const foreleg='M -16 -12 Q -14 -30 1 -29 Q 17 -27 15 -4 C 14 20 10 36 10 57 Q 16 66 13 73 Q 6 79 -12 76 Q -21 74 -16 63 L -12 56 Q -12 33 -17 7 Z';
const toes='M -11 51 L -6 57 L -3 53 L 2 56 L 8 52 L 9 59 Q 14 67 12 72 Q 6 77 -11 74 Q -21 73 -11 58 Z';
function frontLeg(right) {
  const f=right?d=>reflect(d):d=>d;
  return G(right?'legRight':'legLeft',right?162:94,153,0,0,
    edge('C06A28',f(foreleg),2.7),
    P('E48E3B',f('M -14 -12 Q -13 -27 0 -27 Q 14 -24 13 -7 Q 5 26 6 54 L 2 63 L -9 59 Q -10 23 -15 5 Z')),
    P('F4AB56',f('M -12 -15 Q -1 -22 4 -13 Q -5 9 -5 43 L -8 33 L -9 35 L -14 4 Z')),
    P('FFD589',f('M -12 -7 L -14 2 L -11 14 L -10 9 L -9 14 L -7 3 L -4 6 L -3 -12 Z')),
    P('F1B361',f('M -11 44 L -7 51 L -5 46 L 3 53 L 6 46 L 10 62 L -12 63 Z')),
    P('FFDFAB',f(toes)),
    P('FFF3D9',f('M -14 66 Q -10 58 0 60 L 0 58 Q 9 60 12 68 Q 1 64 -13 70 Z')),
    line('AB6B3E',1.4,f('M -8 64 Q -11 69 -9 73 M -1 65 L -1 74 M 5 65 Q 8 69 7 73')),
    P('563827',f('M -13 73 Q -12 67 -9 74 Z M -6 74 Q -4 67 -2 75 Z M 2 75 Q 4 67 6 74 Z M 9 73 Q 9 69 12 72 Z')));
}
function restingTail(){
  return G('tail',80,185,80,185,
    edge('B45C22',tail,2.7),
    P('EA8E37','M 46 202 Q 53 162 80 168 Q 65 182 60 198 L 58 194 Q 55 203 46 202 Z'),
    P('FFBD66','M 51 189 Q 57 171 78 169 L 68 173 L 72 174 Q 60 177 51 189 Z'),
    P('FFE3A9','M 40 210 Q 47 206 50 196 L 51 201 L 57 194 L 56 202 L 61 200 Q 59 214 37 214 L 44 211 Z'));
}

export function sit(){
  return [
    restingTail(),
    edge('B96222',torso,3),
    P('DE8534','M 62 201 Q 58 180 81 162 L 105 166 L 93 197 Q 69 187 62 201 Z M 169 162 Q 181 179 184 199 Q 181 209 168 206 Z'),
    P('F6B157','M 63 189 Q 71 168 84 165 L 81 179 Q 74 178 63 189 Z'),
    P('F3AE5D','M 85 129 Q 132 95 175 135 L 154 207 Q 131 229 94 209 Z'),
    P('FFDBA1','M 93 156 L 164 152 L 157 210 Q 143 222 115 218 L 95 209 Z'),
    P('FFEDC6','M 104 171 Q 126 182 152 170 L 151 201 L 149 198 L 142 213 L 140 209 L 132 216 Q 114 212 104 197 Z'),
    // Back paws are on a higher ground line than the front toes.
    edge('F1B776','M 70 207 C 75 197 89 204 99 201 C 116 198 119 217 105 218 Q 94 220 77 219 Q 65 218 70 207 Z M 142 203 Q 154 199 169 203 C 178 205 182 216 170 218 Q 160 220 145 218 Q 134 216 142 203 Z',2.15),
    P(pale,'M 70 214 Q 75 206 83 208 Q 108 201 111 211 Q 111 218 78 217 Q 70 217 70 214 Z M 141 210 Q 152 202 173 210 L 174 213 Q 152 220 142 215 Z'),
    line('90542A',1.55,'M 76 211 L 75 216 M 88 211 L 88 216 M 99 210 L 99 216 M 107 210 L 109 216 M 146 210 L 145 216 M 154 210 L 155 217 M 164 210 L 165 217 M 172 212 L 172 216'),
    frontLeg(true),frontLeg(false),
    G('chest',128,151,128,151,
      P('BD6425','M 85 82 Q 74 105 79 124 L 76 121 Q 80 151 100 161 L 97 154 Q 106 169 121 174 L 120 170 L 127 178 Q 149 173 159 152 L 157 160 Q 174 148 179 122 L 176 124 Q 182 97 167 79 Z'),
      P('F1A34B','M 84 92 L 172 91 Q 183 125 163 147 L 166 141 Q 154 169 127 175 L 128 172 Q 105 169 91 143 L 93 150 Q 75 124 84 92 Z'),
      P('F8CB87','M 82 96 Q 122 125 173 96 L 173 123 L 171 120 Q 168 145 151 160 L 153 155 Q 143 172 127 175 L 126 172 Q 111 169 101 154 L 102 159 Q 80 138 82 96 Z'),
      P('FFE7BB',bib),
      P('FFF5DA','M 93 121 Q 125 134 163 121 Q 157 144 144 152 L 145 147 Q 138 162 125 164 L 128 161 L 114 155 L 117 159 Q 103 148 102 136 L 100 142 Z'),
      P('FFFDF0','M 108 134 L 121 139 L 121 137 Q 137 140 148 133 Q 143 145 130 151 L 130 148 L 126 151 Z')),
    frontHead(),pad('liftL',93,165),pad('liftR',163,165)];
}

// One brush per named part in the small 13-shape portrait. The animation exporter
// rotates all face pivots about the same neck point without extra container layers.
export function portrait(){
  const at=(id,x,y,ink)=>G(id,x,y,x,y,ink);
  const face=(id,x,y,ink)=>G(id,128+x,81+y,x,y,ink);
  // Reverse-wound highlights reveal the paint beneath, keeping each feature
  // in one compound path. The eyes can then blink without detached glints.
  const shine=reflect(oval(19,-5,1.29,1.1))+' '+oval(16.65,-5,1.17,1.02);
  const gleam=reflect(oval(2.6,15.6,3,1.62));
  return G('art',128,128,128,128,
    at('shadow',128,224,P('49261C',oval(128,224,83,9))),
    at('tail',80,185,edge('CF792F',tail,3)),
    at('body',128,217,edge('DD8132',torso,3)),
    G('pawNear',94,153,0,0,edge('E3913E',foreleg,2.8)),
    G('pawFar',162,153,0,0,edge('E3913E',reflect(foreleg),2.8)),
    at('cream',128,173,P('FFE8BE',bib+' M 108 165 Q 128 186 148 165 L 150 202 L 146 201 L 142 213 Q 127 221 113 213 L 111 199 L 106 203 Z '+
      'M 84 207 Q 94 213 102 207 L 106 224 L 98 228 L 98 223 L 96 228 L 88 228 L 87 222 L 86 228 L 78 225 Z M 154 207 Q 162 213 172 207 L 178 225 L 170 228 L 170 222 L 168 228 L 160 228 L 158 223 L 158 228 L 150 224 Z')),
    face('earNear',-35,-27,edge('AA582C',ear,3.1)),
    face('earFar',35,-27,edge('AA582C',reflect(ear),3.1)),
    face('head',0,30,edge('E68B39',outline,3.2)),
    face('cheeks',0,30,P('FFEDC8',cheek+' '+brow)),
    face('eyes',0,-4,P('2B1B19',eye+' '+shine)),
    face('nose',0,19,edge('272225',nose+' '+gleam,1.5)),
    face('mouth',0,28,P('321E19',grin+' M 0 24 L 0 29','321E19',1.95)));
}
