from PIL import Image
names=['moocow','daisybelle','cookie','batcow-outfit','princess-outfit','streudel','handler']
with open('source/assets.h','w') as f:
 for i,n in enumerate(names):
  im=Image.open(n+'.png').convert('RGBA'); im.thumbnail((64,96)); out=Image.new('RGBA',(64,96)); out.paste(im,((64-im.width)//2,96-im.height)); vals=[0 if a<100 else 32768|(r>>3)|((g>>3)<<5)|((b>>3)<<10) for r,g,b,a in out.getdata()]; f.write('static const unsigned short pic%d[]={%s};\n'%(i,','.join(map(str,vals))))
 f.write('static const unsigned short *pics[]={pic0,pic1,pic2,pic3,pic4,pic5,pic6};\n')
