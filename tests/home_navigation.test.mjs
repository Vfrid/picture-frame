import fs from 'node:fs';
import vm from 'node:vm';
import assert from 'node:assert/strict';
import test from 'node:test';
const html=fs.readFileSync(new URL('../docs/index.html',import.meta.url),'utf8'),js=fs.readFileSync(new URL('../docs/app.js',import.meta.url),'utf8');
function setup(albums,mode='photo'){
 const nodes=new Map([...html.matchAll(/id="([^"]+)"/g)].map(m=>{
  const classes=new Set((html.slice(0,m.index).split('<').pop().match(/class="([^"]+)"/)?.[1]||'').split(' '));
  const element={dataset:{},classList:{add:x=>classes.add(x),remove:x=>classes.delete(x),toggle:(x,v)=>v?classes.add(x):classes.delete(x),contains:x=>classes.has(x)},attrs:{},setAttribute(k,v){this.attrs[k]=v},removeAttribute(k){delete this.attrs[k]},addEventListener(){},showModal(){this.open=true},close(){this.open=false},focus(){},innerHTML:'',textContent:''};return[m[1],element];
 }));
 let poll,requests=[],todos={lists:[],mode,activeListId:null},tasks={};const lists={a:[{id:'p1',name:'First',url:'first.jpg'},{id:'p2',name:'Second',url:'second.jpg'}],b:[]};
 const context={console,Headers,Blob,ArrayBuffer,setTimeout(){},clearTimeout(){},setInterval(fn){poll=fn},document:{getElementById(id){assert(nodes.has(id),'Missing element '+id);return nodes.get(id)}},FrameAuth:{ready:Promise.resolve(),signOut(){},async request(path,options={}){requests.push([path,options.method||'GET']);let data;if(path==='/api/todo')data=todos;else if(path.startsWith('/api/todo/items?'))data=tasks[new URLSearchParams(path.split('?')[1]).get('list')]||[];else if(path==='/api/todo/lists'){const body=JSON.parse(options.body),id='todo'+todos.lists.length;todos.lists.push({id,name:body.name,item_count:0,done_count:0,updated_at:new Date().toISOString()});tasks[id]=[];if(!todos.activeListId)todos.activeListId=id;data={id};}else if(path==='/api/todo/items'){const b=JSON.parse(options.body),id='task'+tasks[b.listId].length;tasks[b.listId].push({id,text:b.text,done:false,updated_at:'2026-12-17T22:00:00Z'});data={id};}else if(path.startsWith('/api/todo/items/')){const item=Object.values(tasks).flat().find(item=>item.id===path.split('/').at(-1)),b=JSON.parse(options.body);Object.assign(item,b,{updated_at:'2026-12-17T22:00:01Z'});data={ok:true};}else if(path==='/api/settings'){const b=JSON.parse(options.body);todos.mode=b.mode;todos.activeListId=b.activeListId||todos.activeListId;data={ok:true};}else if(path==='/api/state')data={albums,activeAlbumId:albums[0]?.id||null,intervalSeconds:300,device:null,mode:todos.mode};else if(path.startsWith('/api/photos?'))data=lists[new URLSearchParams(path.split('?')[1]).get('album')]||[];else if(path==='/api/albums'){const id='c';albums.push({id,name:JSON.parse(options.body).name,photo_count:0,updated_at:new Date().toISOString()});data={id};}else throw Error('Unexpected request '+path);return{status:200,ok:true,json:async()=>structuredClone(data)};}}};
 return {nodes,lists,requests,context,todos,tasks,poll:()=>poll(),start:()=>vm.runInNewContext(js,context)};
}
const flush=()=>new Promise(setImmediate);
test('album home, covers, navigation, modes and shared updates',async()=>{
 const albums=[{id:'a',name:'Weekends <3',photo_count:2,updated_at:'2026-12-17T21:00:00Z'},{id:'b',name:'Empty album',photo_count:0,updated_at:null}];
 const s=setup(albums),n=id=>s.nodes.get(id);await s.start();await flush();
 assert(!n('albumHome').classList.contains('hidden'));assert(n('workspace').classList.contains('hidden'));
 assert.match(n('albumCards').innerHTML,/Weekends &lt;3/);assert.match(n('albumCards').innerHTML,/first.jpg/);assert.match(n('albumCards').innerHTML,/No photos yet/);assert.match(n('albumCards').innerHTML,/not recorded yet/);
 await n('albumCards').onclick({target:{closest:()=>({dataset:{album:'a'}})}});await flush();
 assert.equal(n('albumTitle').textContent,'Weekends <3');assert(!n('workspace').classList.contains('hidden'));
 n('backToAlbums').onclick();assert(!n('albumHome').classList.contains('hidden'));
 n('modesTab').onclick();assert(!n('modesPage').classList.contains('hidden'));assert(n('albumHome').classList.contains('hidden'));assert.equal(n('modesTab').attrs['aria-current'],'page');
 await n('photoAlbumMode').onclick();await flush();assert(!n('albumHome').classList.contains('hidden'));
 s.lists.a.reverse();albums[0].updated_at='2026-12-17T22:00:00Z';await s.poll();await flush();assert.match(n('albumCards').innerHTML,/second.jpg/);
 n('newAlbumHome').onclick();assert(n('nameDialog').open);n('albumName').value='New shared album';await n('nameForm').onsubmit({preventDefault(){}});await flush();assert.equal(n('albumTitle').textContent,'New shared album');assert(!n('workspace').classList.contains('hidden'));
 n('backToAlbums').onclick();assert.match(n('albumCards').innerHTML,/New shared album/);
 assert(!s.requests.some(([path])=>path==='/api/settings'));
 const empty=setup([]);await empty.start();await flush();assert.match(empty.nodes.get('albumCards').innerHTML,/No albums yet/);
 console.log('PASS: startup, album cards, first cover, escaping, empty albums, dates, opening an album, back navigation, mode switching, shared update polling, new album creation, and no device setting mutations');
});

