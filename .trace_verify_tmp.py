from PIL import Image
import numpy as np,re,ast
s=open(r'C:\work\Виктория\skill-test-luna\build_candidate.py',encoding='utf-8-sig').read(); pts=ast.literal_eval(re.search(r'tracepx=(\[.*?\]); trace=',s).group(1))
a=np.array(Image.open(r'C:\Users\Oleg\AppData\Local\Temp\codex-clipboard-c68d8035-0513-43b5-9b26-cf1cbdbc23ed.png').convert('RGB')); m=(a[:,:,0]>170)&(a[:,:,1]<75)&(a[:,:,2]<90); ys,xs=np.where(m); d=[]
for x,y in pts: d.append(float(np.sqrt(((xs-x)**2+(ys-y)**2).min())))
print('samples',len(pts),'max_error_px',max(d),'errors_over_5px',sum(x>5 for x in d),'dimensions',a.shape[1],a.shape[0])
