from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
root=Path(__file__).resolve().parents[1]/'firmware/AlbumPhotoFrame'
codes=list(range(32,127))+list(range(160,256))+list(range(1024,1280))
out=['#pragma once','#include <stdint.h>','// Rasterized from DejaVu; see FONT_LICENSE.txt. Four-bit antialiasing.','struct FrameGlyph {uint16_t code;uint32_t offset;uint8_t width,height,advance;int8_t left,top;};','struct FrameFont {const FrameGlyph *glyphs;const uint8_t *data;int count,ascent,height;};']
for name,size,family in [('body',18,'DejaVuSans'),('title',30,'DejaVuSerif'),('small',12,'DejaVuSans')]:
 font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/'+family+'.ttf',size)
 data=[];glyphs=[]
 for code in codes:
  ch=chr(code);left,top,right,bottom=font.getbbox(ch,anchor='ls');w,h=right-left,bottom-top
  im=Image.new('L',(max(w,1),max(h,1)));ImageDraw.Draw(im).text((-left,-top),ch,font=font,fill=255,anchor='ls')
  values=[round(v/17) for v in im.getdata()] if w*h else []
  offset=len(data)
  for i in range(0,len(values),2):data.append((values[i]<<4)|(values[i+1] if i+1<len(values) else 0))
  glyphs.append('{'+','.join(map(str,[code,offset,w,h,round(font.getlength(ch)),left,top]))+'}')
 out.append('static const uint8_t frame_font_'+name+'_data[]={'+','.join(map(str,data))+'};')
 out.append('static const FrameGlyph frame_font_'+name+'_glyphs[]={'+','.join(glyphs)+'};')
 ascent,descent=font.getmetrics()
 out.append('static const FrameFont frame_font_'+name+'={frame_font_'+name+'_glyphs,frame_font_'+name+'_data,'+str(len(codes))+','+str(ascent)+','+str(ascent+descent)+'};')
(root/'frame_fonts.h').write_text('\n'.join(out)+'\n')
(root/'FONT_LICENSE.txt').write_text(Path('/usr/share/doc/fonts-dejavu-core/copyright').read_text().split('Files: debian/*')[0])
print('Font header generated:',(root/'frame_fonts.h').stat().st_size,'bytes source')
