from PIL import Image
import numpy as np
im=np.array(Image.open(r'C:\Users\Oleg\AppData\Local\Temp\codex-clipboard-c68d8035-0513-43b5-9b26-cf1cbdbc23ed.png').convert('RGB'))
m=(im[:,:,0]>170)&(im[:,:,1]<75)&(im[:,:,2]<90)
ys,xs=np.where(m)
print('bbox',xs.min(),xs.max(),ys.min(),ys.max(),'pixels',len(xs))
seeds=[(508,298),(493,315),(480,337),(464,361),(447,386),(430,411),(414,437),(397,462),(380,485),(342,505),(364,523),(390,544),(416,566),(439,589),(463,612),(486,635),(503,643),(529,643),(555,642),(585,642)]
out=[]; ds=[]
for sx,sy in seeds:
 d=(xs-sx)**2+(ys-sy)**2; i=int(d.argmin()); out.append((int(xs[i]),int(ys[i]))); ds.append(float(d[i]**.5))
print(out); print('max error',max(ds),'errors',ds)
