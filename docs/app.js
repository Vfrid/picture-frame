(async()=>{
await FrameAuth.ready;

const $=id=>document.getElementById(id);let snapshot=null,selected=null,photos=[],busy=false,nameMode='create',toastTimer,loadVersion=0,view='home',selectedMode=null;
const coverCache=new Map();
const esc=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
function notify(message,error=false){$('toast').textContent=message;$('toast').className='toast'+(error?' error':'');clearTimeout(toastTimer);toastTimer=setTimeout(()=>$('toast').classList.add('hidden'),6500);}
async function api(path,options={}){const headers=new Headers(options.headers||{});if(options.body&&typeof options.body==='object'&&!(options.body instanceof Blob)&&!(options.body instanceof ArrayBuffer)){headers.set('content-type','application/json');options.body=JSON.stringify(options.body);}const r=await FrameAuth.request(path,{...options,headers});if(r.status===401){await FrameAuth.signOut();throw Error('Please sign in again.');}const data=await r.json().catch(()=>({error:'Please refresh and sign in again.'}));if(!r.ok)throw Error(data.error||'That didn’t work. Please try again.');return data;}
const previewCache=new Map();
function photoUrl(photo){const cached=previewCache.get(photo.id);if(cached&&cached.until>Date.now())return cached.url;const value={url:photo.url,until:Date.now()+50*60*1000};previewCache.set(photo.id,value);return value.url;}
const current=()=>snapshot?.albums.find(a=>a.id===selected);
function renderStatus(){const d=snapshot.device,seconds=d?(Date.now()-Date.parse(d.last_seen))/1000:Infinity,online=seconds<60;$('statusDot').className='dot'+(online?' online':'');$('statusText').textContent=online?'Frame connected':d?'Frame is offline':'Not connected yet';$('statusHint').textContent=online?'Checking for photos every 15 seconds.':d?'Last seen '+new Date(d.last_seen).toLocaleString():'Connect your frame once to get started.';const active=snapshot.albums.find(a=>a.id===snapshot.activeAlbumId);$('activeName').textContent=active?active.name:'None selected';$('duration').value=String(snapshot.intervalSeconds);const isActive=snapshot.mode!=='todo'&&selected&&selected===snapshot.activeAlbumId;$('useAlbum').disabled=!current()||!photos.length||isActive;$('useAlbum').textContent=isActive?'This album is on the frame':'Display this album';}
function albumUpdatedLabel(album){if(!album)return '';const date=album.updated_at?new Date(album.updated_at):null;if(!date||!Number.isFinite(date.getTime()))return ' · Last updated: not recorded yet';return ' · Last updated: '+date.toLocaleString(undefined,{year:'numeric',month:'short',day:'numeric',hour:'numeric',minute:'2-digit',timeZoneName:'short'});}

function todoHome(){return view==='home'&&selectedMode==='todo';}
function renderSidebar(){
 const todo=selectedMode==='todo';$('collectionLabel').textContent=todo?'Your lists':'Your albums';
 const rows=todo?(todoState?.lists||[]):(snapshot?.albums||[]);
 $('albumNav').innerHTML=rows.length?rows.map(row=>'<button '+(todo?'data-todo-list':'data-album')+'="'+esc(row.id)+'" class="'+(row.id===(todo?todoSelected:selected)?'selected':'')+'"><span>'+esc(row.name)+'</span><span class="count">'+(todo?row.item_count:row.photo_count)+'</span></button>').join(''):'<span class="note">'+(todo?'No lists yet':'No albums yet')+'</span>';
}
function setView(next){if(busy||todoBusy)return;view=next;applyView();if(todoHome())reloadTodo().catch(e=>notify(e.message,true));else if(next==='home'&&snapshot){renderHome();refreshCovers(loadVersion);}}
async function selectMode(mode){
 if(busy||todoBusy)return;
 try{if(selectedMode!==mode)await api('/api/settings',{method:'PATCH',body:{mode}});selectedMode=mode;view='home';await reload();}
 catch(e){notify(e.message,true);}
}
function applyView(){
 const ready=!!snapshot,todo=todoHome();
 $('albumIntro').classList.toggle('hidden',view==='modes'||todo);
 $('albumHome').classList.toggle('hidden',!ready||view!=='home'||todo);
 $('workspace').classList.toggle('hidden',!ready||view!=='album');
 $('modesPage').classList.toggle('hidden',view!=='modes');
 $('todoPage').classList.toggle('hidden',!todo);
 $('currentModeName').textContent=selectedMode==='todo'?'To-do List':'Photo Album';
 for(const [id,active] of [['homeTab',view!=='modes'],['modesTab',view==='modes']]){
  if(active)$(id).setAttribute('aria-current','page');else $(id).removeAttribute('aria-current');
 }
 $('photoAlbumMode').textContent=selectedMode==='photo'?'Open Photo Album':'Select Photo Album';
 $('todoMode').textContent=selectedMode==='todo'?'Open To-do List':'Select To-do List';
 if(snapshot)renderSidebar();
}
function coverKey(album){return String(album.updated_at||'')+':'+album.photo_count;}
function renderHome(){
 $('albumCards').innerHTML=snapshot.albums.length?snapshot.albums.map(album=>{
  const cached=coverCache.get(album.id),valid=cached&&cached.key===coverKey(album)&&cached.until>Date.now();
  const cover=valid&&cached.photo;
  const placeholder=album.photo_count?(valid?'Preview unavailable':'Loading cover…'):'No photos yet';
  return '<button class="albumCard" data-album="'+esc(album.id)+'" aria-label="Open album '+esc(album.name)+'"><span class="albumCover">'+(cover?'<img src="'+esc(cover.url)+'" alt="" loading="lazy">':'<span>'+placeholder+'</span>')+'</span><span class="albumCardBody"><span class="albumCardTitle">'+esc(album.name)+'</span><span class="albumCardDate">'+esc(albumUpdatedLabel(album).replace(/^ · /,''))+'</span><span class="albumCardCount">'+album.photo_count+' photo'+(album.photo_count===1?'':'s')+(snapshot.mode!=='todo'&&album.id===snapshot.activeAlbumId?' · On your frame':'')+'</span></span></button>';
 }).join(''):'<div class="empty homeEmpty"><h2>No albums yet</h2><p>Make your first album using the New album button above.</p></div>';
}
async function refreshCovers(version){
 const pending=snapshot.albums.filter(album=>{const cached=coverCache.get(album.id);return album.photo_count&&(!cached||cached.key!==coverKey(album)||cached.until<Date.now());});
 let cursor=0;
 await Promise.all(Array.from({length:Math.min(4,pending.length)},async()=>{
  while(cursor<pending.length){
   const album=pending[cursor++],key=coverKey(album);
   try{
    const list=await api('/api/photos?album='+encodeURIComponent(album.id));
    if(version!==loadVersion)return;
    coverCache.set(album.id,{key,photo:list[0]||null,until:Date.now()+50*60*1000});
   }catch(e){
    if(version!==loadVersion)return;
    coverCache.set(album.id,{key,photo:null,until:Date.now()+15000});
   }
   if(view==='home')renderHome();
  }
 }));
}
async function openAlbum(id){if(busy)return;selected=id;view='album';applyView();try{await reload();}catch(e){notify(e.message,true);}}
$('homeTab').onclick=()=>setView('home');
$('modesTab').onclick=()=>setView('modes');
$('photoAlbumMode').onclick=()=>selectMode('photo');
$('backToAlbums').onclick=()=>setView('home');
$('albumCards').onclick=e=>{const card=e.target.closest('[data-album]');if(card)openAlbum(card.dataset.album);};

function render(){const album=current();$('loading').classList.add('hidden');applyView();renderHome();renderSidebar();$('albumTitle').textContent=album?album.name:'Your first album';$('albumMeta').textContent=album?album.photo_count+' photo'+(album.photo_count===1?'':'s')+(snapshot.mode!=='todo'&&album.id===snapshot.activeAlbumId?' · Active on your frame':'')+albumUpdatedLabel(album):'Start with a few favorites.';$('noAlbums').classList.toggle('hidden',!!album);$('drop').classList.toggle('hidden',!album);$('albumActions').classList.toggle('hidden',!album);$('photoHint').classList.toggle('hidden',!photos.length);$('gallery').innerHTML=photos.map((p,i)=>'<article class="photo"><img src="'+esc(photoUrl(p))+'" alt="'+esc(p.name)+'" loading="lazy"><div class="photoBottom"><div class="photoName" title="'+esc(p.name)+'">'+esc(p.name)+'</div><div class="photoButtons"><button data-move="'+p.id+'" data-direction="-1" '+(i===0?'disabled':'')+' aria-label="Move '+esc(p.name)+' earlier">Earlier</button><button data-move="'+p.id+'" data-direction="1" '+(i===photos.length-1?'disabled':'')+' aria-label="Move '+esc(p.name)+' later">Later</button><button class="danger" data-delete="'+p.id+'" aria-label="Remove '+esc(p.name)+'">Remove</button></div></div></article>').join('');renderStatus();if(selectedMode==='photo')updatePreview();}
async function updatePreview(){const active=snapshot.activeAlbumId;if(!active){$('frameImage').textContent='Choose an album to display.';return;}try{const list=active===selected?photos:await api('/api/photos?album='+active);if(snapshot.activeAlbumId!==active)return;const chosen=list.find(p=>p.id===snapshot.device?.photo_id)||list[0];$('frameImage').innerHTML=chosen?'<img src="'+esc(photoUrl(chosen))+'" alt="Active album preview">':'Add photos to your active album.';}catch(e){$('frameImage').textContent='Preview unavailable';}}
async function reload(){const version=++loadVersion;const next=await api('/api/state');if(version!==loadVersion)return;snapshot=next;selectedMode=next.mode||'photo';if(!snapshot.albums.some(a=>a.id===selected))selected=snapshot.activeAlbumId||snapshot.albums[0]?.id||null;const list=selected&&selectedMode==='photo'?await api('/api/photos?album='+selected):[];if(version!==loadVersion)return;photos=list;render();if(todoHome())await reloadTodo();else if(view==='home')refreshCovers(version);}
function openName(mode){if(busy)return;nameMode=mode;$('nameTitle').textContent=mode==='rename'?'A new name for this album.':'A name for these moments.';$('nameSubmit').textContent=mode==='rename'?'Save name':'Create album';$('albumName').value=mode==='rename'?current().name:'';$('nameDialog').showModal();$('albumName').focus();}
for(const id of ['newAlbum','firstAlbum','newAlbumHome'])$(id).onclick=()=>openName('create');$('renameAlbum').onclick=()=>openName('rename');$('nameCancel').onclick=()=>$('nameDialog').close();$('nameForm').onsubmit=async e=>{e.preventDefault();$('nameSubmit').disabled=true;try{const name=$('albumName').value.trim();if(!name)throw Error('Please enter an album name.');if(nameMode==='create'){const r=await api('/api/albums',{method:'POST',body:{name}});selected=r.id;view='album';}else await api('/api/albums/'+selected,{method:'PATCH',body:{name}});$('nameDialog').close();await reload();notify(nameMode==='create'?'Your album is ready. Add a few favorites.':'Album renamed.');}catch(e){notify(e.message,true);}finally{$('nameSubmit').disabled=false;}};
function confirmDelete(title,text){$('confirmTitle').textContent=title;$('confirmText').textContent=text;$('confirmDialog').showModal();return new Promise(resolve=>{const finish=value=>{$('confirmDialog').close();resolve(value);};$('confirmOk').onclick=()=>finish(true);$('confirmCancel').onclick=()=>finish(false);$('confirmDialog').oncancel=e=>{e.preventDefault();finish(false);};});}
$('deleteAlbum').onclick=async()=>{if(busy)return;const album=current();if(!await confirmDelete('Delete “'+album.name+'”?','This removes the album and its photos. If it is active, the frame will keep its last image until you select another album.'))return;try{await api('/api/albums/'+album.id,{method:'DELETE'});selected=null;view='home';await reload();notify('Album deleted.');}catch(e){notify(e.message,true);}};
$('newAlbumSide').onclick=()=>selectedMode==='todo'?openTodoName(false):openName('create');
$('albumNav').onclick=e=>{if(todoBusy||busy)return;const list=e.target.closest('[data-todo-list]');if(list){todoSelected=list.dataset.todoList;setView('home');return;}const b=e.target.closest('[data-album]');if(b)openAlbum(b.dataset.album);};
$('gallery').onclick=async e=>{const b=e.target.closest('button');if(!b||busy||b.disabled)return;try{if(b.dataset.delete){const p=photos.find(p=>p.id===b.dataset.delete);if(!await confirmDelete('Remove this photo?',p.name+' will be removed from this album.'))return;b.disabled=true;await api('/api/photos/'+p.id,{method:'DELETE'});}else if(b.dataset.move){b.disabled=true;await api('/api/photos/'+b.dataset.move,{method:'PATCH',body:{direction:Number(b.dataset.direction)}});}await reload();}catch(e){b.disabled=false;notify(e.message,true);}};
$('useAlbum').onclick=async()=>{const id=selected;$('useAlbum').disabled=true;try{await api('/api/settings',{method:'PATCH',body:{activeAlbumId:id,mode:'photo'}});await reload();notify('Album selected. Your frame will update when it’s online.');}catch(e){notify(e.message,true);$('useAlbum').disabled=false;}};
$('duration').onchange=async()=>{const interval=Number($('duration').value);try{await api('/api/settings',{method:'PATCH',body:{intervalSeconds:interval}});snapshot.intervalSeconds=interval;notify('Photo duration updated.');}catch(e){$('duration').value=String(snapshot.intervalSeconds);notify(e.message,true);}};
async function fitPhoto(file){if(!file.type.startsWith('image/'))throw Error(file.name+': choose an image file.');if(file.size>30*1024*1024)throw Error(file.name+': please use an image under 30 MB.');let bitmap;try{bitmap=await createImageBitmap(file,{imageOrientation:'from-image'});}catch(e){throw Error(file.name+': this browser cannot open the image. Try a JPG or PNG.');}try{const canvas=document.createElement('canvas');canvas.width=800;canvas.height=480;const ctx=canvas.getContext('2d');ctx.fillStyle='#000';ctx.fillRect(0,0,800,480);const scale=Math.min(800/bitmap.width,480/bitmap.height),w=Math.max(1,Math.round(bitmap.width*scale)),h=Math.max(1,Math.round(bitmap.height*scale));ctx.imageSmoothingQuality='high';ctx.drawImage(bitmap,Math.floor((800-w)/2),Math.floor((480-h)/2),w,h);return await new Promise((resolve,reject)=>canvas.toBlob(blob=>blob?resolve(blob):reject(Error('Could not convert '+file.name)), 'image/jpeg',.92));}finally{bitmap.close();}}
async function upload(files){if(busy||!current()||!files.length)return;const album=selected;busy=true;$('choosePhotos').disabled=true;let count=0,errors=[];try{for(let i=0;i<files.length;i++){$('uploadProgress').textContent='Preparing photo '+(i+1)+' of '+files.length+'…';try{const blob=await fitPhoto(files[i]);$('uploadProgress').textContent='Uploading photo '+(i+1)+' of '+files.length+'…';await api('/api/photos?album='+album+'&name='+encodeURIComponent(files[i].name),{method:'POST',body:blob,headers:{'content-type':'image/jpeg'}});count++;}catch(e){errors.push(e.message);}}await reload();$('uploadProgress').textContent=count+' photo'+(count===1?'':'s')+' added'+(errors.length?'; '+errors.length+' could not be uploaded.':'.');if(errors.length)notify(errors[0],true);else notify('Your photos are ready for the frame.');}catch(e){notify(e.message,true);}finally{busy=false;$('choosePhotos').disabled=false;$('files').value='';}}
$('choosePhotos').onclick=()=>$('files').click();$('files').onchange=()=>upload(Array.from($('files').files));for(const event of ['dragenter','dragover'])$('drop').addEventListener(event,e=>{e.preventDefault();$('drop').classList.add('drag');});for(const event of ['dragleave','drop'])$('drop').addEventListener(event,e=>{e.preventDefault();$('drop').classList.remove('drag');});$('drop').addEventListener('drop',e=>upload(Array.from(e.dataTransfer.files)));
$('logoutBtn').onclick=()=>FrameAuth.signOut();
// Runs inside app.js's authenticated scope (bundled by the development script).
let todoState=null,todoSelected=null,todoItems=[],todoBusy=false,todoVersion=0,editingTask=null;
const chosenTodo=()=>todoState?.lists.find(list=>list.id===todoSelected);
async function reloadTodo(){
 const version=++todoVersion,state=await api('/api/todo');
 if(version!==todoVersion)return;
 todoState=state;
 if(!state.lists.some(list=>list.id===todoSelected))todoSelected=state.activeListId||state.lists[0]?.id||null;
 const items=todoSelected?await api('/api/todo/items?list='+todoSelected):[];
 if(version!==todoVersion)return;
 todoItems=items;renderTodo();renderSidebar();
}
function renderTodo(){
 const list=chosenTodo();
 $('todoListSelect').innerHTML=todoState.lists.length?todoState.lists.map(list=>'<option value="'+esc(list.id)+'"'+(list.id===todoSelected?' selected':'')+'>'+esc(list.name)+'</option>').join(''):'<option value="">No lists yet</option>';
 $('todoListSelect').disabled=!list;
 $('todoTitle').textContent=list?list.name:'Your to-do lists';
 $('todoMeta').textContent=list?(todoItems.filter(item=>item.done).length+' of '+todoItems.length+' complete'+albumUpdatedLabel(list)):'Create a list to get started.';
 for(const id of ['renameTodoList','deleteTodoList','newTaskText','addTaskSubmit'])$(id).disabled=!list||todoBusy;
 $('todoEmpty').classList.toggle('hidden',!!list&&todoItems.length>0);
 $('todoEmpty').textContent=list?'No tasks yet. Add your first task below.':'Name your first list using New list.';
 $('todoTasks').innerHTML=todoItems.map(item=>'<li class="todoTask'+(item.done?' isDone':'')+'"><label><input type="checkbox" data-check-task="'+esc(item.id)+'"'+(item.done?' checked':'')+'><span>'+esc(item.text)+'</span></label><div class="todoTaskActions"><button class="linkbtn" data-edit-task="'+esc(item.id)+'" aria-label="Edit task '+esc(item.text)+'">Edit</button><button class="linkbtn" data-delete-task="'+esc(item.id)+'" aria-label="Remove task '+esc(item.text)+'">Remove</button></div></li>').join('');
 const active=todoState.mode==='todo'&&todoState.activeListId===todoSelected;
 $('useTodoList').disabled=!list||active||todoBusy;
 $('useTodoList').textContent=active?'This list is on the frame':'Display this list';
 $('todoFrameStatus').textContent=todoState.mode==='todo'?'Current frame mode: To-do List':'Current frame mode: Photo Album';
 const device=snapshot?.device,installed=device?.firmware_version==='todo-touch-1';
 $('todoFirmwareNote').textContent=installed?(device.touch_ready?'Touchscreen software is installed. Tap a checkbox on the frame to check or uncheck a task.':'Touchscreen software is installed, but the touch controller was not detected. Check that this is the touch version of the screen and its touch ribbon is connected.'):'Upload the touchscreen firmware once before using this mode on the frame. Download it below and keep your existing config.h.';
}
async function todoAction(action){
 if(todoBusy)return;
 todoBusy=true;
 try{await action();await reloadTodo();}
 catch(e){notify(e.message,true);try{await reloadTodo();}catch{}}
 finally{todoBusy=false;if(todoState)renderTodo();}
}
function openTodoName(rename){
 if(todoBusy)return;
 $('todoNameTitle').textContent=rename?'Rename list':'New list';
 $('todoName').value=rename?chosenTodo().name:'';
 $('todoNameForm').dataset.rename=rename?'yes':'no';
 $('todoNameDialog').showModal();$('todoName').focus();
}
$('todoMode').onclick=()=>selectMode('todo');
 $('todoNewList').onclick=()=>openTodoName(false);
 $('renameTodoList').onclick=()=>openTodoName(true);
 $('todoNameCancel').onclick=()=>$('todoNameDialog').close();
 $('todoNameForm').onsubmit=async event=>{
 event.preventDefault();
 await todoAction(async()=>{
  const name=$('todoName').value.trim();
  if($('todoNameForm').dataset.rename==='yes')await api('/api/todo/lists/'+todoSelected,{method:'PATCH',body:{name}});
  else {const result=await api('/api/todo/lists',{method:'POST',body:{name}});todoSelected=result.id;}
  $('todoNameDialog').close();
 });
};
$('todoListSelect').onchange=()=>{if(todoBusy)return;todoSelected=$('todoListSelect').value;reloadTodo().catch(e=>notify(e.message,true));};
$('deleteTodoList').onclick=async()=>{
 if(todoBusy||!chosenTodo())return;
 const id=todoSelected;
 if(!await confirmDelete('Delete “'+chosenTodo().name+'”?','This removes this list and all its tasks.'))return;
 await todoAction(async()=>{await api('/api/todo/lists/'+id,{method:'DELETE'});if(todoSelected===id)todoSelected=null;});
};
$('newTaskForm').onsubmit=async event=>{
 event.preventDefault();const listId=todoSelected,value=$('newTaskText').value.trim();if(!value||!listId)return;
 await todoAction(async()=>{await api('/api/todo/items',{method:'POST',body:{listId,text:value}});$('newTaskText').value='';});
};
$('todoTasks').onchange=event=>{
 const input=event.target;if(!input.dataset.checkTask)return;
 const item=todoItems.find(item=>item.id===input.dataset.checkTask);if(!item)return;if(todoBusy){input.checked=item.done;return;}
 input.disabled=true;
 todoAction(()=>api('/api/todo/items/'+item.id,{method:'PATCH',body:{done:input.checked,expectedUpdatedAt:item.updated_at}}));
};
$('todoTasks').onclick=async event=>{
 const button=event.target.closest('button');if(!button||todoBusy)return;
 const item=todoItems.find(item=>item.id===(button.dataset.editTask||button.dataset.deleteTask));if(!item)return;
 if(button.dataset.editTask){editingTask=item;$('todoTaskText').value=item.text;$('todoTaskDialog').showModal();$('todoTaskText').focus();}
 else if(await confirmDelete('Remove task?',item.text))await todoAction(()=>api('/api/todo/items/'+item.id,{method:'DELETE'}));
};
$('todoTaskCancel').onclick=()=>$('todoTaskDialog').close();
$('todoTaskForm').onsubmit=async event=>{
 event.preventDefault();const item=editingTask;
 await todoAction(async()=>{await api('/api/todo/items/'+item.id,{method:'PATCH',body:{text:$('todoTaskText').value.trim(),expectedUpdatedAt:item.updated_at}});$('todoTaskDialog').close();});
};
$('useTodoList').onclick=()=>todoAction(async()=>{await api('/api/settings',{method:'PATCH',body:{mode:'todo',activeListId:todoSelected}});await reload();notify('Your frame will show this list after its next sync.');});

$('downloadTodoFirmware').onclick=async()=>{
 const button=$('downloadTodoFirmware');button.disabled=true;
 try{const response=await FrameAuth.request('/api/firmware.zip');if(!response.ok)throw Error('Could not download the frame update.');const url=URL.createObjectURL(await response.blob()),link=document.createElement('a');link.href=url;link.download='PictureFrame-Todo-Touch.zip';document.body.append(link);link.click();link.remove();setTimeout(()=>URL.revokeObjectURL(url),30000);}
 catch(e){notify(e.message,true);}finally{button.disabled=false;}
};
setInterval(()=>{if(todoHome()&&!todoBusy&&!$('todoNameDialog').open&&!$('todoTaskDialog').open&&!$('confirmDialog').open)reloadTodo().catch(e=>notify(e.message,true));},5000);

reload().catch(e=>{$('loading').textContent=e.message;notify(e.message,true);});setInterval(async()=>{if(busy||!snapshot)return;try{await reload();}catch(e){}},30000);

})();
