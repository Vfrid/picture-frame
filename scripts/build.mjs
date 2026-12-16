import {readdir,readFile,writeFile} from 'node:fs/promises';
const root=new URL('../',import.meta.url),dir=new URL('firmware/AlbumPhotoFrame/',root),files=[];
for(const name of(await readdir(dir)).sort()){
 if(name==='config.h'||name==='config.example.h')continue;
 if(!/\.(ino|h|cpp|md|txt)$/.test(name)&&name!=='LICENSE')continue;
 files.push(['AlbumPhotoFrame/'+name,(await readFile(new URL(name,dir))).toString('base64')]);
}
await writeFile(new URL('supabase/functions/frame-api/firmware.generated.js',root),'// Generated from firmware/AlbumPhotoFrame by npm run build.\nexport const FIRMWARE = '+JSON.stringify(files)+';\n');
console.log('Prepared frame download from firmware source.');
