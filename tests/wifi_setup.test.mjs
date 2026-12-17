import test from 'node:test';
import assert from 'node:assert/strict';
import {execFileSync,spawnSync} from 'node:child_process';
import {mkdtempSync,rmSync,readFileSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {fileURLToPath} from 'node:url';
test('phone Wi-Fi setup: credential migration, validation, recovery, reset gesture and screen bounds',t=>{
 if(spawnSync('g++',['--version']).error){t.skip('C++ compiler unavailable');return;}
 const dir=mkdtempSync(join(tmpdir(),'frame-wifi-'));
 try{
  const include=fileURLToPath(new URL('../firmware/AlbumPhotoFrame/',import.meta.url));
  const mocks=fileURLToPath(new URL('./wifi-mocks/',import.meta.url));
  const fixture=fileURLToPath(new URL('./fixtures/check_wifi_setup.cpp',import.meta.url));
  const out=join(dir,'check');execFileSync('g++',['-std=c++17','-I',mocks,'-I',include,fixture,'-o',out]);
  for(const scenario of ['migration','saved-wins','new-network','bad-password','double-reset','outage','phone-not-interrupted','no-config','screen','timer-wrap'])assert.match(execFileSync(out,[scenario],{encoding:'utf8'}),/passed/);
 }finally{rmSync(dir,{recursive:true,force:true});}
});
test('Wi-Fi portal does not gate photos on legacy config and display settings remain preserved',()=>{
 const main=readFileSync(new URL('../firmware/AlbumPhotoFrame/AlbumPhotoFrame.ino',import.meta.url),'utf8');
 assert.match(main,/frame_wifi_begin/);assert.match(main,/frame_wifi_process/);assert.ok(!main.includes('strcmp(WIFI_SSID, "YOUR_WIFI_NAME")'));
 const h=readFileSync(new URL('../firmware/AlbumPhotoFrame/waveshare_lcd_port.h',import.meta.url),'utf8');assert.match(h,/TIMING_FREQ_HZ\s+\(12 \*/);
 const cpp=readFileSync(new URL('../firmware/AlbumPhotoFrame/waveshare_lcd_port.cpp',import.meta.url),'utf8');assert.match(cpp,/return present_buffer\(next\)/);
});
