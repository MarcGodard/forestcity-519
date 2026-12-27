from PIL import Image,ImageDraw
import sys,glob
base='build/crossjob/'+sys.argv[1]
out=[]
for f in sorted(glob.glob(base+'/sheets/*jpg')):
 n=int(f[-8:-4])
 im=Image.open(f)
 for k in range(im.height//1034):
  if not any(int(lo)<=n+k<=int(hi) for lo,hi in zip(sys.argv[2::2],sys.argv[3::2])): continue
  y=534+k*1034
  row=Image.new('RGB',(680,340))
  for i,x in enumerate((500,1510)):row.paste(im.crop((x-260,y-260,x+260,y+260)).resize((340,340)),(340*i,0))
  ImageDraw.Draw(row).text((8,8),str(n+k),stroke_width=2,stroke_fill='black')
  out.append(row)
for i in range(0,len(out),8):
 im=Image.new('RGB',(1360,1360))
 for j,p in enumerate(out[i:i+8]):im.paste(p,(680*(j%2),340*(j//2)))
 im.save(base+'-crop'+str(i//8)+'.jpg',quality=92)
