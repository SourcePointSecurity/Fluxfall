"""Audit the old fixture columns and compare the three extra-credit routes against their controls."""
import csv,hashlib
from collections import defaultdict
from statistics import median

# SHA-256 of 230,400 rows (columns path through perfect, CSV with LF, no header)
# recorded before introducing Reserve. A changed import warrants reviewing the balance table.
HISTORICAL='379b0eeaa3340cd76a4477de3c12f6f387f8a37b258e9b63e34326c6575bbaaa'
COMPARE={'Rotate':('Discovery',780),'Pinned':('Discovery',780),'Unsealed':('Long',180)}
CUTS=(24,40,60,120,240,300,400,600,1200,2400)
SNAPSHOTS=(12,24,36,48,60,80,100,120,160,200,240,300,320,324,360,400,600,800,1200,1800,2400)
def summarize(out,report):
    rows=defaultdict(list)
    spans=defaultdict(lambda:[0,0,0,0,0])
    original=hashlib.sha256()
    digest=defaultdict(hashlib.sha256)
    count=0
    payments=dual=0
    totals={}
    with (out/'Keeps.csv').open('r',newline='') as f:
        rd=csv.reader(f)
        cols=next(rd)
        ids={name:j for j,name in enumerate(cols)}
        width=ids['perfect']+1
        unchanged=[j for j,k in enumerate(cols[:width]) if k!='path' and not k.startswith('mk')]
        for line in rd:
            key=line[0]
            end=int(line[ids['wave']])
            pick=int(line[ids['empty']])
            fresh=int(line[ids['fresh']])
            if key in COMPARE:
                xp=COMPARE[key][1]
                claims=int(line[ids['reserve']])
                assert xp*claims==int(line[ids['extra']]) and claims==int(line[ids['empties']])
                if end==4:previous=0
                assert claims-previous==pick
                previous=claims
                payments+=pick
                dual+=pick*fresh
            else:
                original.update((','.join(line[:width])+'\n').encode());count+=1
            digest[key].update((','.join(line[j] for j in unchanged)+'\n').encode())
            if end in SNAPSHOTS:
                rows[(key,end)].append([int(n) for n in line[3:]])
            finish=next(x for x in CUTS if end<=x)
            span=spans[(key,finish)]
            span[0]+=1;span[1]+=pick;span[2]+=fresh;span[3]+=int(line[ids['gain']]);span[4]+=int(line[ids['keepxp']])
    assert original.hexdigest()==HISTORICAL and count==230400,('Control results differ',count,original.hexdigest())
    for k,(ref,_) in COMPARE.items():
        assert digest[k].digest()==digest[ref].digest(),('Unintended credit change',k,ref)
    assert payments==113626 and dual==496,(payments,dual)
    results=[]
    for (label,end),sample in rows.items():
        assert len(sample)==64
        block=[label,end,len(sample)]+[median(x) for x in zip(*sample)]
        results.append(block);totals[(label,end)]=dict(zip(cols,block))
    intervals=[]
    for (label,finish),span in spans.items():
        start=1+max(x for x in (0,)+CUTS if x<finish)
        intervals.append([label,start,finish,span[0]]+[round(span[j]*(100 if j<4 else 1)/span[0],2) for j in range(1,5)])
    if report:
        report.mkdir(exist_ok=True,parents=True)
        for name,header,values in [('Results',['path','sector','n']+cols[3:],results),
                                   ('Offers','path,start,end,offers,empty_pct,fresh_pct,upgrade_pct,xp'.split(','),intervals)]:
            with (report/(name+'.csv')).open('w',encoding='utf-8',newline='') as f:
                wr=csv.writer(f,lineterminator='\n');wr.writerow(header);wr.writerows(values)
        (report/'Inputs.txt').write_bytes((out/'Inputs.txt').read_bytes())
    logs=[f'Control PASS {count} historical keep receipts',
          f'Reserve PASS {payments} additional payments across 115200 keeps, including {dual} paired discoveries']
    for key in ('Discovery','Rotate','Pinned','Unsealed'):
        x=totals[(key,300)]
        logs.append(f'{key} at 300. Median {x["owned"]:g} guns, {x["mk7"]:g} at MK7+, {x["mk20"]:g} at MK20+, {x["reserve"]:g} Reserve grants')
    text='\n'.join(logs)+'\n'
    print(text,end='')
    return text
