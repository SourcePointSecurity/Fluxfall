"""Read-only gallery checks for an isolated -FluxPortraits -FluxShots run."""
import sys,os
os.environ['OPENBLAS_NUM_THREADS']='1'
from pathlib import Path
from PIL import Image
import numpy as np
import argparse
from Assign import names
parser=argparse.ArgumentParser()
parser.add_argument('frames',type=Path)
parser.add_argument('--legacy',action='store_true')
parser.add_argument('--log',type=Path)
parser.add_argument('--minimum-width',type=int,default=640)
a=parser.parse_args()
prefix='LegacyStudio' if a.legacy else 'Studio'
files=[x.upper() for x in names]+['ECHO','FERRIS','KORA','VALE','Arrival','Orbit','Static','Fitted','FittedSide']
if a.log:
 expected='Portraits complete PASS operators=16 classic=%d views=21'%int(a.legacy)
 text=a.log.read_text(encoding='utf-8-sig',errors='replace')
 assert expected in text and 'Portraits FAIL' not in text,a.log
seen=set()
dims=None
for tag in files:
 p=a.frames/(prefix+tag+'.png')
 with Image.open(p) as im:
  w,h=im.size
  assert w>=a.minimum_width and (not dims or dims==im.size),p
  dims=im.size
  r=min(w/1280,h/720);u=(w-1280*r)/2;v=(h-720*r)/2
  roi=np.asarray(im)[int(v+r*142):int(v+r*459),int(u+r*762):int(u+r*1032),:3].astype('f')
  top=np.quantile(roi,.97)
  assert top>25 and roi.std()>8,(p,top,roi.std())
  digest=hash(roi.tobytes())
  assert digest not in seen,('duplicate studio image',p)
  seen.add(digest)
  print(tag,'%dx%d'%(w,h),'p97 %.1f sd %.1f'%(top,roi.std()))
print(prefix,'PASS',len(files),'frames')

