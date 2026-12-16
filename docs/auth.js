(function(){
 const config=window.FRAME_CONFIG||{},base=(config.supabaseUrl||'').replace(/\/$/,''),key=config.publishableKey||'';
 const storageKey='our-frame-session:'+base;
 const login=document.getElementById('signIn'),shell=document.querySelector('.shell'),error=document.getElementById('loginError');
 let session=null,resolveReady,refreshPromise;
 const ready=new Promise(resolve=>resolveReady=resolve);
 function save(value){session=value;if(value)localStorage.setItem(storageKey,JSON.stringify(value));else localStorage.removeItem(storageKey);}
 async function tokenCall(body,grant){
  const response=await fetch(base+'/auth/v1/token?grant_type='+grant,{method:'POST',headers:{apikey:key,'content-type':'application/json'},body:JSON.stringify(body)});
  const data=await response.json();if(!response.ok)throw Error(data.msg||data.error_description||data.message||'Sign-in failed. Check your email and password.');
  data.expires_at=Date.now()+(data.expires_in||3600)*1000;save(data);return data;
 }
 async function accessToken(){
  if(!session)throw Error('Please sign in.');
  if(session.expires_at<Date.now()+60000){
   if(!refreshPromise)refreshPromise=tokenCall({refresh_token:session.refresh_token},'refresh_token').finally(()=>refreshPromise=null);
   await refreshPromise;
  }
  return session.access_token;
 }
 function showApp(){login.classList.add('hidden');shell.classList.remove('hidden');resolveReady();}
 async function request(path,options={}){const headers=new Headers(options.headers||{});headers.set('authorization','Bearer '+await accessToken());headers.set('apikey',key);const response=await fetch(base+'/functions/v1/frame-api'+path,{...options,headers});return response;}
 async function signOut(){try{if(session)await fetch(base+'/auth/v1/logout',{method:'POST',headers:{apikey:key,authorization:'Bearer '+session.access_token}});}catch{}save(null);location.reload();}
 window.FrameAuth={ready,request,signOut};
 document.getElementById('loginForm').onsubmit=async event=>{
  event.preventDefault();const button=document.getElementById('loginSubmit');button.disabled=true;error.textContent='';
  try{if(!base||base.includes('YOUR_PROJECT')||key.startsWith('YOUR_'))throw Error('Add your public Supabase settings to docs/config.js first.');
   await tokenCall({email:document.getElementById('loginEmail').value.trim(),password:document.getElementById('loginPassword').value},'password');document.getElementById('loginPassword').value='';showApp();
  }catch(e){error.textContent=e.message;}finally{button.disabled=false;}
 };
 try{session=JSON.parse(localStorage.getItem(storageKey)||'null');}catch{save(null);}
 if(session)accessToken().then(showApp).catch(()=>{save(null);error.textContent='Please sign in again.';});
})();
