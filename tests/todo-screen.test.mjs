import test from 'node:test';
import {execFileSync} from 'node:child_process';
import {mkdtempSync,rmSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
test('frame to-do rendering, page bounds and touch hit regions',()=>{
 const root=new URL('../',import.meta.url).pathname,dir=mkdtempSync(join(tmpdir(),'todo-screen-'));
 try{execFileSync('g++',['-std=c++17','-Wall','-Wextra','-I'+root+'firmware/AlbumPhotoFrame',root+'tests/fixtures/check_todo.cpp','-o',join(dir,'check')]);execFileSync(join(dir,'check'));}finally{rmSync(dir,{recursive:true,force:true});}
});
test('GT911 coordinate decoding, held-finger suppression, releases and multi-touch',()=>{
 const root=new URL('../',import.meta.url).pathname,dir=mkdtempSync(join(tmpdir(),'todo-touch-'));
 try{execFileSync('g++',['-std=c++17','-Wall','-Wextra','-I'+root+'tests/touch-mocks','-I'+root+'firmware/AlbumPhotoFrame',root+'tests/fixtures/check_todo_touch.cpp','-o',join(dir,'check')]);execFileSync(join(dir,'check'));}finally{rmSync(dir,{recursive:true,force:true});}
});
