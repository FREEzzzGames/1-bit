"""Generate native strict bitonal assets from authorized original game stills.
No rescaling in firmware. All 30 inspection views derive from hi-res images."""
from pathlib import Path
import base64,json,re
from PIL import Image,ImageOps,ImageFilter,ImageDraw,ImageFont
import numpy as np
B=Path(__file__).resolve().parents[1];A=B/'assets';O=B/'firmware/Abyss'
C=json.loads((A/'hotspots.json').read_text())
def tone(im,w,h):
 im=ImageOps.fit(im.convert('L'),(w,h),Image.Resampling.LANCZOS)
 im=ImageOps.autocontrast(im,cutoff=(.6,.6)).filter(ImageFilter.UnsharpMask(radius=.65,percent=65,threshold=3))
 a=np.asarray(im,dtype=np.float32)/255
 # lift mid-tones slightly, retain large deep shadow areas; full one-bit output.
 a=np.power(a,.82)*255
 a=np.clip(a,0,255).astype('uint8')
 return Image.fromarray(a).convert('1',dither=Image.Dither.FLOYDSTEINBERG).convert('L')
def packed(p):
 data=np.packbits(np.asarray(p)>0,axis=1).tobytes()
 return base64.b64encode(data).decode('ascii')
def emit(f,n,s):
 f.write(f'static const char {n}[] PROGMEM =\n')
 for i in range(0,len(s),96):f.write('"'+s[i:i+96]+'"\n')
 f.write(';\n')
frames=[];detail=[];profiles=[]
for j in range(16):
 p=Image.open(A/f'abyss-scene-{j+1:02d}.png').convert('L')
 # Exact 9:16 asset, then capture close-up crops from the original high-res image.
 p=ImageOps.fit(p,(540,960),Image.Resampling.LANCZOS)
 frame=Image.open(A/f'abyss-frame-{j+1:02d}.png').convert('L');assert frame.size==(135,240) and set(frame.get_flattened_data())=={0,255};frames.append(frame)
 frame.save(A/f'frame{j}.png')
 for x,y in C['clues'][j]:
  # Crop at the true optical resolution, not pixel-upscaling from the display.
  cx=x*4;cy=y*4;cw=306;ch=256
  l=max(0,min(540-cw,int(cx-cw/2)));t=max(0,min(960-ch,int(cy-ch/2)))
  d=tone(p.crop((l,t,l+cw,t+ch)),135,112);detail.append(d)
  d.save(A/f'close{j}-{len(detail)%3}.png')
# file portraits are crops from the corresponding original photograph, for visual identification.
for scene,x,y,w,h in C['profiles']:
 p=ImageOps.fit(Image.open(A/f'abyss-scene-{scene+1:02d}.png').convert('L'),(540,960),Image.Resampling.LANCZOS)
 l=max(0,min(540-w,int(x*4-w/2)));t=max(0,min(960-h,int(y*4-h/2)))
 profiles.append(tone(p.crop((l,t,l+w,t+h)),80,92))
with (O/'Art.h').open('w') as f:
 f.write('#pragma once\n#include <Arduino.h>\nstatic const int ART_W=135,ART_H=240,DETAIL_W=135,DETAIL_H=112,PROFILE_W=80,PROFILE_H=92;\n')
 for i,p in enumerate(frames):emit(f,f'art{i}',packed(p))
 f.write('static const char* const artFrames[]={'+','.join(f'art{i}' for i in range(16))+'};\n#include "DetailArt.h"\n#include "ProfileArt.h"\n')
for chunk in range(2):
 with (O/f'DetailArt{chunk}.h').open('w') as f:
  f.write('#pragma once\n#include <Arduino.h>\n')
  for i in range(chunk*24,(chunk+1)*24):emit(f,f'detail{i}',packed(detail[i]))
with (O/'DetailArt.h').open('w') as f:
 f.write('#pragma once\n#include "DetailArt0.h"\n#include "DetailArt1.h"\n')
 f.write('static const char* const detailFrames[]={'+','.join(f'detail{i}' for i in range(48))+'};\n')
with (O/'ProfileArt.h').open('w') as f:
 f.write('#pragma once\n#include <Arduino.h>\n')
 for i,p in enumerate(profiles):emit(f,f'profile{i}',packed(p))
 f.write('static const char* const profileFrames[]={'+','.join(f'profile{i}' for i in range(9))+'};\n')
# sharper, thinner bitmap typography; retain full Cyrillic alphabet.
font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf',10)
codes=list(range(32,127))+list(range(0x410,0x430))+[0x401,0xC4,0xD6,0xDC]
with (O/'Font.h').open('w') as f:
 f.write('#pragma once\n#include <Arduino.h>\nstatic const uint8_t glyphs[][11] PROGMEM={\n')
 for c in codes:
  p=Image.new('L',(6,11),0);ImageDraw.Draw(p).text((0,9),chr(c),font=font,anchor='ls',fill=255)
  bits=np.asarray(p)>=95
  r=[sum(int(b)<<(5-i) for i,b in enumerate(row)) for row in bits]
  f.write('{'+','.join(map(str,r))+'},\n')
 f.write('};\n')
# Native contact sheet (no spoilers outside art).
sheet=Image.new('L',(135*4,240*4),0)
for i,p in enumerate(frames):sheet.paste(p,((i%4)*135,(i//4)*240))
sheet.resize((1080,1920),Image.Resampling.NEAREST).save(B/'preview-real-scenes.png')
