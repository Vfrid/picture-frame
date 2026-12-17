#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "frame_setup_screen.h"

static const int FRAME_TODO_PER_PAGE=5;
struct FrameList { char id[37];char name[401]; };
struct FrameItem { char id[37];char text[401];char revision[48];bool done; };
struct FrameTodoState {
 bool todo;uint32_t fingerprint;
 char active_id[37];char name[401];
 int list_count,item_count;
 FrameList lists[64];FrameItem items[100];
};
static inline void frame_rect(uint16_t *p,int x,int y,int w,int h,uint16_t color)
{
 for(int row=y;row<y+h&&row<480;++row)for(int col=x;col<x+w&&col<800;++col)
  if(row>=0&&col>=0)p[row*800+col]=color;
}
// The compact frame font uses uppercase; stored task text keeps its original case.
static inline void frame_todo_text(uint16_t *p,int x,int y,const char *s,int scale,uint16_t color,int max_chars)
{
 for(int i=0;*s&&i<max_chars;++i){
  unsigned char raw=static_cast<unsigned char>(*s++);char c=raw;
  if(raw>=128){while((static_cast<unsigned char>(*s)&0xC0)==0x80)++s;c='?';}
  if(c>='a'&&c<='z')c-=32;
  if(c==' '||c=='\n'||c=='\r'||c=='\t'){x+=6*scale;continue;}
  char one[2]={c,0};
  if((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='.'||c==':'||c=='/')frame_setup_text(p,x,y,one,scale,color);
  else {
   // A visible fallback prevents unsupported punctuation/characters disappearing.
   static const uint8_t question[7]={14,17,1,2,4,0,4};
   for(int r=0;r<7;++r)for(int k=0;k<5;++k)if(question[r]&(1<<(4-k)))frame_rect(p,x+k*scale,y+r*scale,scale,scale,color);
  }
  x+=6*scale;
 }
}
static inline int frame_todo_pages(int count){return count>0?(count+FRAME_TODO_PER_PAGE-1)/FRAME_TODO_PER_PAGE:1;}
static inline int frame_todo_hit_row(int x,int y,int page,int count)
{
 if(x<20||x>=780||y<98||y>=408)return -1;
 const int row=(y-98)/62,index=page*FRAME_TODO_PER_PAGE+row;
 return index<count?index:-1;
}
static inline void frame_draw_todo(uint16_t *pixels,const FrameTodoState &state,int page,const char *status)
{
 const uint16_t bg=0xEF7D,ink=0x1947,green=0x2B2B,line=0xD6BA,white=0xFFFF;
 frame_rect(pixels,0,0,800,480,bg);
 frame_todo_text(pixels,26,18,"TO-DO LIST",2,green,40);
 frame_todo_text(pixels,26,51,state.name[0]?state.name:"NO LIST SELECTED",3,ink,41);
 frame_rect(pixels,14,90,772,2,line);
 if(!state.item_count){frame_todo_text(pixels,30,160,"ADD TASKS ON THE WEBSITE",3,ink,40);}
 for(int row=0;row<FRAME_TODO_PER_PAGE;++row){
  const int index=page*FRAME_TODO_PER_PAGE+row;if(index>=state.item_count)break;
  const FrameItem &item=state.items[index];const int y=98+row*62;
  frame_rect(pixels,18,y,764,58,white);
  frame_rect(pixels,32,y+13,30,30,green);frame_rect(pixels,35,y+16,24,24,white);
  if(item.done){
   frame_rect(pixels,36,y+17,22,22,green);
   for(int k=0;k<6;++k)frame_rect(pixels,39+k,y+26+k,3,3,white);
   for(int k=0;k<12;++k)frame_rect(pixels,44+k,y+31-k,3,3,white);
  }
  // 100 text characters fit on two lines of 55 at scale 2.
  char first[221]={},second[221]={};const char *s=item.text;int n=0,pos=0;
  while(*s&&n<55&&pos<216){first[pos++]=*s++;while((static_cast<unsigned char>(*s)&0xC0)==0x80&&pos<220)first[pos++]=*s++;++n;}
  strncpy(second,s,sizeof(second)-1);
  frame_todo_text(pixels,82,y+10,first,2,item.done?0x73CE:ink,55);
  frame_todo_text(pixels,82,y+33,second,2,item.done?0x73CE:ink,55);
 }
 frame_rect(pixels,14,416,772,2,line);
 frame_todo_text(pixels,24,431,"PREV LIST",2,green,12);
 frame_todo_text(pixels,214,431,"PREV PAGE",2,green,12);
 char pages[32];snprintf(pages,sizeof(pages),"%d/%d",page+1,frame_todo_pages(state.item_count));
 frame_todo_text(pixels,367,431,pages,2,ink,12);
 frame_todo_text(pixels,474,431,"NEXT PAGE",2,green,12);
 frame_todo_text(pixels,659,431,"NEXT LIST",2,green,12);
 frame_todo_text(pixels,24,461,status,1,ink,124);
}
