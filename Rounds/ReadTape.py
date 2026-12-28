"""Validate and summarize an existing sequence. Never sends input."""
import csv,sys,hashlib
from pathlib import Path
import math
def inspect(path):
 taps=[0]*8;prev=0;n=0;counts=[0]*6
 with path.open(encoding='utf-8-sig') as file:
  reader=csv.reader(file)
  if next(reader)!=['frame','lx','ly','rx','ry','lt','rt','buttons']:raise ValueError('wrong schema')
  for row in reader:
   if len(row)!=8 or int(row[0])!=n:raise ValueError(f'missing frame {n}')
   axes=list(map(float,row[1:7]));now=int(row[7])
   if not 0<=now<=255 or any(not math.isfinite(v) or v>1.00001 or v<(-1.00001 if i<4 else 0.) for i,v in enumerate(axes)):raise ValueError(f'bad input frame {n}')
   for i,v in enumerate(axes):counts[i]+=abs(v)>.01
   for i in range(8):taps[i]+=bool((now&~prev)&(1<<i))
   prev=now;n+=1
 if not 1500<n<16210 or prev or any(axes):raise ValueError('length or final control state')
 if any(taps[i]<v for i,v in enumerate((1,1,4,1,1,1))) or not all(counts):raise ValueError('missing menu or combat inputs')
 print(f'{n} frames {n/60:.1f} seconds, active axis counts {counts}, button presses {taps}')
 print('SHA-256',hashlib.sha256(path.read_bytes()).hexdigest())
if __name__=='__main__':
 inspect(Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[1]/'Saved/Verification/PassageProof/First60.csv')

