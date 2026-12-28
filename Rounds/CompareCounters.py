"""Summarize matched offscreen benchmark trials. Run with directory Light 7."""
import argparse
from pathlib import Path
import re
import statistics as stats
arg=argparse.ArgumentParser()
arg.add_argument('folder',type=Path)
arg.add_argument('test',choices=['Light','Weather'])
arg.add_argument('mode',type=int)
arg.add_argument('--pairs',default=3,type=int)
arg.add_argument('--views',default=10,type=int)
a=arg.parse_args()
def read(m,n):
 p=a.folder/f"{a.test}Bench{m}-{n}.log"
 t=p.read_text(encoding='utf8',errors='replace')
 assert 'complete PASS' in t and not re.search('Fatal error:|Ensure condition failed| complete FAIL',t),p
 d={}
 for line in t.splitlines():
  if 'FluxTiming trial=' not in line:continue
  row=dict(re.findall(r'(\w+)=([\w.]+)',line))
  assert int(row['mode'])==m and row['trial']==a.test
  if int(row['unavailable'])>0:raise ValueError(f"Missing samples in {p} for {row['shot']}")
  k=(row['shot'],row['counter'])
  assert k not in d
  d[k]=[float(row[f'p{i}']) for i in [50,95,99]]
 assert len(d)==a.views*5,(p,len(d))
 return d
series=[[read(m,n+1) for n in range(a.pairs)] for m in (0,a.mode)]
keys=series[0][0]
assert all(keys.keys()==run.keys() for group in series for run in group)
shots=[s for s,c in keys if c=='GpuMs']
def value(s,c,i=1):
 return [stats.median(d[s,c][i] for d in group) for group in series]
print(f"{a.pairs} paired {a.test} captures per mode, {len(shots)} shots. GPU p95 uses the median of scene percentiles.")
print()
print('| View | GPU 0 (ms) | GPU '+str(a.mode)+' (ms) | Change (ms) | Median calls 0 | Median calls '+str(a.mode)+' |')
print('| --- | ---: | ---: | ---: | ---: | ---: |')
for s in shots:
 x,y=value(s,'GpuMs');u,v=value(s,'DrawCalls',0)
 print(f'| {s} | {x:.2f} | {y:.2f} | {y-x:+.2f} | {int(u)} | {int(v)} |')
print()
for counter in ['GpuMs','GameMs','RenderMs','DrawCalls','Primitives']:
 for i in [0,1]:
  xs,ys=zip(*(value(s,counter,i) for s in shots))
  ds=[y-x for x,y in zip(xs,ys)]
  print(counter,[50,95][i],'typical','%.3f'%stats.median(xs),'->','%.3f'%stats.median(ys),'median change','%+.3f'%stats.median(ds),'worst','%+.3f'%max(ds))

