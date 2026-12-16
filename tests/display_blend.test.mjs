import test from 'node:test';
import assert from 'node:assert/strict';
import {execFileSync,spawnSync} from 'node:child_process';
import {mkdtempSync,rmSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {fileURLToPath} from 'node:url';
test('RGB565 fade preserves endpoints and interpolates channels without color carry',t=>{
 if(spawnSync('g++',['--version']).error){t.skip('C++ compiler unavailable');return;}
 const dir=mkdtempSync(join(tmpdir(),'frame-blend-'));
 try{
  const include=fileURLToPath(new URL('../firmware/AlbumPhotoFrame/',import.meta.url));
  const fixture=fileURLToPath(new URL('./fixtures/check_blend.cpp',import.meta.url));
  const out=join(dir,'check');
  execFileSync('g++',['-std=c++11','-I',include,fixture,'-o',out]);
  assert.match(execFileSync(out,{encoding:'utf8'}),/passed/);
 }finally{rmSync(dir,{recursive:true,force:true});}
});
