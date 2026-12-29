import fs from 'node:fs';
import {fileURLToPath} from 'node:url';
import path from 'node:path';
import {library} from './src/model.mjs';
import {native} from './src/native.mjs';
import {lottie} from './src/lottie.mjs';
import {preview} from './src/preview.mjs';

const here=path.dirname(fileURLToPath(import.meta.url));
const write=(where,content)=>{
  const file=path.resolve(here,where);
  if(process.argv.includes('--check')){
    if(fs.readFileSync(file,'utf8')!==content)throw Error('Regenerate '+where);
    return;
  }
  fs.mkdirSync(path.dirname(file),{recursive:true});fs.writeFileSync(file,content);
};
const data=library();
const {rigs,clips}=data;
const split=process.argv.indexOf('--split');
if(split>=0){
  if(!process.argv[split+1])throw Error('Supply an output directory after --split');
  for(const c of Object.values(clips)){
    const single=lottie(rigs[c.kind],[c]);
    write(path.resolve(process.argv[split+1],c.name+'.json'),JSON.stringify(single)+'\n');
  }
}else{
  write('../../demo/app/MugiVector/MugiVectorData.h',native(data));
  write('Preview.svg',preview(data));
  for(const rig of Object.values(rigs)){
    const contents=lottie(rig,Object.values(clips).filter(clip=>clip.kind===rig.kind));
    write('Lottie/'+rig.kind+'.json',JSON.stringify(contents)+'\n');
  }
}
