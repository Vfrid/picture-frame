#include <cassert>
#include "frame_touch.h"
int main(){
 assert(frame_touch_begin());int x=0,y=0;
 Wire.x=123;Wire.y=234;Wire.status=0x81;
 assert(frame_touch_poll(x,y)&&x==123&&y==234);
 assert(!frame_touch_poll(x,y)); // held finger
 Wire.status=0x80;assert(!frame_touch_poll(x,y)); // release
 Wire.status=0x81;assert(frame_touch_poll(x,y));
 Wire.status=0x80;frame_touch_poll(x,y);
 Wire.status=0x82;assert(!frame_touch_poll(x,y)); // multi-touch rejected
 Wire.status=0x81;assert(!frame_touch_poll(x,y)); // no phantom press as fingers lift
 Wire.status=0x80;frame_touch_poll(x,y);
 Wire.status=0x81;Wire.x=900;assert(!frame_touch_poll(x,y));
 Wire.status=0;assert(!frame_touch_poll(x,y));
}
