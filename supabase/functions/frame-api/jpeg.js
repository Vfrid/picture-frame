const fail=(message,status=400)=>{throw Object.assign(new Error(message),{status});};
export function jpegDimensions(bytes) {
 if(bytes.length<4||bytes[0]!==255||bytes[1]!==216) fail('Upload a JPEG image.');
 let p=2;
 while(p+3<bytes.length){
  if(bytes[p++]!==255) fail('Invalid JPEG structure.');
  while(bytes[p]===255)p++;
  const marker=bytes[p++];
  if(marker===217||marker===218) break;
  if(marker===1||(marker>=208&&marker<=215))continue;
  const len=(bytes[p]<<8)|bytes[p+1];
  if(len<2||p+len>bytes.length)fail('Incomplete JPEG.');
  if(marker===194)fail('Please reselect this image so the website can convert it.');
  if(marker===192){
   if(len<8)fail('Invalid JPEG.');
   const h=(bytes[p+3]<<8)|bytes[p+4],w=(bytes[p+5]<<8)|bytes[p+6];
   if(w<1||h<1||w>800||h>480)fail('Photos must be fitted to 800 × 480.');
   return {w,h};
  }
  p+=len;
 }
 fail('This JPEG format is not supported.');
}

