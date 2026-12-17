import test from 'node:test';
import assert from 'node:assert/strict';
import {handle} from '../supabase/functions/frame-api/app.js';

// Test via the actual API router against a shared in-memory database.
const uid1='11111111-1111-4111-8111-111111111111',uid2='22222222-2222-4222-8222-222222222222';
function setup(){
 const env={SUPABASE_URL:'https://test.supabase.co',SUPABASE_SERVICE_ROLE_KEY:'secret',SUPABASE_ANON_KEY:'public',FRAME_TOKEN:'device-secret-at-least-thirty-two-characters',SITE_ORIGIN:'https://vfrid.github.io'};
 const tables={settings:[{id:1,mode:'photo',active_list_id:null}],todo_lists:[],todo_items:[],device_status:[],frame_members:[{user_id:uid1},{user_id:uid2}]};
 let tick=0;const timestamp=()=>new Date(1797530000000+ ++tick).toISOString();
 const out=(value,status=200)=>new Response(JSON.stringify(value),{status});
 async function fetcher(input,init={}){
  const url=new URL(input),path=url.pathname,method=init.method||'GET',headers=new Headers(init.headers),body=typeof init.body==='string'?JSON.parse(init.body):init.body;
  if(path==='/auth/v1/user')return ['Bearer one','Bearer two'].includes(headers.get('authorization'))?out({id:headers.get('authorization')==='Bearer one'?uid1:uid2}):out({},401);
  assert.equal(headers.get('authorization'),'Bearer secret');
  if(path==='/rest/v1/rpc/add_todo_item'){const id=crypto.randomUUID();tables.todo_items.push({id,list_id:body.p_list_id,text:body.p_text,done:false,updated_at:timestamp(),position:tick});return out(id);}
  if(path==='/rest/v1/rpc/set_frame_todo_item'){const state=tables.settings[0],item=tables.todo_items.find(item=>item.id===body.p_item_id&&item.list_id===body.p_list_id&&item.updated_at===body.p_revision);if(state.mode!=='todo'||state.active_list_id!==body.p_list_id||!item)return out(null);item.done=body.p_done;item.updated_at=timestamp();return out(item);}
  if(path.startsWith('/rest/v1/')){
   const name=path.slice(9),rows=tables[name];assert(rows,'known table '+name);
   const matches=row=>[...url.searchParams].filter(([key])=>!['select','order'].includes(key)).every(([key,value])=>value==='is.null'?row[key]==null:value.startsWith('eq.')&&String(row[key])===value.slice(3));
   const found=rows.filter(matches);
   if(method==='POST'){const old=body.id&&rows.find(row=>row.id===body.id);if(old)Object.assign(old,body);else rows.push({...body,created_at:timestamp(),updated_at:timestamp()});return out([body]);}
   if(method==='PATCH'){found.forEach(row=>Object.assign(row,body,{updated_at:timestamp()}));return out(found);}
   if(method==='DELETE'){tables[name]=rows.filter(row=>!matches(row));if(name==='todo_lists'){tables.todo_items=tables.todo_items.filter(item=>!found.some(list=>list.id===item.list_id));if(found.some(list=>list.id===tables.settings[0].active_list_id))tables.settings[0].active_list_id=null;}return out(found);}
   return out(found);
  }
  throw Error('Unexpected URL '+input);
 }
 const req=(path,method='GET',body,auth='one')=>handle(new Request('https://test.supabase.co/functions/v1/frame-api'+path,{method,headers:auth?{authorization:'Bearer '+auth,'content-type':'application/json'}:{},body:body===undefined?undefined:JSON.stringify(body)}),env,fetcher);
 return {req,env,tables};
}
test('shared named lists, task editing, mode selection and device completion',async()=>{
 const {req,env,tables}=setup();
 const list=await(await req('/api/todo/lists','POST',{name:'Groceries'})).json();assert(list.id);
 assert.equal((await(await req('/api/todo','GET',undefined,'two')).json()).lists[0].name,'Groceries');
 await req('/api/todo/items','POST',{listId:list.id,text:'Buy milk'},'two');
 let items=await(await req('/api/todo/items?list='+list.id)).json();assert.equal(items[0].text,'Buy milk');
 assert.equal((await req('/api/settings','PATCH',{mode:'todo',activeListId:list.id})).status,200);
 const state=await(await req('/device/state?touch=1','GET',undefined,env.FRAME_TOKEN)).json();assert.equal(state.mode,'todo');assert.equal(state.activeList.id,list.id);assert.equal(state.items[0].text,'Buy milk');assert.equal(tables.device_status[0].touch_ready,true);
 const item=items[0],body={listId:list.id,done:true,expectedUpdatedAt:item.updated_at};
 assert.equal((await req('/device/items/'+item.id,'PATCH',body,env.FRAME_TOKEN)).status,200);
 assert.equal((await req('/device/items/'+item.id,'PATCH',body,env.FRAME_TOKEN)).status,409,'a duplicate tap cannot apply a second mutation');
 items=await(await req('/api/todo/items?list='+list.id,'GET',undefined,'two')).json();assert.equal(items[0].done,true);
 assert.equal((await req('/api/todo/items/'+item.id,'PATCH',{text:'Buy oat milk',expectedUpdatedAt:items[0].updated_at})).status,200);
 assert.equal((await req('/api/todo/items/'+item.id,'PATCH',{done:false,expectedUpdatedAt:items[0].updated_at},'two')).status,409,'stale user edits are rejected');
 assert.equal((await req('/api/todo/lists/'+list.id,'PATCH',{name:'Shopping'})).status,200);
 await req('/api/settings','PATCH',{mode:'photo'});
 assert.equal((await req('/device/items/'+item.id,'PATCH',{...body,expectedUpdatedAt:tables.todo_items[0].updated_at},env.FRAME_TOKEN)).status,409,'old screen cannot change tasks after a mode switch');
 assert.equal((await req('/api/todo/lists/'+list.id,'DELETE')).status,200);assert.equal(tables.todo_items.length,0);assert.equal(tables.settings[0].active_list_id,null);
});
test('authentication, validation, stale list selection and bounded task payloads',async()=>{
 const {req,env,tables}=setup();
 assert.equal((await req('/api/todo','GET',undefined,null)).status,401);
 assert.equal((await req('/device/state','GET')).status,401);
 assert.equal((await req('/api/todo','GET',undefined,env.FRAME_TOKEN)).status,401);
 assert.equal((await req('/api/todo/lists','POST',{name:' '})).status,400);
 const list=await(await req('/api/todo/lists','POST',{name:'List'})).json(),other=await(await req('/api/todo/lists','POST',{name:'Other'})).json();
 assert.equal((await req('/api/todo/items','POST',{listId:list.id,text:'a'.repeat(101)})).status,400);
 assert.equal((await req('/api/todo/items?list=invalid')).status,400);
 await req('/api/settings','PATCH',{mode:'todo',activeListId:list.id});
 assert.equal((await req('/device/select-list','POST',{listId:other.id,expectedListId:list.id},env.FRAME_TOKEN)).status,200);
 assert.equal((await req('/device/select-list','POST',{listId:list.id,expectedListId:list.id},env.FRAME_TOKEN)).status,409);
 tables.todo_items=Array.from({length:100},()=>({list_id:list.id}));assert.equal((await req('/api/todo/items','POST',{listId:list.id,text:'Overflow'})).status,400);
 assert.equal((await req('/api/settings','PATCH',{mode:'game'})).status,400);
 tables.frame_members=[];assert.equal((await req('/api/todo','GET',undefined,'two')).status,403);
});
