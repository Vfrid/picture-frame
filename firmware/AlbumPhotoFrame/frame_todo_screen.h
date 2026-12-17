#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "frame_setup_screen.h"
#include "frame_fonts.h"

static const int FRAME_TODO_PER_PAGE=4;
struct FrameList { char id[37];char name[401]; };
struct FrameItem { char id[37];char text[401];char revision[48];bool done; };
struct FrameTodoState {
 bool todo;uint32_t fingerprint;
 char active_id[37];char name[401];
 int list_count,item_count;
 FrameList lists[64];FrameItem items[100];
};
// All visible content and hit targets stay inside this 48-pixel frame margin.
static const int FRAME_SAFE_BORDER=48;
static const int FRAME_TODO_ROW_X=64,FRAME_TODO_ROW_Y=126,FRAME_TODO_ROW_W=672;
static const int FRAME_TODO_ROW_H=52,FRAME_TODO_ROW_STEP=58;
static inline uint16_t frame_color(int r,int g,int b){return ((r>>3)<<11)|((g>>2)<<5)|(b>>3);}
static inline void frame_rect(uint16_t *p,int x,int y,int w,int h,uint16_t color){
 for(int row=y;row<y+h&&row<480;++row)for(int col=x;col<x+w&&col<800;++col)if(row>=0&&col>=0)p[row*800+col]=color;
}
static inline void frame_round_rect(uint16_t *p,int x,int y,int w,int h,int radius,uint16_t color){
 for(int row=0;row<h;++row)for(int col=0;col<w;++col){
  int dx=col<radius?radius-col:col>=w-radius?col-(w-radius-1):0;
  int dy=row<radius?radius-row:row>=h-radius?row-(h-radius-1):0;
  if(dx*dx+dy*dy<=radius*radius)frame_rect(p,x+col,y+row,1,1,color);
 }
}
static inline uint32_t frame_utf8(const char *&s){
 const uint8_t first=static_cast<uint8_t>(*s++);if(first<128)return first;
 int count=first>=240?3:first>=224?2:first>=192?1:0;uint32_t value=first&((1<<(6-count))-1);
 if(!count)return '?';
 for(int i=0;i<count;++i){if((static_cast<uint8_t>(*s)&0xC0)!=0x80)return '?';value=(value<<6)|(static_cast<uint8_t>(*s++)&63);}
 return value;
}
static inline const FrameGlyph &frame_glyph(const FrameFont &font,uint32_t code){
 int lo=0,hi=font.count-1;
 while(lo<=hi){const int mid=(lo+hi)/2;if(font.glyphs[mid].code==code)return font.glyphs[mid];if(font.glyphs[mid].code<code)lo=mid+1;else hi=mid-1;}
 return font.glyphs['?'-32];
}
static inline int frame_text_width(const char *s,const FrameFont &font){int width=0;while(*s)width+=frame_glyph(font,frame_utf8(s)).advance;return width;}
static inline void frame_blend(uint16_t *p,int x,int y,uint16_t color,int alpha){
 if(x<FRAME_SAFE_BORDER||x>=800-FRAME_SAFE_BORDER||y<FRAME_SAFE_BORDER||y>=480-FRAME_SAFE_BORDER||!alpha)return;
 const uint16_t old=p[y*800+x];const int a=alpha,b=15-a;
 const int r=(((color>>11)&31)*a+((old>>11)&31)*b+7)/15;
 const int g=(((color>>5)&63)*a+((old>>5)&63)*b+7)/15;
 const int blue=((color&31)*a+(old&31)*b+7)/15;
 p[y*800+x]=(r<<11)|(g<<5)|blue;
}
static inline void frame_text(uint16_t *p,int x,int y,const char *s,const FrameFont &font,uint16_t color,int max_width){
 const int end=x+max_width;const int dots=frame_text_width("...",font);
 while(*s){
  const uint32_t code=frame_utf8(s);const auto &glyph=frame_glyph(font,code);
  if(x+glyph.advance>end)break;
  if(*s&&x+glyph.advance+dots>end){for(int i=0;i<3&&x+frame_glyph(font,'.').advance<=end;++i){frame_text(p,x,y,".",font,color,end-x);x+=frame_glyph(font,'.').advance;}break;}
  for(int row=0;row<glyph.height;++row)for(int col=0;col<glyph.width;++col){
   const int n=row*glyph.width+col;const uint8_t packed=font.data[glyph.offset+n/2];const int alpha=n%2?packed&15:packed>>4;
   frame_blend(p,x+glyph.left+col,y+font.ascent+glyph.top+row,color,alpha);
  }
  x+=glyph.advance;
 }
}
static inline const char *frame_wrap_line(const char *s,const FrameFont &font,int width,char *out,size_t capacity){
 while(*s==' '||*s=='\n'||*s=='\r')++s;
 const char *start=s,*last_space=nullptr;int used=0;
 while(*s&&*s!='\n'&&*s!='\r'){
  const char *before=s;const uint32_t code=frame_utf8(s);const int advance=frame_glyph(font,code).advance;
  if(used+advance>width){s=before;if(last_space&&last_space>start)s=last_space;break;}
  used+=advance;if(code==' ')last_space=before;
 }
 const size_t length=static_cast<size_t>(s-start)<capacity-1?static_cast<size_t>(s-start):capacity-1;
 memcpy(out,start,length);out[length]=0;while(*s==' '||*s=='\n'||*s=='\r')++s;return s;
}
static inline int frame_todo_pages(int count){return count>0?(count+FRAME_TODO_PER_PAGE-1)/FRAME_TODO_PER_PAGE:1;}
static inline int frame_todo_hit_row(int x,int y,int page,int count){
 if(x<FRAME_TODO_ROW_X||x>=FRAME_TODO_ROW_X+FRAME_TODO_ROW_W||y<FRAME_TODO_ROW_Y)return -1;
 const int relative=y-FRAME_TODO_ROW_Y,row=relative/FRAME_TODO_ROW_STEP,index=page*FRAME_TODO_PER_PAGE+row;
 if(row>=FRAME_TODO_PER_PAGE||relative%FRAME_TODO_ROW_STEP>=FRAME_TODO_ROW_H)return -1;
 return index<count?index:-1;
}
static const uint32_t FRAME_TODO_PAGE_MS=12000;
static inline int frame_todo_auto_page(int page,int count,uint32_t now,uint32_t since){
 const int pages=frame_todo_pages(count);
 if(page>=pages)return pages-1;
 return pages>1&&static_cast<uint32_t>(now-since)>=FRAME_TODO_PAGE_MS?(page+1)%pages:page;
}
static inline void frame_draw_todo(uint16_t *pixels,const FrameTodoState &state,int page,const char *status){
 const uint16_t bg=frame_color(246,244,237),ink=frame_color(32,55,45),green=frame_color(49,98,77),muted=frame_color(114,124,112),line=frame_color(220,224,213),white=frame_color(255,255,251);
 frame_rect(pixels,0,0,800,480,bg);
 frame_text(pixels,64,53,"TO-DO LIST",frame_font_small,green,300);
 int completed=0;for(int i=0;i<state.item_count;++i)if(state.items[i].done)++completed;
 char progress[40];snprintf(progress,sizeof(progress),"%d of %d complete",completed,state.item_count);
 frame_text(pixels,736-frame_text_width(progress,frame_font_small),53,progress,frame_font_small,muted,240);
 frame_text(pixels,64,73,state.name[0]?state.name:"Your to-do lists",frame_font_title,ink,672);
 if(!state.item_count){frame_round_rect(pixels,64,138,672,184,14,white);frame_text(pixels,88,190,"A little space for what comes next.",frame_font_body,ink,620);frame_text(pixels,88,224,"Add tasks from the website.",frame_font_small,muted,620);}
 for(int row=0;row<FRAME_TODO_PER_PAGE;++row){
  const int index=page*FRAME_TODO_PER_PAGE+row;if(index>=state.item_count)break;
  const FrameItem &item=state.items[index];const int y=FRAME_TODO_ROW_Y+row*FRAME_TODO_ROW_STEP;
  frame_round_rect(pixels,64,y,672,52,10,white);
  frame_round_rect(pixels,78,y+15,22,22,5,item.done?green:line);
  if(!item.done)frame_round_rect(pixels,80,y+17,18,18,3,white);
  else{for(int k=0;k<5;++k)frame_rect(pixels,82+k,y+25+k,2,2,white);for(int k=0;k<9;++k)frame_rect(pixels,86+k,y+29-k,2,2,white);}
  char first[401]={};const char *remaining=frame_wrap_line(item.text,frame_font_body,604,first,sizeof(first));
  const uint16_t color=item.done?muted:ink;
  if(!*remaining)frame_text(pixels,116,y+14,first,frame_font_body,color,604);
  else{frame_text(pixels,116,y+2,first,frame_font_body,color,604);frame_text(pixels,116,y+25,remaining,frame_font_body,color,604);}
 }
 char pages[64];snprintf(pages,sizeof(pages),"Page %d of %d",page+1,frame_todo_pages(state.item_count));
 frame_rect(pixels,64,376,672,1,line);
 frame_text(pixels,64,388,pages,frame_font_small,muted,250);
 if(frame_todo_pages(state.item_count)>1)frame_text(pixels,466,388,"Pages change every 12s",frame_font_small,muted,270);
 frame_text(pixels,64,416,status,frame_font_small,muted,672);
}
