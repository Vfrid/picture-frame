#include <cassert>
#include <vector>
#include <fstream>
#include "frame_todo_screen.h"
int main(int argc,char **argv){
 const size_t count=800u*480u;
 std::vector<uint16_t> pixels(count+2,0xBEEF);FrameTodoState state{};
 strcpy(state.name,"Things to do");state.todo=true;state.item_count=7;
 const char *names[]={"Buy groceries","Finish physics homework","Call home","Water the plants","Plan the weekend","Read a chapter","Pack for the trip"};
 for(int i=0;i<7;++i){strcpy(state.items[i].text,names[i]);state.items[i].done=i==0||i==3;}
 assert(frame_todo_pages(0)==1&&frame_todo_pages(5)==1&&frame_todo_pages(6)==2&&frame_todo_pages(100)==20);
 assert(frame_todo_hit_row(50,110,0,7)==0);
 assert(frame_todo_hit_row(50,110,1,7)==5);
 assert(frame_todo_hit_row(50,250,1,7)==-1);
 assert(frame_todo_hit_row(50,430,0,7)==-1);
 assert(frame_todo_hit_row(10,110,0,7)==-1);
 frame_draw_todo(pixels.data()+1,state,0,"TAP A TASK TO CHECK OR UNCHECK IT");
 assert(pixels.front()==0xBEEF&&pixels.back()==0xBEEF);
 if(argc>1){std::ofstream file(argv[1],std::ios::binary);file.write(reinterpret_cast<const char *>(pixels.data()+1),count*2);}
 memset(state.items[0].text,'a',400);state.items[0].text[400]=0;frame_draw_todo(pixels.data()+1,state,19,"OFFLINE - RECONNECT TO SAVE CHANGES");
 assert(pixels.front()==0xBEEF&&pixels.back()==0xBEEF);
}
