import test from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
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

test('touch firmware does not link Arduino Wire or the new I2C driver',()=>{
 const text=readFileSync(new URL('../firmware/AlbumPhotoFrame/frame_touch.h',import.meta.url),'utf8');
 assert.match(text,/#include <driver\/i2c.h>/);
 assert.doesNotMatch(text,/#include [<"]Wire.h[>"]|#include [<"]driver\/i2c_master.h[>"]|Wire\./);
});

test('non-touch firmware never initializes touch or sends checkbox changes',()=>{
 const root=new URL('../firmware/AlbumPhotoFrame/',import.meta.url);
 const sketch=readFileSync(new URL('AlbumPhotoFrame.ino',root),'utf8');
 const runtime=readFileSync(new URL('frame_todo_runtime.h',root),'utf8');
 assert.doesNotMatch(sketch,/#include [<"]frame_touch.h[>"]|frame_touch_begin|frame_actions/);
 assert.doesNotMatch(runtime,/frame_touch_poll|device\/items|device\/select-list|frame_actions/);
 assert.match(runtime,/Check off tasks on the website/);
 assert.match(runtime,/frame_todo_auto_page/);
});
