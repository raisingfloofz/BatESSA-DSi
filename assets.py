from PIL import Image, ImageDraw
import random
from pathlib import Path
names=['moocow','daisybelle','cookie','batcow-outfit','princess-outfit','streudel','handler']
def emit(f,name,im):
 im=im.convert('RGBA'); f.write('static const unsigned short '+name+'[]={'+','.join(str(0 if a<100 else 32768|(r>>3)|((g>>3)<<5)|((b>>3)<<10)) for r,g,b,a in im.getdata())+'};\n')
with open('source/assets.h','w') as f:
 for i,n in enumerate(names):
  im=Image.open(n+'.png').convert('RGBA'); im.thumbnail((64,96)); out=Image.new('RGBA',(64,96)); out.paste(im,((64-im.width)//2,96-im.height)); emit(f,'pic%d'%i,out)
 f.write('static const unsigned short *pics[]={pic0,pic1,pic2,pic3,pic4,pic5,pic6};\n')
 for w in range(8):
  rng=random.Random(w+12); im=Image.new('RGB',(256,192)); d=ImageDraw.Draw(im); palettes=[((92,178,238),(221,244,210)),((17,24,65),(102,83,133)),((34,94,77),(165,205,130)),((24,42,49),(76,111,105)),((45,79,139),(204,225,244)),((45,31,67),(130,99,147)),((71,62,66),(185,119,78)),((38,22,49),(122,57,83))]; a,b=palettes[w]
  for y in range(192): d.line((0,y,255,y),fill=tuple(int(a[k]+(b[k]-a[k])*y/192) for k in range(3)))
  d.ellipse((188,15,220,47),fill=(250,231,168))
  for x in range(-40,290,45):
   h=rng.randrange(35,85); d.polygon([(x,160),(x+45,160-h),(x+90,160)],fill=tuple(max(0,c-25) for c in b))
  for x in range(-15,270,35):
   h=rng.randrange(30,75); y=158-h
   if w in (2,4):
    d.rectangle((x+14,y+20,x+19,165),fill=(75,55,46)); d.polygon([(x,y+35),(x+17,y-15),(x+34,y+35)],fill=(37,100,71) if w==2 else (224,238,245))
   else:
    d.rectangle((x,y,x+27,165),fill=tuple(max(0,c-40) for c in b)); d.polygon([(x-4,y),(x+13,y-17),(x+31,y)],fill=(91,55,73));
    for yy in range(y+8,150,15):
     for xx in (x+5,x+17): d.rectangle((xx,yy,xx+5,yy+7),fill=(241,195,105))
  path=Path('backgrounds/world%d.png'%(w+1))
  if path.exists(): im=Image.open(path).convert('RGB').resize((256,192))
  emit(f,'scene%d'%w,im)
  path=Path('maps/world%d.png'%(w+1))
  m=Image.open(path).convert('RGB').resize((256,192)) if path.exists() else Image.new('RGB',(256,192),b)
  emit(f,'map%d'%w,m)
 f.write('static const unsigned short *scenes[]={scene0,scene1,scene2,scene3,scene4,scene5,scene6,scene7};\n')
 f.write('static const unsigned short *maps[]={map0,map1,map2,map3,map4,map5,map6,map7};\n')
 for i,n in enumerate(['opening','lair','dinner','kidnapping','ending']):
  path=Path('scenes/'+n+'.png'); im=Image.open(path).convert('RGB').resize((256,192)) if path.exists() else Image.new('RGB',(256,192),(75,65,85))
  emit(f,'cut%d'%i,im)
 f.write('static const unsigned short *cuts[]={cut0,cut1,cut2,cut3,cut4};\n')
 # Additional sprite and bitmap font assets
 from PIL import ImageFont
 for i in range(4):
  im=Image.open('enemies/enemy%d.png'%(i+1)).convert('RGBA'); im.thumbnail((24,24)); out=Image.new('RGBA',(24,24)); out.paste(im,((24-im.width)//2,24-im.height)); emit(f,'enemy%d'%i,out)
 f.write('static const unsigned short *enemies[]={enemy0,enemy1,enemy2,enemy3};\n')
 font=ImageFont.load_default(); bits=[]
 for ch in range(32,127):
  im=Image.new('1',(8,12)); ImageDraw.Draw(im).text((0,0),chr(ch),font=font,fill=1)
  bits.extend(sum(int(im.getpixel((x,y)))<<x for x in range(8)) for y in range(12))
 f.write('static const unsigned char glyphs[]={'+','.join(map(str,bits))+'};\n')
