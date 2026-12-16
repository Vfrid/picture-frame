import test from 'node:test';
import assert from 'node:assert/strict';
import {readFile} from 'node:fs/promises';
import {handle} from '../supabase/functions/frame-api/app.js';
import {jpegDimensions} from '../supabase/functions/frame-api/jpeg.js';
const owner='11111111-1111-4111-8111-111111111111',origin='https://vfrid.github.io',base='https://project.supabase.co/functions/v1/frame-api';
const image=await readFile(new URL('./fixtures/baseline.jpg',import.meta.url));
function setup(){
 const tables={frame_members:[{user_id:owner}],albums:[],photos:[],settings:[{id:1,active_album_id:null,interval_seconds:300}],device_status:[]},objects=new Map();
 const env={SUPABASE_URL:'https://project.supabase.co',SUPABASE_ANON_KEY:'public-test-key',SUPABASE_SERVICE_ROLE_KEY:'server-test-key',FRAME_TOKEN:'test-frame-key-at-least-32-characters',SITE_ORIGIN:origin};
 const response=(body,status=200)=>new Response(JSON.stringify(body),{status,headers:{'content-type':'application/json'}});
 const fetcher=async(input,init={})=>{
  const url=new URL(input),path=url.pathname,h=new Headers(init.headers),method=init.method||'GET';
  if(path==='/auth/v1/user')return h.get('authorization')==='Bearer user-session'?response({id:owner}):response({error:'expired'},401);
  assert.equal(h.get('apikey'),env.SUPABASE_SERVICE_ROLE_KEY,'database and storage use server-only key');
  let body=init.body;if(typeof body==='string')body=JSON.parse(body);
  if(path==='/rest/v1/rpc/reorder_photo'){const p=tables.photos.find(p=>p.id===body.p_photo_id),list=tables.photos.filter(v=>v.album_id===p.album_id).sort((a,b)=>a.position-b.position||a.id.localeCompare(b.id)),i=list.indexOf(p),j=i+body.p_direction;if(j>=0&&j<list.length){[list[i],list[j]]=[list[j],list[i]];list.forEach((p,n)=>p.position=n);}return response(null);}
  if(path.startsWith('/rest/v1/')){
   const table=path.slice('/rest/v1/'.length),all=tables[table];assert.ok(all,'known table');
   const matches=row=>[...url.searchParams].filter(([k])=>!['select','order'].includes(k)).every(([k,v])=>v==='is.null'?row[k]==null:v.startsWith('eq.')?String(row[k])===v.slice(3):false);
   let found=all.filter(matches);
   if(method==='POST'){const records=Array.isArray(body)?body:[body];for(const record of records){const old=all.find(x=>record.id!==undefined?x.id===record.id:record.user_id&&x.user_id===record.user_id);if(old)Object.assign(old,record);else all.push({...record,created_at:record.created_at||new Date().toISOString()});}return response(records);}
   if(method==='PATCH'){found.forEach(r=>Object.assign(r,body));return response(found);}
   if(method==='DELETE'){tables[table]=all.filter(r=>!matches(r));if(table==='albums')for(const row of found){tables.photos=tables.photos.filter(p=>p.album_id!==row.id);if(tables.settings[0].active_album_id===row.id)tables.settings[0].active_album_id=null;}return response(found);}
   const order=url.searchParams.get('order');if(order){const keys=order.split(',').map(x=>x.split('.')[0]);found.sort((a,b)=>{for(const k of keys){if(a[k]<b[k])return -1;if(a[k]>b[k])return 1;}return 0;});}
   const select=url.searchParams.get('select');if(select&&select!=='*')found=found.map(r=>Object.fromEntries(select.split(',').map(k=>[k,r[k]])));return response(found);
  }
  if(path==='/storage/v1/object/sign/frame-photos')return response(body.paths.map(p=>({path:p,signedURL:'/object/sign/frame-photos/'+p+'?token=temporary-test-token'})));
  if(path==='/storage/v1/object/frame-photos'&&method==='DELETE'){body.prefixes.forEach(p=>objects.delete(p));return response([]);}
  if(path.startsWith('/storage/v1/object/authenticated/frame-photos/')){const key=path.split('/').at(-1);return new Response(objects.get(key),{headers:{'content-length':String(objects.get(key).length)}});}
  if(path.startsWith('/storage/v1/object/frame-photos/')&&method==='POST'){objects.set(path.split('/').at(-1),new Uint8Array(body));return response({ok:true});}
  throw Error('Unexpected provider call: '+path);
 };
 async function req(path,method='GET',body,auth='user-session',headers={}){
  const h={...headers};if(auth)h.authorization='Bearer '+auth;if(auth==='user-session'&&!h.origin)h.origin=origin;
  if(body&&!Buffer.isBuffer(body)){h['content-type']='application/json';body=JSON.stringify(body);}
  return handle(new Request(base+path,{method,headers:h,body}),env,fetcher);
 }
 return{env,tables,objects,req,fetcher};
}
test('JWT verification, explicit membership, device separation and CORS',async()=>{
 const {req,tables,env}=setup();assert.equal((await req('/api/state','GET',undefined,null)).status,401);
 assert.equal((await req('/api/state','GET',undefined,'expired-session')).status,401);
 assert.equal((await req('/api/state','GET',undefined,env.FRAME_TOKEN)).status,401);
 assert.equal((await req('/frame.jpg','GET',undefined,'user-session')).status,401);
 assert.equal((await req('/api/state','GET',undefined,'user-session',{origin:'https://evil.test'})).status,403);
 assert.equal((await req('/api/state','OPTIONS',undefined,null,{origin})).status,204);
 tables.frame_members=[];assert.equal((await req('/api/state')).status,403);
});
test('albums, normalized upload, signed previews, ordering, settings and conditional feed',async()=>{
 const {req,tables,env,objects}=setup();let s=await(await req('/api/state')).json();assert.equal(s.albums.length,0);assert.equal(s.intervalSeconds,300);
 const a=await(await req('/api/albums','POST',{name:'Together'})).json();assert.ok(a.id);
 const p1=await(await req('/api/photos?album='+a.id+'&name=one.jpg','POST',image)).json();const p2=await(await req('/api/photos?album='+a.id+'&name=two.jpg','POST',image)).json();
 assert.equal((await req('/api/photos/'+p2.id,'PATCH',{direction:-1})).status,200);
 const list=await(await req('/api/photos?album='+a.id)).json();assert.equal(list[0].id,p2.id);assert.match(list[0].url,/\/storage\/v1\/object\/sign\//);
 const f=await req('/frame.jpg','GET',undefined,env.FRAME_TOKEN);assert.equal(f.status,200);assert.deepEqual(Buffer.from(await f.arrayBuffer()),image);assert.ok(tables.device_status[0].last_seen);
 const unchanged=await req('/frame.jpg','GET',undefined,env.FRAME_TOKEN,{'if-none-match':f.headers.get('etag')});assert.ok([200,304].includes(unchanged.status));
 assert.equal((await req('/api/settings','PATCH',{intervalSeconds:60})).status,200);assert.equal(tables.settings[0].interval_seconds,60);
 assert.equal((await req('/api/settings','PATCH',{intervalSeconds:0})).status,400);
 assert.equal((await req('/api/albums/'+a.id,'PATCH',{name:'Renamed'})).status,200);
 assert.equal((await req('/api/photos/'+p1.id,'DELETE')).status,200);
 assert.equal((await req('/api/albums/'+a.id,'DELETE')).status,200);assert.equal(objects.size,0);assert.equal(tables.settings[0].active_album_id,null);
 assert.equal((await req('/frame.jpg','GET',undefined,env.FRAME_TOKEN)).status,404);
});
test('progressive JPEGs and invalid uploads are rejected before storage',async()=>{
 assert.deepEqual(jpegDimensions(image),{w:800,h:480});assert.throws(()=>jpegDimensions(new Uint8Array([1,2,3])),/JPEG/);
 const progressive=await readFile(new URL('./fixtures/progressive.jpg',import.meta.url));assert.throws(()=>jpegDimensions(progressive),/reselect/);
 const {req,objects}=setup(),a=await(await req('/api/albums','POST',{name:'Test'})).json();assert.equal((await req('/api/photos?album='+a.id,'POST',progressive)).status,400);assert.equal(objects.size,0);
});
test('firmware ZIP is authenticated and contains private key only in configured download',async()=>{
 const {req,env}=setup();assert.equal((await req('/api/firmware.zip','GET',undefined,null)).status,401);const r=await req('/api/firmware.zip');assert.equal(r.status,200);const bytes=new Uint8Array(await r.arrayBuffer());assert.equal(new DataView(bytes.buffer).getUint32(0,true),0x04034b50);const text=new TextDecoder().decode(bytes);assert.match(text,/PHOTO_REFRESH_MS = 15000/);assert.ok(text.includes(env.FRAME_TOKEN));assert.ok(text.includes(base+'/frame.jpg'));assert.ok(!text.includes('OAI-Sites-Authorization'));
});
test('GitHub Pages paths, session bootstrap, image cache and database isolation are configured',async()=>{
 const html=await readFile(new URL('../docs/index.html',import.meta.url),'utf8'),js=await readFile(new URL('../docs/app.js',import.meta.url),'utf8'),auth=await readFile(new URL('../docs/auth.js',import.meta.url),'utf8'),sql=await readFile(new URL('../supabase/migrations/202612160001_frame.sql',import.meta.url),'utf8');
 assert.match(html,/\.\/config.js/);assert.ok(!html.includes('href="/style.css"'));assert.ok(!html.includes('ChatGPT'));new Function(js);new Function(auth);assert.match(js,/await FrameAuth.ready/);assert.match(js,/photoUrl\(p\)/);assert.ok(!js.includes('/images/'));assert.match(sql,/revoke all on public.frame_members/);assert.equal((sql.match(/enable row level security/g)||[]).length,5);assert.match(sql,/false,1048576/);
});
