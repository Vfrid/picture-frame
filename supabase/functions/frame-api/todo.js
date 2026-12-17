const fail=(message,status=400)=>{throw Object.assign(new Error(message),{status});};
const uuid=value=>{if(typeof value!=='string'||!/^[a-f0-9-]{36}$/.test(value))fail('Invalid identifier.');return value;};
const text=value=>{if(typeof value!=='string'||![...value.trim()].length||[...value.trim()].length>100)fail('Use between 1 and 100 characters.');return value.trim();};
async function bodyOf(request){const raw=await request.text();if(raw.length>4096)fail('Request is too large.',413);try{return JSON.parse(raw);}catch{fail('Invalid request.');}}
export async function todoRoute({request,path,db,call,device=false}){
 const method=request.method,url=new URL(request.url);
 const settings=async()=>(await db('settings',{id:'eq.1',select:'*'}))[0]||{};
 const listExists=async id=>{if(!(await db('todo_lists',{id:'eq.'+uuid(id),select:'id'})).length)fail('List not found.',404);};
 const itemsFor=id=>db('todo_items',{list_id:'eq.'+id,select:'*',order:'position.asc,id.asc'});
 if(device){
  if(path==='/device/state'&&method==='GET'){
   const [state,lists]=await Promise.all([settings(),db('todo_lists',{select:'id,name,updated_at',order:'created_at.asc,id.asc'})]);
   const active=lists.find(list=>list.id===state.active_list_id)||null;
   await db('device_status',{},'POST',{id:1,last_seen:new Date().toISOString(),firmware_version:url.searchParams.get('v')==='todo-display-1'?'todo-display-1':'todo-touch-1',touch_ready:url.searchParams.get('touch')==='1'});
   return {mode:state.mode||'photo',lists,activeList:active,items:state.mode==='todo'&&active?await itemsFor(active.id):[]};
  }
  if(path==='/device/select-list'&&method==='POST'){
   const b=await bodyOf(request);await listExists(b.listId);
   const query={id:'eq.1',mode:'eq.todo',active_list_id:b.expectedListId?'eq.'+uuid(b.expectedListId):'is.null'};
   if(!(await db('settings',query,'PATCH',{active_list_id:b.listId})).length)fail('The displayed list changed. Refresh and try again.',409);
   return {ok:true};
  }
  if(path.startsWith('/device/items/')&&method==='PATCH'){
   const id=uuid(path.slice('/device/items/'.length)),b=await bodyOf(request);
   if(typeof b.done!=='boolean'||typeof b.expectedUpdatedAt!=='string'||!Number.isFinite(Date.parse(b.expectedUpdatedAt)))fail('Invalid task update.');
   const r=await call('/rest/v1/rpc/set_frame_todo_item','POST',{p_item_id:id,p_list_id:uuid(b.listId),p_done:b.done,p_revision:b.expectedUpdatedAt});
   const item=await r.json();
   if(!item)fail('This task or displayed list changed. Refresh and try again.',409);
   return {ok:true,item};
  }
  fail('Not found.',404);
 }
 if(path==='/api/todo'&&method==='GET'){
  const [lists,items,state]=await Promise.all([db('todo_lists',{select:'*',order:'created_at.asc,id.asc'}),db('todo_items',{select:'list_id,done'}),settings()]);
  return {lists:lists.map(list=>({...list,item_count:items.filter(item=>item.list_id===list.id).length,done_count:items.filter(item=>item.list_id===list.id&&item.done).length})),mode:state.mode||'photo',activeListId:state.active_list_id||null};
 }
 if(path==='/api/todo/lists'&&method==='POST'){
  const b=await bodyOf(request),id=crypto.randomUUID();
  const lists=await db('todo_lists',{select:'id'});if(lists.length>=64)fail('You can have up to 64 lists.');
  await db('todo_lists',{},'POST',{id,name:text(b.name)});
  await db('settings',{id:'eq.1',active_list_id:'is.null'},'PATCH',{active_list_id:id});
  return {id};
 }
 const listMatch=path.match(/^\/api\/todo\/lists\/([^/]+)$/);
 if(listMatch){
  const id=uuid(listMatch[1]);await listExists(id);
  if(method==='PATCH'){const b=await bodyOf(request);await db('todo_lists',{id:'eq.'+id},'PATCH',{name:text(b.name)});return {ok:true};}
  if(method==='DELETE'){await db('todo_lists',{id:'eq.'+id},'DELETE');return {ok:true};}
 }
 if(path==='/api/todo/items'&&method==='GET'){const id=uuid(url.searchParams.get('list'));await listExists(id);return itemsFor(id);}
 if(path==='/api/todo/items'&&method==='POST'){
  const b=await bodyOf(request),id=uuid(b.listId);await listExists(id);
  if((await itemsFor(id)).length>=100)fail('A list can contain up to 100 tasks.');
  const r=await call('/rest/v1/rpc/add_todo_item','POST',{p_list_id:id,p_text:text(b.text)});
  return {id:await r.json()};
 }
 const itemMatch=path.match(/^\/api\/todo\/items\/([^/]+)$/);
 if(itemMatch){
  const id=uuid(itemMatch[1]);
  if(method==='DELETE'){await db('todo_items',{id:'eq.'+id},'DELETE');return {ok:true};}
  if(method==='PATCH'){
   const b=await bodyOf(request),patch={};
   if(Object.hasOwn(b,'done')){if(typeof b.done!=='boolean')fail('Invalid checkbox value.');patch.done=b.done;}
   if(Object.hasOwn(b,'text'))patch.text=text(b.text);
   if(!Object.keys(patch).length)fail('No changes provided.');
   if(typeof b.expectedUpdatedAt!=='string'||!Number.isFinite(Date.parse(b.expectedUpdatedAt)))fail('Refresh the list before editing.');
   const rows=await db('todo_items',{id:'eq.'+id,updated_at:'eq.'+b.expectedUpdatedAt},'PATCH',patch);
   if(!rows.length)fail('Someone else changed this task. Refresh and try again.',409);
   return {ok:true,item:rows[0]};
  }
 }
 fail('Not found.',404);
}
