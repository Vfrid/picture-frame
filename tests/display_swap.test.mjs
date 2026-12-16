import test from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync,mkdtempSync,writeFileSync,rmSync} from 'node:fs';
import {execFileSync,spawnSync} from 'node:child_process';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
test('actual display update prepares only the back buffer, swaps once, and blocks reuse after timeout',t=>{
 if(spawnSync('g++',['--version']).error){t.skip('C++ compiler unavailable');return;}
 const code=readFileSync(new URL('../firmware/AlbumPhotoFrame/waveshare_lcd_port.cpp',import.meta.url),'utf8');
 const present=code.slice(code.indexOf('static bool present_buffer('),code.indexOf('static LCD *create_lcd_without_config'));
 const show=code.slice(code.indexOf('bool waveshare_lcd_show('));
 const dir=mkdtempSync(join(tmpdir(),'frame-swap-'));
 try{
  writeFileSync(join(dir,'test.cpp'),`#include <cstdint>
#include <cstddef>
#include <cstring>
#include <vector>
#include <cassert>
#include <cstdio>
#define EXAMPLE_LCD_WIDTH 800
#define pdTRUE 1
#define pdMS_TO_TICKS(x) (x)
static const size_t FRAME_PIXEL_COUNT=800*480;
static uint16_t *frame_buffers[2];static int visible_buffer=0;static bool sync_ok=true;
static int vsync_events=1,waits=0,yields=0,swaps=0;static bool allow_sync=true;
static std::vector<uint16_t> visible_snapshot;
struct SerialMock{void println(const char*){}}Serial;
int xSemaphoreTake(int,int wait){if(!wait)return 0;if(!allow_sync)return 0;waits++;return 1;}
void delay(int){yields++;}
struct LCDMock{
 bool switchFrameBufferTo(void *buffer){
  assert(buffer==frame_buffers[1-visible_buffer]);
  assert(memcmp(frame_buffers[visible_buffer],visible_snapshot.data(),FRAME_PIXEL_COUNT*2)==0);
  visible_snapshot.assign((uint16_t*)buffer,(uint16_t*)buffer+FRAME_PIXEL_COUNT);swaps++;return true;
 }
}driver;static LCDMock *frame_lcd=&driver;
${present}
${show}
int main(){
 std::vector<uint16_t> first(FRAME_PIXEL_COUNT,0),second(FRAME_PIXEL_COUNT,0),photo(FRAME_PIXEL_COUNT,0x1234);
 frame_buffers[0]=first.data();frame_buffers[1]=second.data();visible_snapshot=first;
 assert(waveshare_lcd_show(photo.data()));assert(visible_buffer==1);assert(swaps==1&&waits==2);assert(yields==60);
 assert(second==photo);for(auto p:first)assert(p==0);
 photo.assign(FRAME_PIXEL_COUNT,0x4321);assert(waveshare_lcd_show(photo.data()));assert(visible_buffer==0);assert(swaps==2&&waits==4);assert(first==photo);
 allow_sync=false;assert(!waveshare_lcd_show(photo.data()));assert(!sync_ok);const int before=swaps;assert(!waveshare_lcd_show(photo.data()));assert(swaps==before);
 puts("back-buffer isolation, single switch, sync fences and timeout passed");
}
`);
  execFileSync('g++',['-std=c++11',join(dir,'test.cpp'),'-o',join(dir,'test')]);
  assert.match(execFileSync(join(dir,'test'),{encoding:'utf8'}),/passed/);
 }finally{rmSync(dir,{recursive:true,force:true});}
});
