# Original pixel-art generator for FREEzzz LAST SIGNAL. No borrowed game assets.
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
import math,random,base64
import numpy as np
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'firmware/LastSignal'
W,H=128,118
FG=245;BG=8
def scene(kind):
 im=Image.new('L',(W,H),12);d=ImageDraw.Draw(im);rng=random.Random(3107+kind*37)
 def ln(points,col=230,w=1):d.line(points,fill=col,width=w)
 def poly(points,col=55,outline=220):d.polygon(points,fill=col,outline=outline)
 def rect(b,col=45,outline=200,w=1):d.rectangle(b,fill=col,outline=outline,width=w)
 def circ(b,col=10,outline=220,w=1):d.ellipse(b,fill=col,outline=outline,width=w)
 def label(x,y,s):d.text((x,y),s,fill=235,font=ImageFont.load_default())
 def room(van=62):
  poly([(0,0),(128,0),(103,22),(25,22)],35,180)
  poly([(0,0),(25,22),(25,78),(0,118)],52,215)
  poly([(128,0),(103,22),(103,78),(128,118)],48,215)
  rect((25,22,103,78),31,170)
  poly([(25,78),(103,78),(128,118),(0,118)],75,210)
  for x in range(-48,180,16):ln([(van,78),(x,118)],150)
  for y in [84,92,104,116]:ln([(0,y),(127,y)],130)
  for y in range(29,78,13):ln([(25,y),(103,y)],48)
  for x in [29,99]:ln([(x,23),(x,76)],100)
  rect((48,11,79,15),215,245)
  for j in range(0,128,6):ln([(j,0),(j//2+31,21)],62)
 def snow():
  d.rectangle((0,0,W,H),fill=17)
  poly([(0,62),(15,40),(31,56),(53,30),(72,58),(95,40),(128,60),(128,118),(0,118)],73,220)
  poly([(0,87),(38,70),(75,80),(128,68),(128,118),(0,118)],124,230)
  for _ in range(260):
   x=rng.randrange(W);y=rng.randrange(H)
   if rng.random()<.45:d.point((x,y),fill=200)
  ln([(0,91),(128,91)],180)
 def panel(x,y,w=30,h=34):
  rect((x,y,x+w,y+h),24,235,2)
  rect((x+4,y+4,x+w-4,y+12),125,230)
  for t in range(3):circ((x+5+t*8,y+18,x+9+t*8,y+22),220 if t==1 else 25,230)
  for t in range(3):ln([(x+5,y+26+t*2),(x+w-5,y+26+t*2)],110)
 def door(x,y,w,h,opening=False):
  rect((x,y,x+w,y+h),30,235,2);rect((x+4,y+3,x+w-4,y+h-3),12 if opening else 66,200)
  if opening:
   for j in range(x+5,x+w-3,4):ln([(j,y+4),(j,y+h-2)],62)
  else:ln([(x+w//2,y+4),(x+w//2,y+h-4)],210,2)
  rect((x+w-9,y+h//2,x+w-5,y+h//2+5),230,245)
 def person(x,y,s=1,pose='stand',symbol=0):
  # x y = feet center; figures with angular coat, distinct silhouette
  if pose=='lying':
   poly([(x-26,y-7),(x-10,y-12),(x+11,y-8),(x+25,y-3),(x+23,y+2),(x+6,y+1),(x-16,y+3),(x-26,y)],17,240)
   circ((x-34,y-12,x-24,y-2),105,245);ln([(x-7,y-8),(x-5,y+7)],230,2);ln([(x+11,y-3),(x+24,y+7)],210,2)
   badge(x-7,y-5,symbol);return
  if pose=='crouch':
   poly([(x-12,y-17),(x-2,y-26),(x+9,y-20),(x+14,y-7),(x+5,y),(x-2,y-3),(x-12,y)],18,235)
   circ((x-4,y-35,x+6,y-25),115,235);ln([(x-10,y-16),(x-20,y-5)],230,2);badge(x+2,y-17,symbol);return
  h=int(38*s);r=max(4,int(5*s));top=y-h
  circ((x-r,top,x+r,top+2*r),95,235)
  poly([(x-r-4,top+2*r+1),(x+r+4,top+2*r+1),(x+r+7,y-13),(x-r-7,y-13)],22,235)
  ln([(x-5,y-13),(x-7,y)],230,3);ln([(x+5,y-13),(x+9,y)],230,3)
  ln([(x-r-4,top+2*r+4),(x-r-10,y-15)],230,2)
  ln([(x+r+4,top+2*r+4),(x+r+10,y-18)],230,2)
  badge(x,top+2*r+7,symbol)
  if symbol==2:ln([(x-r-1,top+5),(x-r-1,top+2*r),(x+r+1,top+2*r),(x+r+1,top+5)],230,2)
  if symbol==7:ln([(x+r+9,y-24),(x+r+9,y+1)],235,2)
 def badge(x,y,s):
  if s==0:poly([(x,y-4),(x-4,y+3),(x+4,y+3)],210,240)
  elif s==1:ln([(x-4,y),(x+4,y)],235,2);ln([(x,y-4),(x,y+4)],235,2)
  elif s==2:ln([(x-3,y-3),(x+3,y-3),(x+3,y+3)],240,2)
  elif s==3:poly([(x-4,y-2),(x,y-4),(x+4,y-2),(x+4,y+2),(x,y+4),(x-4,y+2)],180,245)
  elif s==4:ln([(x-4,y),(x+4,y)],240);ln([(x,y-4),(x,y+4)],240);ln([(x-3,y-3),(x+3,y+3)],240)
  elif s==5:ln([(x-4,y-2),(x+4,y-2)],240,2);ln([(x-4,y+2),(x+4,y+2)],240,2)
  elif s==6:rect((x-3,y-3,x+3,y+3),220,245)
  elif s==7:circ((x-3,y-3,x+3,y+3),25,235,2)
 def pipe(x,y,X,Y):ln([(x,y),(X,Y)],225,4);ln([(x,y+1),(X,Y+1)],60,1)
 if kind==0: # control, arc
  room();panel(11,30,44,47);panel(90,30,30,34);pipe(39,29,39,9);pipe(47,29,47,9)
  person(77,102,1.08,'crouch',0)
  for j in range(7):
   ang=j*math.tau/7;end=(int(42+18*math.cos(ang)),int(55+17*math.sin(ang)))
   ln([(42,55),(end[0]+4,end[1]-3),end],245,2)
  poly([(90,81),(107,76),(109,82),(94,91)],180,235)
 elif kind==1: # airlock
  room();door(45,25,48,59);rect((9,29,32,55),30,225,2);label(11,37,'-48')
  pipe(102,61,125,61);person(67,94,1,'lying',5)
  for j in range(35):x=rng.randrange(27,104);y=rng.randrange(73,116);d.point((x,y),fill=240)
 elif kind==2: # rescue
  snow();ln([(14,15),(14,76)],235,3);ln([(7,28),(22,28)],235,2);ln([(4,23),(14,10),(24,23)],235)
  poly([(70,77),(106,69),(120,84),(117,90),(69,92)],24,245)
  rect((80,67,103,80),40,240);circ((75,86,86,95),20,235);circ((105,84,116,94),20,235)
  person(47,99,1,'stand',2);ln([(71,101),(118,97)],230,2);ln([(67,109),(123,104)],230,2)
 elif kind==3: # ice shaft
  snow();poly([(41,77),(89,66),(125,89),(80,117),(42,105)],5,245)
  poly([(48,80),(90,72),(115,90),(80,111),(49,101)],21,175)
  ln([(62,3),(58,45),(66,69),(63,79)],235,2);ln([(65,84),(76,100)],220,2)
  rect((15,79,33,96),180,240,2);badge(24,87,4);person(89,101,.65,'crouch',4)
 elif kind==4: # gate, rescue
  room();door(35,21,58,66,True);rect((30,55,99,68),89,235,2)
  for j in range(35,97,8):ln([(j,56),(j+4,67)],235,2)
  person(62,94,1,'lying',3);person(108,96,.86,'stand',5)
 elif kind==5: # galley
  room();rect((7,49,47,75),45,225,2);circ((12,45,24,55),22,235);circ((30,43,43,55),22,235)
  pipe(18,44,18,8);pipe(18,12,107,12)
  rect((94,25,119,51),15,220,2)
  for y in range(29,49,4):ln([(97,y),(116,y)],150,2)
  person(70,98,1,'lying',6);rect((77,25,91,36),40,230);label(78,26,'CO')
 elif kind==6: # infirmary, tank
  room();poly([(8,57),(53,51),(68,70),(20,79)],110,235)
  poly([(20,79),(68,70),(68,82),(20,93)],40,240)
  ln([(21,92),(21,102)],225,2);ln([(65,81),(65,91)],225,2)
  for x in [92,106]:rect((x,33,x+10,81),48,235,2);circ((x,28,x+10,39),80,230)
  pipe(111,34,112,12);ln([(101,48),(70,49)],220,2)
  person(76,101,1,'lying',1)
 elif kind==7: # garage leader
  room();door(54,24,59,55,True)
  poly([(57,71),(95,65),(122,84),(118,98),(58,96)],24,235)
  rect((68,59,94,78),65,225)
  circ((62,88,78,103),35,245,2);circ((99,87,115,102),35,245,2)
  person(29,99,1,'stand',7);panel(9,24,24,25)
 elif kind==8: # meeting 
  room();rect((42,27,84,50),130,235,2)
  for t in range(5):ln([(46,30+t*4),(80,30+t*4)],60)
  poly([(16,76),(81,66),(112,92),(42,105)],65,235);rect((32,82,52,93),180,235)
  person(20,73,.8,'stand',0);person(91,70,.85,'stand',7);person(67,114,1.03,'stand',3)
 elif kind==9: # server 
  room()
  for x in [9,40,87]:
   rect((x,18,x+27,96),15,235,2)
   for y in range(23,90,9):
    rect((x+4,y,x+23,y+6),50,125);circ((x+18,y+1,x+20,y+3),235,245)
  rect((48,44,82,60),132,235,2)
  for y in [49,52,55]:ln([(51,y),(79,y)],25)
  poly([(51,91),(78,88),(91,106),(59,110)],180,235)
 # Vignette + ordered dithering, intentionally crisp 1-bit image.
 arr=np.asarray(im,dtype=np.float32);yy,xx=np.mgrid[:H,:W]
 radial=((xx-W/2)/(W/2))**2+((yy-H/2)/(H/2))**2
 arr=np.clip(arr-18*radial,0,255)
 bayer=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])
 bits=(arr>((bayer[yy%4,xx%4]+.5)*16)).astype(np.uint8)
 # black-and-white packed MSB-first; width divisible by 8.
 return bits
def main():
 pics=[scene(i) for i in range(10)]
 packed=[base64.b64encode(np.packbits(p,axis=1).tobytes()).decode() for p in pics]
 with (OUT/'Art.h').open('w') as f:
  f.write('#pragma once\n#include <Arduino.h>\nstatic const int ART_W=128, ART_H=118;\n')
  for i,s in enumerate(packed):
   f.write(f'static const char art{i}[] PROGMEM =\n')
   for j in range(0,len(s),96):f.write('"'+s[j:j+96]+'"\n')
   f.write(';\n')
  f.write('static const char* const artFrames[]={'+','.join(f'art{i}' for i in range(10))+'};\n')
 # Render pixel glyphs via a licensed system monospaced font; ASCII and Russian uppercase.
 font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',9)
 codes=list(range(32,127))+list(range(0x410,0x430))+[0x401]
 rows=[]
 for c in codes:
  ch=chr(c);im=Image.new('L',(6,9),0);d=ImageDraw.Draw(im)
  # baseline 7; approx 5px advance. Keep the whole Cyrillic alphabet.
  d.text((0,7),ch,font=font,anchor='ls',fill=255)
  p=np.asarray(im);bits=(p>=98).astype(np.uint8)
  rows.append([sum(int(b)<<(5-i) for i,b in enumerate(row)) for row in bits])
 with (OUT/'Font.h').open('w') as f:
  f.write('#pragma once\n#include <Arduino.h>\nstatic const uint8_t glyphs[][9] PROGMEM={\n')
  for r in rows:f.write('{'+','.join(map(str,r))+'},\n')
  f.write('};\n')
 # Contact sheet for verification.
 sheet=Image.new('L',(W*5,H*2),0)
 for i,p in enumerate(pics):sheet.paste(Image.fromarray(p*255),(i%5*W,i//5*H))
 sheet.resize((W*10,H*4),Image.Resampling.NEAREST).save(ROOT/'preview-scenes.png')
if __name__=='__main__':main()