test('named to-do lists can be created, switched, edited and displayed',async()=>{
 const s=setup([]),n=id=>s.nodes.get(id);await s.start();await flush();
 await n('todoMode').onclick();await flush();assert(!n('todoPage').classList.contains('hidden'));assert(n('albumHome').classList.contains('hidden'));
 n('todoNewList').onclick();n('todoName').value='Shared chores';await n('todoNameForm').onsubmit({preventDefault(){}});await flush();assert.equal(n('todoTitle').textContent,'Shared chores');
 n('newTaskText').value='Water plants <3';await n('newTaskForm').onsubmit({preventDefault(){}});await flush();assert.match(n('todoTasks').innerHTML,/Water plants &lt;3/);
 n('todoTasks').onchange({target:{dataset:{checkTask:'task0'},checked:true}});await flush();assert.equal(s.tasks.todo0[0].done,true);
 await n('useTodoList').onclick();await flush();assert.equal(s.todos.mode,'todo');assert.equal(s.todos.activeListId,'todo0');
 n('todoNewList').onclick();n('todoName').value='Shopping';await n('todoNameForm').onsubmit({preventDefault(){}});await flush();assert.equal(n('todoTitle').textContent,'Shopping');
 n('todoListSelect').value='todo0';n('todoListSelect').onchange();await flush();assert.equal(n('todoTitle').textContent,'Shared chores');
 n('renameTodoList').onclick();assert.equal(n('todoName').value,'Shared chores');n('todoNameCancel').onclick();
 n('modesTab').onclick();assert(n('todoPage').classList.contains('hidden'));assert(!n('modesPage').classList.contains('hidden'));
});

test('Home follows the saved mode and both mode choices are equal',async()=>{
 const s=setup([], 'todo'),n=id=>s.nodes.get(id);await s.start();await flush();
 assert(!n('todoPage').classList.contains('hidden'));assert(n('albumHome').classList.contains('hidden'));
 n('modesTab').onclick();await n('photoAlbumMode').onclick();await flush();
 assert(!n('albumHome').classList.contains('hidden'));assert(n('todoPage').classList.contains('hidden'));
 await n('todoMode').onclick();await flush();n('modesTab').onclick();n('homeTab').onclick();await flush();
 assert(!n('todoPage').classList.contains('hidden'));assert.equal(s.todos.mode,'todo');
});
