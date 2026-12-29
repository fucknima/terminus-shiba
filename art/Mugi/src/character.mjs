// Each posture has its own silhouette. Only the drawing and rigging primitives
// are shared across perspectives, including the mobile 13-piece portrait.
import {G,J,P,cream,ink} from './shapes.mjs';
import {lounge,portrait} from './front.mjs';
import {dash} from './dash.mjs';
import {sit} from './sit.mjs';
import {meal} from './meal.mjs';
import {sprawl,curl} from './rest.mjs';
import {standing,belly} from './stride.mjs';
export {G};

function effects(){
  const symbols=[
    ['rose','DD8770','M 0 10 C -25 -5 -8 -15 0 -6 C 7 -15 25 -5 0 10 Z'],
    ['star','F5C16E','M 0 -12 Q 1 -2 10 0 Q 1 2 0 12 Q -1 2 -10 0 Q -1 -2 0 -12 Z'],
    ['note','7CA494','M -6 3 L -6 -9 L 9 -12 L 9 3 C 9 9 0 9 1 3 Q 2 0 5 0 L 5 -6 L -2 -4 L -2 6 C -2 12 -12 12 -11 6 Q -11 3 -6 3 Z']
  ];
  return J('art',0,0,...symbols.flatMap(([name,fill,d])=>
    [0,1,2].map(i=>J(name+i,0,0,P(fill,d,name==='star'?ink:cream,1.1)))));
}
const rigs={lounge,dash,sit,meal,sprawl,curl,stand:standing,belly,portrait,effects};
export const rig=kind=>rigs[kind]();
