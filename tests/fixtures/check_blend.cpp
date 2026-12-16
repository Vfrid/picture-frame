#include "frame_transition.h"
#include <assert.h>
#include <cstdio>
int main() {
 const uint16_t old_pixels[]={0x0000,0xffff,0xf800,0x07e0,0x001f};
 const uint16_t new_pixels[]={0xffff,0x0000,0x001f,0xf800,0x07e0};
 uint16_t result[5];
 frame_blend_rgb565(old_pixels,new_pixels,result,5,0);
 for(int i=0;i<5;i++)assert(result[i]==old_pixels[i]);
 frame_blend_rgb565(old_pixels,new_pixels,result,5,256);
 for(int i=0;i<5;i++)assert(result[i]==new_pixels[i]);
 frame_blend_rgb565(old_pixels,new_pixels,result,5,128);
 assert(result[0]==0x8410);assert(result[1]==0x8410);
 assert(result[2]==0x8010);assert(result[3]==0x8400);assert(result[4]==0x0410);
 puts("RGB565 blend endpoints and channel interpolation passed");
}
