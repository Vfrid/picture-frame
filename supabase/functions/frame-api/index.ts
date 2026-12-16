import {handle} from './app.js';
Deno.serve((request: Request)=>handle(request,Object.fromEntries([
 'SUPABASE_URL','SUPABASE_ANON_KEY','SUPABASE_SERVICE_ROLE_KEY','FRAME_TOKEN','SITE_ORIGIN'
].map(key=>[key,Deno.env.get(key)||'']))));
