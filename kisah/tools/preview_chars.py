import sys
from PIL import Image
from chars import CHARS
from pixlib import sheet
rows=[]
for key,fn,poses,fps,ds in CHARS:
    fr=[fn(p) for p in poses]
    rows.append((key,sheet(fr)))
sel = sys.argv[1:] 
for key,im in rows:
    if sel and key not in sel: continue
    bg=Image.new("RGBA",im.size,(60,70,90,255)); bg.alpha_composite(im)
    bg=bg.resize((im.width*2,im.height*2),Image.NEAREST); bg.save(f"/tmp/prev_{key}.png"); print(key, im.size)
