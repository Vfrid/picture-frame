#include <cassert>
#include <vector>
#include <fstream>
#include "frame_todo_screen.h"
int main(int argc,char **argv){
 const size_t count=800u*480u;
 std::vector<uint16_t> pixels(count+2,0xBEEF);FrameTodoState state{};
 strcpy(state.name,"Today");state.todo=true;state.item_count=7;
 const char *names[]={"Buy groceries","Work on Oleg's present","Call home","Water the plants","Plan the weekend","Read a chapter","Pack for the trip"};
 for(int i=0;i<7;++i){strcpy(state.items[i].text,names[i]);state.items[i].done=i==0||i==3;}
 assert(frame_todo_pages(0)==1&&frame_todo_pages(4)==1&&frame_todo_pages(5)==2&&frame_todo_pages(100)==25);
 assert(frame_todo_hit_row(80,140,0,7)==0);
 assert(frame_todo_hit_row(80,140,1,7)==4);
 assert(frame_todo_hit_row(80,320,1,7)==-1);
 assert(frame_todo_hit_row(50,430,0,7)==-1);
 assert(frame_todo_hit_row(10,110,0,7)==-1);
 frame_draw_todo(pixels.data()+1,state,0,"Check off tasks on the website.");
 assert(pixels.front()==0xBEEF&&pixels.back()==0xBEEF);
 for(int y=0;y<480;++y)for(int x=0;x<800;++x)if(x<48||x>=752||y<48||y>=432)assert(pixels[1+y*800+x]==frame_color(246,244,237));
 assert(frame_todo_auto_page(0,7,11999,0)==0);
 assert(frame_todo_auto_page(0,7,12000,0)==1);
 assert(frame_todo_auto_page(1,7,24000,12000)==0);
 assert(frame_todo_auto_page(0,1,50000,0)==0);
 assert(frame_todo_auto_page(0,7,11000,0xfffffff0u)==0);
 assert(frame_todo_auto_page(0,7,13000,0xfffffff0u)==1);
 if(argc>1){std::ofstream file(argv[1],std::ios::binary);file.write(reinterpret_cast<const char *>(pixels.data()+1),count*2);}
 memset(state.items[0].text,'a',400);state.items[0].text[400]=0;frame_draw_todo(pixels.data()+1,state,19,"OFFLINE - RECONNECT TO SAVE CHANGES");
 assert(pixels.front()==0xBEEF&&pixels.back()==0xBEEF);
}
