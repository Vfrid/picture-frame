import {todoRoute} from './todo.js';
import {jpegDimensions} from './jpeg.js';
import {zipStore} from './zip.js';
import {firmwareEntries} from './firmware.generated.js';
const json=(value,status=200)=>new Response(JSON.stringify(value),{status,headers:{'content-type':'application/json','cache-control':'no-store'}});
const fail=(message,status=400)=>{throw Object.assign(new Error(message),{status});};
const validId=id=>{if(typeof id!=='string'||!/^[a-f0-9-]{36}$/.test(id))fail('Invalid identifier.');return id;};
const nameOf=(value,max=100)=>{if(typeof value!=='string'||!value.trim()||value.trim().length>max)fail('Choose a valid name.');return value.trim();};
async function equal(a,b){const [x,y]=await Promise.all([a,b].map(s=>crypto.subtle.digest('SHA-256',new TextEncoder().encode(s))));let n=0;const l=new Uint8Array(x),r=new Uint8Array(y);for(let i=0;i<32;i++)n|=l[i]^r[i];return n===0;}
function services(env,fetcher){
 const root=env.SUPABASE_URL.replace(/\/$/,''),headers={apikey:env.SUPABASE_SERVICE_ROLE_KEY,authorization:'Bearer '+env.SUPABASE_SERVICE_ROLE_KEY};
 async function call(path,method='GET',body,extra={}){
  const h={...headers,...extra};if(body!==undefined&&!(body instanceof Uint8Array)){h['content-type']='application/json';body=JSON.stringify(body);}
  const r=await fetcher(root+path,{method,headers:h,body});if(!r.ok){console.error('Storage/database request failed',r.status,path.split('?')[0]);fail('Could not complete this request. Please try again.',503);}return r;
 }
 async function db(table,query={},method='GET',body){const q=new URLSearchParams(query);const r=await call('/rest/v1/'+table+'?'+q,method,body,{Prefer:method==='POST'?'return=representation,resolution=merge-duplicates':'return=representation'});return r.status===204?[]:r.json();}
 async function removeObjects(keys){if(keys.length)await call('/storage/v1/object/frame-photos','DELETE',{prefixes:keys});}
 return{root,call,db,removeObjects};
}
export async function handle(request,env,fetcher=fetch){
 const origin=request.headers.get('origin'),allowed=env.SITE_ORIGIN;
 const cors={'access-control-allow-origin':allowed||'null','access-control-allow-headers':'authorization,apikey,content-type,if-none-match','access-control-allow-methods':'GET,POST,PATCH,DELETE,OPTIONS','access-control-expose-headers':'etag,content-disposition','vary':'Origin'};
 const finish=response=>{const h=new Headers(response.headers);for(const [k,v]of Object.entries(cors))h.set(k,v);h.set('x-content-type-options','nosniff');return new Response(response.body,{status:response.status,headers:h});};
 try{
  if(origin&&origin!==allowed)return finish(json({error:'This website origin is not allowed.'},403));
  if(request.method==='OPTIONS')return finish(new Response(null,{status:204}));
  if(!env.SUPABASE_URL||!env.SUPABASE_SERVICE_ROLE_KEY)fail('Backend setup is incomplete.',503);
  const {db,call,root,removeObjects}=services(env,fetcher),url=new URL(request.url),method=request.method;
  const path=url.pathname.replace(/^.*\/frame-api/,'')||'/';
  const authorization=request.headers.get('authorization')||'';
  if(path.startsWith('/device/')){
   if(!env.FRAME_TOKEN||env.FRAME_TOKEN.length<32||!await equal(authorization,'Bearer '+env.FRAME_TOKEN))fail('Invalid frame key.',401);
   return finish(json(await todoRoute({request,path,db,call,device:true})));
  }
  if(path==='/frame.jpg'&&method==='GET'){
   if(!env.FRAME_TOKEN||env.FRAME_TOKEN.length<32||!await equal(authorization,'Bearer '+env.FRAME_TOKEN))fail('Invalid frame key.',401);
   const settings=(await db('settings',{id:'eq.1',select:'*'}))[0];
   const photos=settings?.active_album_id?await db('photos',{album_id:'eq.'+settings.active_album_id,select:'*',order:'position.asc,id.asc'}):[];
   if(!photos.length)fail('The active album has no photos.',404);
   const photo=photos[Math.floor(Date.now()/1000/(settings.interval_seconds||300))%photos.length];
   await db('device_status',{},'POST',{id:1,last_seen:new Date().toISOString(),photo_id:photo.id});
   const etag='"'+photo.id+'"';if(request.headers.get('if-none-match')===etag)return finish(new Response(null,{status:304,headers:{etag,'cache-control':'no-store'}}));
   const object=await call('/storage/v1/object/authenticated/frame-photos/'+photo.object_key);
   return finish(new Response(object.body,{headers:{'content-type':'image/jpeg',...(object.headers.has('content-length')?{'content-length':object.headers.get('content-length')}:{}),'cache-control':'no-store',etag}}));
  }
  // Verify the user token with Auth, then separately enforce the frame allowlist.
  if(!authorization.startsWith('Bearer '))fail('Please sign in.',401);
  const userResponse=await fetcher(root+'/auth/v1/user',{headers:{apikey:env.SUPABASE_ANON_KEY,authorization}});
  if(!userResponse.ok)fail('Your session expired. Please sign in again.',401);
  const user=await userResponse.json();validId(user.id);
  if(!(await db('frame_members',{user_id:'eq.'+user.id,select:'user_id'})).length)fail('This account has not been added to the frame. Complete the membership step in SETUP.md.',403);
  if(Number(request.headers.get('content-length')||0)>1500000)fail('Upload is too large.',413);
  if(path.startsWith('/api/todo'))return finish(json(await todoRoute({request,path,db,call})));
  if(path==='/api/state'&&method==='GET'){
   const [albums,settings,device,counts]=await Promise.all([db('albums',{select:'*',order:'created_at.asc,id.asc'}),db('settings',{id:'eq.1',select:'*'}),db('device_status',{id:'eq.1',select:'*'}),db('photos',{select:'album_id'})]);
   return finish(json({albums:albums.map(a=>({...a,photo_count:counts.filter(p=>p.album_id===a.id).length})),activeAlbumId:settings[0]?.active_album_id||null,intervalSeconds:settings[0]?.interval_seconds||300,device:device[0]||null,mode:settings[0]?.mode||'photo',activeListId:settings[0]?.active_list_id||null}));
  }
  if(path==='/api/albums'&&method==='POST'){
   const b=await request.json(),id=crypto.randomUUID();await db('albums',{},'POST',{id,name:nameOf(b.name)});await db('settings',{id:'eq.1',active_album_id:'is.null'},'PATCH',{active_album_id:id});return finish(json({id},201));
  }
  const albumMatch=path.match(/^\/api\/albums\/([^/]+)$/);
  if(albumMatch){
   const id=validId(albumMatch[1]);if(!(await db('albums',{id:'eq.'+id,select:'id'})).length)fail('Album not found.',404);
   if(method==='PATCH'){const b=await request.json();await db('albums',{id:'eq.'+id},'PATCH',{name:nameOf(b.name)});return finish(json({ok:true}));}
   if(method==='DELETE'){const photos=await db('photos',{album_id:'eq.'+id,select:'object_key'});await db('albums',{id:'eq.'+id},'DELETE');await removeObjects(photos.map(p=>p.object_key));return finish(json({ok:true}));}
  }
  if(path==='/api/photos'&&method==='GET'){
   const album=validId(url.searchParams.get('album'));
   const photos=await db('photos',{album_id:'eq.'+album,select:'id,album_id,name,position,object_key',order:'position.asc,id.asc'});
   if(!photos.length)return finish(json([]));
   const signed=await(await call('/storage/v1/object/sign/frame-photos','POST',{expiresIn:3600,paths:photos.map(p=>p.object_key)})).json();
   return finish(json(photos.map((p,i)=>{const path=signed[i]?.signedURL||signed[i]?.signedUrl;if(!path)fail('Photo preview unavailable.',503);return{id:p.id,album_id:p.album_id,name:p.name,position:p.position,url:path.startsWith('http')?path:path.startsWith('/storage/v1')?root+path:root+'/storage/v1'+path};})));
  }
  if(path==='/api/photos'&&method==='POST'){
   const album=validId(url.searchParams.get('album')),name=nameOf(url.searchParams.get('name')||'Photo',160);
   if(!(await db('albums',{id:'eq.'+album,select:'id'})).length)fail('Album not found.',404);
   const bytes=new Uint8Array(await request.arrayBuffer());if(bytes.length>1048576)fail('Converted photo must be under 1 MB.',413);jpegDimensions(bytes);
   const id=crypto.randomUUID(),key=id+'.jpg';await call('/storage/v1/object/frame-photos/'+key,'POST',bytes,{'content-type':'image/jpeg'});
   try{await db('photos',{},'POST',{id,album_id:album,name,object_key:key,position:Date.now()});}catch(e){await removeObjects([key]);throw e;}return finish(json({id},201));
  }
  const photoMatch=path.match(/^\/api\/photos\/([^/]+)$/);
  if(photoMatch){
   const id=validId(photoMatch[1]),photo=(await db('photos',{id:'eq.'+id,select:'*'}))[0];if(!photo)fail('Photo not found.',404);
   if(method==='DELETE'){await db('photos',{id:'eq.'+id},'DELETE');await removeObjects([photo.object_key]);return finish(json({ok:true}));}
   if(method==='PATCH'){
    const b=await request.json();if(![-1,1].includes(b.direction))fail('Invalid move.');
    await call('/rest/v1/rpc/reorder_photo','POST',{p_photo_id:id,p_direction:b.direction});
    return finish(json({ok:true}));
   }
  }
  if(path==='/api/settings'&&method==='PATCH'){
   const b=await request.json(),patch={};
   if(Object.hasOwn(b,'mode')){if(!['photo','todo'].includes(b.mode))fail('Invalid mode.');patch.mode=b.mode;}
   if(Object.hasOwn(b,'activeListId')){if(b.activeListId!==null&&!(await db('todo_lists',{id:'eq.'+validId(b.activeListId),select:'id'})).length)fail('List not found.',404);patch.active_list_id=b.activeListId;}
   if(Object.hasOwn(b,'activeAlbumId')){if(b.activeAlbumId!==null&&!(await db('albums',{id:'eq.'+validId(b.activeAlbumId),select:'id'})).length)fail('Album not found.',404);patch.active_album_id=b.activeAlbumId;}
   if(Object.hasOwn(b,'intervalSeconds')){if(![30,60,300,900,3600].includes(b.intervalSeconds))fail('Choose a supported duration.');patch.interval_seconds=b.intervalSeconds;}
   await db('settings',{id:'eq.1'},'PATCH',patch);return finish(json({ok:true}));
  }
  if(path==='/api/firmware.zip'&&method==='GET'){
   if(!env.FRAME_TOKEN||env.FRAME_TOKEN.length<32)fail('Set the FRAME_TOKEN backend secret first.',503);
   const config='#pragma once\n// Keep this file private. Enter your 2.4 GHz Wi-Fi details below.\nstatic const char WIFI_SSID[] = "YOUR_WIFI_NAME";\nstatic const char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";\nstatic const char PHOTO_URL[] = '+JSON.stringify(root+'/functions/v1/frame-api/frame.jpg')+';\nstatic const char FRAME_TOKEN[] = '+JSON.stringify(env.FRAME_TOKEN)+';\nstatic const unsigned long PHOTO_REFRESH_MS = 15000;\n';
   const entries=(await firmwareEntries()).map(([n,d])=>[n,Uint8Array.from(atob(d),c=>c.charCodeAt(0))]);entries.push(['AlbumPhotoFrame/config.h',new TextEncoder().encode(config)]);
   return finish(new Response(zipStore(entries),{headers:{'content-type':'application/zip','content-disposition':'attachment; filename="AlbumPhotoFrame.zip"','cache-control':'no-store'}}));
  }
  return finish(json({error:'Not found.'},404));
 }catch(e){if(!e.status)console.error('Frame error',e.message);return finish(json({error:e.status?e.message:'Something went wrong. Please try again.'},e.status||500));}
}
