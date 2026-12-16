// Small uncompressed ZIP writer; setup credentials exist only in this response.
function crc32(data){let c=0xffffffff;for(const b of data){c^=b;for(let n=0;n<8;n++)c=(c>>>1)^((c&1)?0xedb88320:0);}return(c^0xffffffff)>>>0;}
export function zipStore(entries){
 const locals=[],central=[];let offset=0,total=0;
 for(const [name,bytes]of entries){
  const file=new TextEncoder().encode(name),crc=crc32(bytes),head=new Uint8Array(30+file.length),v=new DataView(head.buffer);
  v.setUint32(0,0x04034b50,true);v.setUint16(4,20,true);v.setUint16(10,0,true);v.setUint16(12,33,true);v.setUint32(14,crc,true);v.setUint32(18,bytes.length,true);v.setUint32(22,bytes.length,true);v.setUint16(26,file.length,true);head.set(file,30);locals.push(head,bytes);
  const c=new Uint8Array(46+file.length),d=new DataView(c.buffer);d.setUint32(0,0x02014b50,true);d.setUint16(4,20,true);d.setUint16(6,20,true);d.setUint16(14,33,true);d.setUint32(16,crc,true);d.setUint32(20,bytes.length,true);d.setUint32(24,bytes.length,true);d.setUint16(28,file.length,true);d.setUint32(42,offset,true);c.set(file,46);central.push(c);offset+=head.length+bytes.length;
 }
 const cs=central.reduce((n,b)=>n+b.length,0),end=new Uint8Array(22),v=new DataView(end.buffer);v.setUint32(0,0x06054b50,true);v.setUint16(8,entries.length,true);v.setUint16(10,entries.length,true);v.setUint32(12,cs,true);v.setUint32(16,offset,true);
 const out=new Uint8Array(offset+cs+22);for(const b of [...locals,...central,end]){out.set(b,total);total+=b.length;}return out;
}

