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
static QueueHandle_t frame_states=nullptr;
static std::atomic<bool> frame_network_ok(false);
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
 if(frame_json_request("/device/state?touch=0&v=todo-display-1","GET","",&document)!=200)return nullptr;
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
  vTaskDelay(pdMS_TO_TICKS(25));
 }
}
static const char *frame_todo_status()
{
 if(!frame_network_ok.load())return "Offline - showing the last saved list.";
 return "Check off tasks on the website.";
}
static void frame_render_tasks()
{
 if(!frame_current||!frame_current->todo||frame_network_paused.load())return;
 FrameScreenGuard guard;
 if(guard.ok&&canvas){frame_draw_todo(canvas,*frame_current,frame_page,frame_todo_status());waveshare_lcd_show(canvas);}
}
static void frame_process_tasks()
{
 static bool last_online=false;
 static uint32_t page_since=0;
 FrameTodoState *next=nullptr;bool redraw=false;
 const uint32_t now=millis();
 if(xQueueReceive(frame_states,&next,0)==pdTRUE){
  const bool new_list=!frame_current||strcmp(frame_current->active_id,next->active_id)!=0||frame_current->todo!=next->todo;
  redraw=!frame_current||frame_current->fingerprint!=next->fingerprint;
  if(new_list){frame_page=0;page_since=now;}
  if(frame_current)heap_caps_free(frame_current);frame_current=next;
  const int pages=frame_todo_pages(next->item_count);
  if(frame_page>=pages){frame_page=pages-1;page_since=now;}
 }
 const bool online=frame_network_ok.load();
 if(last_online!=online)redraw=true;
 last_online=online;
 if(frame_current&&frame_current->todo&&!frame_network_paused.load()){
  const int page=frame_todo_auto_page(frame_page,frame_current->item_count,now,page_since);
  if(page!=frame_page){frame_page=page;page_since=now;redraw=true;}
 }
 if(redraw)frame_render_tasks();
}
