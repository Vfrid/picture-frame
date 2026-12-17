import {readdir,readFile,writeFile} from 'node:fs/promises';
import {gzipSync} from 'node:zlib';
const root=new URL('../',import.meta.url),dir=new URL('firmware/AlbumPhotoFrame/',root),files=[];
for(const name of(await readdir(dir)).sort()){
 if(['config.h','config.example.h','frame_touch.h','TO_DO_MODE.md'].includes(name))continue;
 if(!/\.(ino|h|cpp|md|txt)$/.test(name)&&name!=='LICENSE')continue;
 files.push(['AlbumPhotoFrame/'+name,(await readFile(new URL(name,dir))).toString('base64')]);
}
const compressed=gzipSync(JSON.stringify(files)).toString('base64');
const source=`// Generated from generic firmware source by npm run build. No private config.\nconst payload=${JSON.stringify(compressed)};\nlet cache;\nexport async function firmwareEntries(){\n if(!cache){cache=(async()=>{const bytes=Uint8Array.from(atob(payload),c=>c.charCodeAt(0));const stream=new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'));return JSON.parse(await new Response(stream).text());})();}\n return cache;\n}\n`;
await writeFile(new URL('supabase/functions/frame-api/firmware.generated.js',root),source);
console.log('Prepared compressed display-only frame download.');
