#pragma once
#include <ArduinoJson.h>
#include <atomic>
#include <freertos/queue.h>
#include "frame_todo_screen.h"

class FramePsramAllocator:public ArduinoJson::Allocator {
public:
 void *allocate(size_t size) override{return heap_caps_malloc(size,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);}
 void deallocate(void *pointer) override{heap_caps_free(pointer);}
 void *reallocate(void *pointer,size_t size) override{return heap_caps_realloc(pointer,size,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);}
};
static FramePsramAllocator frame_json_allocator;
struct FrameAction {bool select_list;bool done;char id[37];char list_id[37];char revision[48];};
static QueueHandle_t frame_states=nullptr,frame_actions=nullptr;
static std::atomic<bool> frame_network_ok(false),frame_pending(false);
static std::atomic<int> frame_save_result(0);
static bool frame_touch_ready=false;
static FrameTodoState *frame_current=nullptr;
static int frame_page=0;

static String frame_api_url(const char *path)
{
 String url=PHOTO_URL;const int slash=url.lastIndexOf('/');
 return url.substring(0,slash)+path;
}
static int frame_json_request(const char *path,const char *method,const String &body,JsonDocument *document=nullptr)
{
 if(!ensureClock())return -1;
 WiFiClientSecure client;client.setCACertBundle(GITHUB_CA_BUNDLE,sizeof(GITHUB_CA_BUNDLE));client.setHandshakeTimeout(8);
 HTTPClient http;http.setConnectTimeout(5000);http.setTimeout(8000);
 if(!http.begin(client,frame_api_url(path)))return -1;
 http.addHeader("Authorization",String("Bearer ")+FRAME_TOKEN);
 int status;
 if(strcmp(method,"GET")==0)status=http.GET();
 else{http.addHeader("Content-Type","application/json");status=http.sendRequest(method,body);}
 if(status==200&&document){
  const size_t capacity=128*1024;
  uint8_t *bytes=static_cast<uint8_t *>(heap_caps_malloc(capacity,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
  if(!bytes){http.end();return -1;}
  ImageStream sink(bytes,capacity);const int read=http.writeToStream(&sink);
  const int expected=http.getSize();
  if(read<=0||sink.overflow||(expected>0&&sink.used!=static_cast<size_t>(expected))||deserializeJson(*document,bytes,sink.used))status=-1;
  heap_caps_free(bytes);
 }
 http.end();return status;
}
static FrameTodoState *frame_load_state()
{
 JsonDocument document(&frame_json_allocator);
 if(frame_json_request(frame_touch_ready?"/device/state?touch=1":"/device/state?touch=0","GET","",&document)!=200)return nullptr;
 if(!document["mode"].is<const char *>()||!document["lists"].is<JsonArray>()||!document["items"].is<JsonArray>())return nullptr;
 JsonArray lists=document["lists"].as<JsonArray>(),items=document["items"].as<JsonArray>();
 if(lists.size()>64||items.size()>100)return nullptr;
 auto *state=static_cast<FrameTodoState *>(heap_caps_calloc(1,sizeof(FrameTodoState),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
 if(!state)return nullptr;
 state->todo=strcmp(document["mode"]|"photo","todo")==0;
 snprintf(state->active_id,sizeof(state->active_id),"%s",document["activeList"]["id"]|"");
 snprintf(state->name,sizeof(state->name),"%s",document["activeList"]["name"]|"");
 for(JsonObject value:lists){auto &list=state->lists[state->list_count++];snprintf(list.id,sizeof(list.id),"%s",value["id"]|"");snprintf(list.name,sizeof(list.name),"%s",value["name"]|"");}
 for(JsonObject value:items){auto &item=state->items[state->item_count++];snprintf(item.id,sizeof(item.id),"%s",value["id"]|"");snprintf(item.text,sizeof(item.text),"%s",value["text"]|"");snprintf(item.revision,sizeof(item.revision),"%s",value["updated_at"]|"");item.done=value["done"]|false;}
 // Hash initialized POD memory, excluding the fingerprint field itself.
 const uint8_t *bytes=reinterpret_cast<const uint8_t *>(state);uint32_t hash=2166136261u;
 for(size_t i=0;i<sizeof(*state);++i){hash^=bytes[i];hash*=16777619u;}
 state->fingerprint=hash;return state;
}
static void frame_network_task(void *)
{
 unsigned long next_poll=0;bool previous_todo=true;
 for(;;){
  if(WiFi.status()!=WL_CONNECTED||frame_network_paused.load()){frame_network_ok=false;vTaskDelay(pdMS_TO_TICKS(100));continue;}
  FrameAction action{};const bool acting=xQueueReceive(frame_actions,&action,0)==pdTRUE;
  if(acting){
   JsonDocument request;
   String path;
   if(action.select_list){path="/device/select-list";request["listId"]=action.id;request["expectedListId"]=action.list_id[0]?action.list_id:nullptr;}
   else{path=String("/device/items/")+action.id;request["listId"]=action.list_id;request["done"]=action.done;request["expectedUpdatedAt"]=action.revision;}
   String body;serializeJson(request,body);
   const int result=frame_json_request(path.c_str(),action.select_list?"POST":"PATCH",body);
   frame_save_result=result==200?0:result==409?2:3;next_poll=0;
  }
  const unsigned long now=millis();
  if(next_poll==0||static_cast<int32_t>(now-next_poll)>=0){
   FrameTodoState *state=frame_load_state();frame_network_ok=state!=nullptr;
   if(state){
    const bool todo=state->todo;
    FrameTodoState *old=nullptr;if(xQueueReceive(frame_states,&old,0)==pdTRUE)heap_caps_free(old);
    if(xQueueSend(frame_states,&state,0)!=pdTRUE)heap_caps_free(state);
    if(!todo&&!frame_network_paused.load()){
     if(previous_todo){lastETag="";photo_checked=false;}
     if(!photo_checked||millis()-lastAttempt>=PHOTO_REFRESH_MS){fetchPhoto();photo_checked=true;lastAttempt=millis();}
    }
    previous_todo=todo;
   }
   next_poll=millis()+5000;
  }
  if(acting)frame_pending=false;
  vTaskDelay(pdMS_TO_TICKS(25));
 }
}
static const char *frame_todo_status()
{
 if(frame_pending.load())return "SAVING...";
 if(!frame_network_ok.load())return "OFFLINE - RECONNECT TO SAVE CHANGES";
 if(frame_save_result.load()==2)return "CHANGED ELSEWHERE - SYNCED. TAP AGAIN IF NEEDED.";
 if(frame_save_result.load()==3)return "CHANGE NOT CONFIRMED. CHECK THE LIST AND TRY AGAIN.";
 if(!frame_touch_ready)return "TOUCH NOT DETECTED - USE THE WEBSITE";
 return "TAP A TASK TO CHECK OR UNCHECK IT";
}
static void frame_render_tasks()
{
 if(!frame_current||!frame_current->todo||frame_network_paused.load())return;
 FrameScreenGuard guard;
 if(guard.ok&&canvas){frame_draw_todo(canvas,*frame_current,frame_page,frame_todo_status());waveshare_lcd_show(canvas);}
}
static void frame_process_tasks()
{
 static bool last_online=false,last_pending=false;static int last_result=-1;
 FrameTodoState *next=nullptr;bool redraw=false;
 if(xQueueReceive(frame_states,&next,0)==pdTRUE){
  redraw=!frame_current||frame_current->fingerprint!=next->fingerprint;
  if(!frame_current||strcmp(frame_current->active_id,next->active_id)!=0)frame_page=0;
  if(frame_current)heap_caps_free(frame_current);frame_current=next;
  const int pages=frame_todo_pages(next->item_count);if(frame_page>=pages)frame_page=pages-1;
 }
 const bool online=frame_network_ok.load(),pending=frame_pending.load();const int result=frame_save_result.load();
 if(last_online!=online||last_pending!=pending||last_result!=result)redraw=true;
 last_online=online;last_pending=pending;last_result=result;
 if(redraw)frame_render_tasks();
 int x=0,y=0;const bool tapped=frame_touch_poll(x,y);
 if(!tapped||!frame_current||!frame_current->todo||frame_network_paused.load()||pending)return;
 if(y>=418&&y<456&&x>=180&&x<620){
  const int pages=frame_todo_pages(frame_current->item_count);
  if(x<350&&frame_page>0)--frame_page;
  if(x>=450&&frame_page+1<pages)++frame_page;
  frame_render_tasks();return;
 }
 if(!online)return;
 FrameAction action{};snprintf(action.list_id,sizeof(action.list_id),"%s",frame_current->active_id);
 const int row=frame_todo_hit_row(x,y,frame_page,frame_current->item_count);
 if(row>=0){
  const auto &item=frame_current->items[row];action.done=!item.done;
  snprintf(action.id,sizeof(action.id),"%s",item.id);snprintf(action.revision,sizeof(action.revision),"%s",item.revision);
 }else if(y>=418&&y<456&&(x<180||x>=620)&&frame_current->list_count){
  int index=-1;for(int i=0;i<frame_current->list_count;++i)if(strcmp(frame_current->lists[i].id,frame_current->active_id)==0)index=i;
  index=index<0?(x<180?frame_current->list_count-1:0):(index+(x<180?-1:1)+frame_current->list_count)%frame_current->list_count;
  action.select_list=true;snprintf(action.id,sizeof(action.id),"%s",frame_current->lists[index].id);
 }else return;
 frame_pending=true;frame_save_result=0;
 if(xQueueSend(frame_actions,&action,0)!=pdTRUE){frame_pending=false;frame_save_result=3;}
 frame_render_tasks();
}
