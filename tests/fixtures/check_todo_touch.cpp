#include <cassert>
#include "frame_touch.h"
int main(){
 assert(frame_touch_begin());assert(frame_touch_begin());int x=0,y=0;
 mock_i2c.x=123;mock_i2c.y=234;mock_i2c.status=0x81;
 assert(frame_touch_poll(x,y)&&x==123&&y==234);
 assert(!frame_touch_poll(x,y)); // held finger
 mock_i2c.status=0x80;assert(!frame_touch_poll(x,y)); // release
 mock_i2c.status=0x81;assert(frame_touch_poll(x,y));
 mock_i2c.status=0x80;frame_touch_poll(x,y);
 mock_i2c.status=0x82;assert(!frame_touch_poll(x,y)); // multi-touch rejected
 mock_i2c.status=0x81;assert(!frame_touch_poll(x,y)); // no phantom press as fingers lift
 mock_i2c.status=0x80;frame_touch_poll(x,y);
 mock_i2c.status=0x81;mock_i2c.x=900;assert(!frame_touch_poll(x,y));
 mock_i2c.status=0;assert(!frame_touch_poll(x,y));
 // A controller held in reset is recovered without changing any other output.
 mock_i2c={};mock_i2c.needs_reset=true;
 const uint8_t before=mock_i2c.pins;
 assert(frame_touch_begin()&&mock_i2c.reset_done);
 assert((mock_i2c.pins&~2)==(before&~2));assert(mock_i2c.pins&2);
 assert(mock_i2c.output_writes==3);
 // Missing expander: do not guess or write backlight/LCD/USB output levels.
 mock_i2c={};mock_i2c.needs_reset=true;mock_i2c.expander_present=false;
 assert(!frame_touch_begin());assert(mock_i2c.output_writes==0);
}
