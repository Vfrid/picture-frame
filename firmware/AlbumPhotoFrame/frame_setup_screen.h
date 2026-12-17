#pragma once
#include <stdint.h>
#include <stddef.h>

// Small, original uppercase 5x7 bitmap font. No extra graphics library needed.
static inline const uint8_t *frame_setup_glyph(char c)
{
    static const uint8_t glyphs[][7] = {
      {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
      {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
      {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
      {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
      {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
      {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
      {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
      {17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},
      {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
      {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
      {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
      {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
      {14,17,17,15,1,1,14},
      {0,0,0,31,0,0,0},{0,0,0,0,0,12,12},{0,12,12,0,12,12,0},
      {1,2,2,4,8,8,16},{0,0,0,0,0,0,0}
    };
    if (c >= 'A' && c <= 'Z') return glyphs[c-'A'];
    if (c >= '0' && c <= '9') return glyphs[26+c-'0'];
    if (c == '-') return glyphs[36];
    if (c == '.') return glyphs[37];
    if (c == ':') return glyphs[38];
    if (c == '/') return glyphs[39];
    return glyphs[40];
}

static inline void frame_setup_text(uint16_t *pixels, int x, int y,
                                    const char *text, int scale, uint16_t color)
{
    for (; *text; ++text, x += 6 * scale) {
        const uint8_t *glyph = frame_setup_glyph(*text);
        for (int row=0; row<7; ++row) for (int col=0; col<5; ++col) {
            if (!(glyph[row] & (1 << (4-col)))) continue;
            for (int dy=0; dy<scale; ++dy) for (int dx=0; dx<scale; ++dx) {
                const int px=x+col*scale+dx, py=y+row*scale+dy;
                if (px>=0 && px<800 && py>=0 && py<480) pixels[py*800+px]=color;
            }
        }
    }
}
static inline void frame_draw_setup_screen(uint16_t *pixels, const char *network, const char *password)
{
    const uint16_t background=0xEF7D,ink=0x1947,accent=0x2B2B;
    for(size_t i=0;i<800u*480u;++i)pixels[i]=background;
    frame_setup_text(pixels,42,28,"CONNECT YOUR FRAME",4,ink);
    frame_setup_text(pixels,42,86,"1. JOIN THIS WI-FI ON YOUR PHONE",2,ink);
    frame_setup_text(pixels,42,121,network,4,accent);
    frame_setup_text(pixels,42,168,"SETUP WI-FI PASSWORD",2,ink);
    frame_setup_text(pixels,42,198,password,3,accent);
    frame_setup_text(pixels,42,258,"2. OPEN YOUR PHONE BROWSER",2,ink);
    frame_setup_text(pixels,42,291,"HTTP://192.168.4.1",3,accent);
    frame_setup_text(pixels,42,338,"CHOOSE CONFIGURE WI-FI AND ENTER",2,ink);
    frame_setup_text(pixels,42,361,"YOUR HOME 2.4 GHZ WI-FI DETAILS",2,ink);
    frame_setup_text(pixels,42,418,"TO CHANGE NETWORKS LATER",2,ink);
    frame_setup_text(pixels,42,443,"RESET WAIT 1 SEC THEN RESET",2,ink);
}
