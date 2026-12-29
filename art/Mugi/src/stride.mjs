import {G,J,P,O,L,warp,shadow,gold,ink,cream,brown,sand,shade,pad} from './shapes.mjs';
import {eager,plume} from './dash.mjs';
import {frontHead} from './front.mjs';

// The two 40/39-unit bones end at a white sock. With the toe carried by its
// own joint, its sole can remain flat during stance and roll off on take-off.
function leg(id,x,y,far,hind){
  const coat=far?'C17C3B':gold,white=far?'F1D9BE':cream;
  return G(id,x,y,0,0,
    G(id+'Shin',0,40,0,0,
      P(white,'M -10 0 Q -1 -12 10 0 Q 8 23 8 39 L -8 40 Q -7 20 -10 0 Z'),
      L(ink,1.64,'M -10 0 Q -7 20 -8 39 M 10 0 Q 8 21 8 39'),
      P(coat,'M -9 1 Q 0 -9 9 1 Q 0 18 -9 1 Z'),
      G(id+'Foot',0,39,0,0,
        P(white,'M -8 -5 Q 0 -12 8 -5 Q 8 0 15 2 Q 22 5 18 10 Q 16 13 -5 12 Q -11 11 -7 -6 Z'),
        L(ink,1.68,'M -8 -3 Q -11 11 -5 12 Q 16 13 18 10 Q 22 5 15 2 Q 8 0 8 -3'),
        L(brown,1.02,'M 5 7 Q 8 8 8 12 M 12 6 Q 15 8 15 11'))),
    P(coat,hind?'M -20 0 C -20 -26 26 -22 21 12 Q 18 28 10 44 Q 1 51 -10 44 Q -20 23 -20 0 Z':
      'M -15 -11 C 0 -19 17 -13 13 11 L 10 43 Q 0 52 -10 43 Q -16 4 -15 -11 Z'),
    L(ink,1.66,hind?'M -16 -10 Q -21 -4 -20 8 Q -19 26 -10 44 M 21 11 Q 18 28 10 44':
      'M -14 -8 Q -16 9 -10 44 M 13 5 L 10 44'),
    P(white,hind?'M 13 6 Q 23 12 14 29 L 10 39 L 1 44 Q 14 30 13 6 Z':
      'M -12 3 Q -7 24 -1 28 L -2 24 Q 0 37 8 41 L 3 46 L -9 43 Z'));
}

export function standing(){
  return J('art',128,128,shadow(130,218,105,8),
    J('dog',128,220,
      leg('hindFar',83,131,true,true),leg('foreFar',183,131,true,false),
      J('back',129,129,
        O(gold,'M 44 133 C 42 93 66 81 104 85 Q 136 90 155 77 Q 183 65 199 94 Q 219 144 165 162 C 138 161 114 147 95 156 Q 55 167 44 133 Z',1.8),
        P(shade,'M 68 86 Q 83 81 122 87 L 150 82 Q 124 88 132 119 Q 118 92 98 96 L 101 93 Q 78 88 68 99 Z'),
        P(cream,'M 64 135 Q 90 123 106 144 L 104 138 Q 119 147 142 131 L 139 137 L 171 119 L 177 157 Q 154 165 127 153 Q 114 150 90 156 Z'),
        L('A5682A',1.3,'M 75 111 L 85 120 M 128 95 Q 139 104 138 115')),
      warp(plume(),993,399,65,91,.455,-10),
      leg('hind',63,133,false,true),leg('fore',161,133,false,false),
      J('chest',171,124,
        P(gold,'M 128 103 Q 138 70 173 68 Q 223 88 205 129 C 194 144 187 163 168 162 L 145 150 L 141 131 Z'),
        P(cream,'M 149 101 Q 182 119 205 92 Q 215 118 188 146 L 190 142 Q 184 156 168 162 Q 163 148 152 137 L 164 140 L 142 121 L 155 124 Z'),
        P(sand,'M 166 151 Q 182 149 193 134 Q 186 154 169 161 Z'),
        L(ink,1.7,'M 208 120 Q 201 140 191 142 M 189 146 Q 181 159 170 162 M 139 132 L 151 147')),
      warp(eager(),1178,513,182,101,.409,1)));
}

export function belly(){
  return J('art',128,128,shadow(131,194,101,11),
    J('dog',128,189,
      warp(plume(),993,399,64,138,.52,-51),
      J('back',106,184,
        O(gold,'M 39 148 C 44 86 135 83 177 123 Q 203 155 154 188 Q 74 213 39 163 Z',1.9),
        P(cream,'M 46 143 C 59 83 138 98 164 126 Q 162 173 102 173 L 105 169 Q 68 181 46 143 Z'),
        P(sand,'M 48 146 Q 106 192 164 147 Q 127 183 81 176 L 85 178 Z'),
        L('CA975D',1.35,'M 92 135 Q 97 139 102 134')),
      pad('kickL',68,130,.51),pad('kickR',91,153,.53),
      warp(frontHead(),398,608,153,156,.378,77),
      pad('liftL',116,148,.5),pad('liftR',145,171,.54)));
}
